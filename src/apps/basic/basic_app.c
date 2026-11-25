#include "basic.h"
#include "app_common.h"
#include "platform.h"
#if defined(BASIC_FAT_SAVE)
#include "app_fat_write.h"
#endif

static basic interpreter;
static char input[BASIC_LINE_BYTES];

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
#if defined(BASIC_FAT_SAVE)
static unsigned char save(const char *name,const char *text,unsigned int length)
{ return (unsigned char)(app_fat_write_file_replace(name,(const unsigned char *)text,length)==FAT_OK); }
#endif
static unsigned char led(unsigned int index,unsigned int on)
{ platform_led_set((unsigned char)index,(unsigned char)on); return 1; }
static const basic_host host={console_output,cancel,load,
#if defined(BASIC_FAT_SAVE)
    save,
#else
    0,
#endif
    led};

void transient_main(void)
{
    char arguments[APP_INPUT_BUFFER]; char *argv[APP_MAX_ARGS];
    int argc=app_get_args(arguments,argv,APP_MAX_ARGS);
    basic_init(&interpreter,&host); platform_led_init();
    if(argc>2) { app_puts("Usage: BASIC [file.bas]\n"); app_exit(1); return; }
    if(argc==2) {
        if(!basic_load(&interpreter,argv[1])) (void)basic_submit(&interpreter,"RUN");
        basic_report(&interpreter); app_exit(interpreter.error?1:0); return;
    }
    app_puts("JRE8BOS BASIC integer prototype\nBYE returns to JRE8BOS\n");
    for(;;) {
        app_puts("Ready\n"); app_getline(input,sizeof input);
        if((input[0]=='B' || input[0]=='b') && (input[1]=='Y' || input[1]=='y') &&
           (input[2]=='E' || input[2]=='e') && !input[3]) break;
        (void)basic_submit(&interpreter,input); basic_report(&interpreter);
    }
    app_exit_success();
}
