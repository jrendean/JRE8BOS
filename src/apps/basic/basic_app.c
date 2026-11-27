#include "basic.h"
#include "app_common.h"
#include "platform.h"
#include "basic_overlay.h"
#include "basic_io.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>

static basic interpreter;
static char input[BASIC_LINE_BYTES];
/* SAVE has finished parsing before this buffer is reused as its filename. */
#define pending_save input
static unsigned char save_pending,engine_cached;
/* Dedicated fixed transfer space; live input/text must survive the switch. */
static unsigned char engine_buffer[192];
static const basic_overlay_api* engine;


static void console_output(char c) { app_putc(c); }
static int key(void)
{
    os_input_event_t event;
    if(app_input_poll(&event) && event.type==INPUT_ADAPTER_MSG_KEY_CHAR &&
        event.device==INPUT_ADAPTER_DEV_KEYBOARD) return event.value_lo;
    return -1;
}
static unsigned char cancel(void) { return (unsigned char)(key()==3); }
static unsigned char save(const char *name,unsigned char store,unsigned int length)
{
    (void)store; (void)length;
    strcpy(pending_save,name); save_pending=1; return 1;
}
static const basic_host host={console_output,cancel,0,save,0,0,0,0,0,key};

static fat_status_t source_read(void* context,unsigned int offset,unsigned char* buffer,unsigned int length) {
    basic* b=(basic*)context; unsigned int chunk,got;
    if(offset>b->used || length>b->used-offset) return FAT_ERR_READ;
    while(length) {
        chunk=length>BASIC_IO_BYTES?BASIC_IO_BYTES:length;
        if(app_mem_bank_object_read(b->active,offset,(unsigned char*)b->io,chunk,&got)!=MEMORY_BANK_OK || got!=chunk)
            return FAT_ERR_READ;
        memcpy(buffer,b->io,chunk); buffer+=chunk; offset+=chunk; length-=chunk;
    }
    return FAT_OK;
}
static void cleanup(void) {
    if(interpreter.string_store!=BASIC_NO_STORE) (void)app_mem_bank_object_release(interpreter.string_store);
    if(interpreter.array_store!=BASIC_NO_STORE) (void)app_mem_bank_object_release(interpreter.array_store);
    if(interpreter.active!=BASIC_NO_STORE) (void)app_mem_bank_object_release(interpreter.active);
    if(interpreter.spare!=BASIC_NO_STORE) (void)app_mem_bank_object_release(interpreter.spare);
    interpreter.active=interpreter.spare=interpreter.array_store=interpreter.string_store=BASIC_NO_STORE;
}

/* Inactive source is scratch between editing/LOAD operations. Keep a validated
 * engine payload there for this command; no new banks or catalog slots. Fixed
 * code and bounce buffers stay visible while the resident bank service maps. */
unsigned char basic_engine_transfer(unsigned char saving) {
    unsigned int at=0,n,done; unsigned char status;
    while(at<BASIC_ENGINE_BYTES) {
        n=BASIC_ENGINE_BYTES-at; if(n>sizeof engine_buffer) n=sizeof engine_buffer;
        if(saving) {
            memcpy(engine_buffer,(const void*)(APP_OVERLAY_BASE+at),n);
            status=app_mem_bank_object_write(interpreter.spare,at,(const unsigned char*)engine_buffer,n,&done);
        } else {
            status=app_mem_bank_object_read(interpreter.spare,at,(unsigned char*)engine_buffer,n,&done);
            if(status==MEMORY_BANK_OK && done==n) memcpy((void*)(APP_OVERLAY_BASE+at),engine_buffer,n);
        }
        if(status!=MEMORY_BANK_OK || done!=n) return 0;
        at+=n;
    }
    return 1;
}
static unsigned char load_engine(void) {
    if(engine_cached && basic_engine_transfer(0)) {
#if BASIC_ENGINE_BSS_BYTES
        memset((void*)BASIC_ENGINE_BSS,0,BASIC_ENGINE_BSS_BYTES);
#endif
        return 1;
    }
    engine_cached=0;
    engine=(const basic_overlay_api*)app_overlay_load("\\OS\\BASIC.OVL",APP_OVERLAY_BASIC,sizeof *engine);
    if(!engine) app_puts("BASIC: cannot load OS\\BASIC.OVL\n");
    return (unsigned char)(engine!=0);
}
static unsigned char submit(const char* text) {
    const app_file_overlay_api* writer; const basic_io_api* io; fat_status_t status;
    save_pending=engine_cached=0; (void)engine->submit(&interpreter,text);
    if(interpreter.request && !interpreter.error) engine_cached=basic_engine_transfer(1);
    while(interpreter.request && !interpreter.error) {
        io=(const basic_io_api*)app_overlay_load(
            interpreter.request>=BASIC_REQUEST_COMMIT?"\\OS\\BASICMEM.OVL":
            interpreter.request>=BASIC_REQUEST_PRINT?"\\OS\\BASICSTR.OVL":"\\OS\\BASICIO.OVL",
            interpreter.request>=BASIC_REQUEST_COMMIT?APP_OVERLAY_BASICMEM:
            interpreter.request>=BASIC_REQUEST_PRINT?APP_OVERLAY_BASICSTR:APP_OVERLAY_BASICIO,sizeof *io);
        if(io) io->execute(&interpreter);
        else { interpreter.error=BASIC_IO; interpreter.request=0; }
        if(interpreter.request && !interpreter.error) continue;
        if(!load_engine()) return 0;
        if(interpreter.pending==BASIC_PENDING_LOAD) engine_cached=0;
        (void)engine->resume(&interpreter);
    }
    if(save_pending && !interpreter.error) {
        writer=(const app_file_overlay_api*)app_overlay_load("\\OS\\FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *writer);
        status=writer?writer->replace_source(pending_save,source_read,&interpreter,interpreter.used):FAT_ERR_READ;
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
    if(app_get_version()<0x002E) { app_puts("BASIC requires OS ABI 002E\n"); app_exit(1); return; }
    if(!load_engine()) { app_exit(1); return; }
    engine->init(&interpreter,&host);
    if(interpreter.error) { engine->report(&interpreter); cleanup(); app_exit(1); return; }
    if(argc>2) { app_puts("Usage: BASIC [file.bas]\n"); cleanup(); app_exit(1); return; }
    if(argc==2) {
        if(engine->load(&interpreter,argv[1])) engine->report(&interpreter);
        else if(!submit("RUN")) { cleanup(); app_exit(1); return; }
        cleanup(); app_exit(interpreter.error?1:0); return;
    }
    app_puts("JRE8BOS BASIC integer prototype\nBYE returns to JRE8BOS\n");
    for(;;) {
        app_puts("Ready\n"); app_getline(input,sizeof input);
        if((input[0]=='B' || input[0]=='b') && (input[1]=='Y' || input[1]=='y') &&
           (input[2]=='E' || input[2]=='e') && !input[3]) break;
        if(!submit(input)) { cleanup(); app_exit(1); return; }
    }
    cleanup(); app_exit_success();
}
