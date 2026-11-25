#include "basic.h"
#include "app_common.h"
#include "platform.h"
#include "basic_overlay.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>

static basic interpreter;
static char input[BASIC_LINE_BYTES];
static char pending_save[BASIC_LINE_BYTES];
static const basic_overlay_api* engine;


static void console_output(char c) { app_putc(c); }
static unsigned char cancel(void)
{
    os_input_event_t event;
    if(!app_input_poll(&event)) return 0;
    return (unsigned char)(event.type==INPUT_ADAPTER_MSG_KEY_CHAR &&
        event.device==INPUT_ADAPTER_DEV_KEYBOARD && event.value_lo==3);
}
static unsigned char load(const char *name,char *text,unsigned int capacity)
{
    unsigned char handle,c; unsigned int got,length=0;
    fat_status_t status=app_file_open_read(name,&handle);
    if(status!=FAT_OK) return 0;
    for(;;) {
        status=app_file_read(handle,&c,1,&got);
        if(status!=FAT_OK || !got) break;
        if(c=='\r') continue;
        if(!c || (c<32 && c!='\n' && c!='\t') || c>126 || length+1>=capacity) { status=FAT_ERR_MEDIA; break; }
        text[length++]=(char)c;
    }
    app_file_close(handle); text[length]=0;
    return (unsigned char)(status==FAT_OK);
}
static unsigned char save(const char *name,const char *text,unsigned int length)
{
    const char* leaf=name; const char* p=name; unsigned int i; unsigned char c;
    (void)text; (void)length;
    /* Defer I/O until basic_submit has returned: the engine code may then be
     * replaced safely. Program/variables/filename remain in the fixed image. */
    while(*p) { if(*p=='\\' || *p=='/' || *p==':') leaf=p+1; ++p; }
    /* Read the source before calculating the destination. The Z80 optimizer
     * miscompiled a conditional leaf[i] expression with both array addresses. */
    for(i=0;*leaf && i<sizeof pending_save-1;++i) {
        c=(unsigned char)*leaf++;
        if(c>='a' && c<='z') c=(unsigned char)(c-'a'+'A');
        pending_save[i]=(char)c;
    }
    pending_save[i]=0;
    if(!strcmp(pending_save,"BASIC.COM") || !strcmp(pending_save,"BASIC.OVL") || !strcmp(pending_save,"FWRITE.OVL")) {
        pending_save[0]=0; return 0;
    }
    strcpy(pending_save,name); return 1;
}
static unsigned char led(unsigned int index,unsigned int on)
{ platform_led_set((unsigned char)index,(unsigned char)on); return 1; }
static const basic_host host={console_output,cancel,load,save,led};

static unsigned char load_engine(void) {
    engine=(const basic_overlay_api*)app_overlay_load("\\OS\\BASIC.OVL",APP_OVERLAY_BASIC,sizeof *engine);
    if(!engine) app_puts("BASIC: cannot load OS\\BASIC.OVL\n");
    return (unsigned char)(engine!=0);
}
static unsigned char submit(const char* text) {
    const app_file_overlay_api* writer; fat_status_t status;
    pending_save[0]=0; (void)engine->submit(&interpreter,text);
    if(pending_save[0] && !interpreter.error) {
        writer=(const app_file_overlay_api*)app_overlay_load("\\OS\\FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *writer);
        status=writer?writer->replace(pending_save,(const unsigned char*)interpreter.program,interpreter.used):FAT_ERR_READ;
        /* Always reload after an attempted overlay switch, including a partial
         * read or corrupt module. Never return through overwritten engine code. */
        if(!load_engine()) return 0;
        if(status!=FAT_OK) interpreter.error=BASIC_IO;
    }
    engine->report(&interpreter); return 1;
}

void transient_main(void)
{
    char arguments[APP_INPUT_BUFFER]; char *argv[APP_MAX_ARGS];
    int argc=app_get_args(arguments,argv,APP_MAX_ARGS);
    if(!load_engine()) { app_exit(1); return; }
    engine->init(&interpreter,&host); platform_led_init();
    if(argc>2) { app_puts("Usage: BASIC [file.bas]\n"); app_exit(1); return; }
    if(argc==2) {
        if(!engine->load(&interpreter,argv[1])) (void)engine->submit(&interpreter,"RUN");
        engine->report(&interpreter); app_exit(interpreter.error?1:0); return;
    }
    app_puts("JRE8BOS BASIC integer prototype\nBYE returns to JRE8BOS\n");
    for(;;) {
        app_puts("Ready\n"); app_getline(input,sizeof input);
        if((input[0]=='B' || input[0]=='b') && (input[1]=='Y' || input[1]=='y') &&
           (input[2]=='E' || input[2]=='e') && !input[3]) break;
        if(!submit(input)) { app_exit(1); return; }
    }
    app_exit_success();
}
