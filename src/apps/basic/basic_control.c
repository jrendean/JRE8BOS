#include "basic_runtime.h"
#include "basic_io.h"
#include "basic_string.h"
#include "app_common.h"
#include <string.h>
#include <stddef.h>
static basic* display_current;
/* Mutable service defaults, excluding the fixed frontend callback. */
static const unsigned char service_defaults[]={
    0,0,0,0,0,0,0,0,255,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    255,255,255,255,255,255
};
typedef char service_defaults_fit[(sizeof service_defaults==
    offsetof(basic_runtime,event)-offsetof(basic_runtime,file_mode))?1:-1];
static unsigned char display_checkpoint(void) {
    if(display_current->host.cancel && display_current->host.cancel()) {
        display_current->error=BASIC_BREAK; return 1;
    }
    return 0;
}

static unsigned char prompt(basic_runtime* r) {
    const char* p;
    app_puts("Ready\n"); app_getline(r->interpreter.text,sizeof r->interpreter.text);
    p=r->interpreter.text;
    if((p[0]=='B' || p[0]=='b') && (p[1]=='Y' || p[1]=='y') &&
       (p[2]=='E' || p[2]=='e') && !p[3]) return BASIC_OP_DONE;
    while(*p==' ' || *p=='\t') ++p;
    r->module_kind=(unsigned char)(*p>='0' && *p<='9');
    r->phase=3; return BASIC_OP_SUBMIT;
}
static unsigned char next(basic_runtime* r) {
    char arguments[APP_INPUT_BUFFER]; char* argv[APP_MAX_ARGS]; int argc;
    if(!r->phase) {
        /* Cached .COM entry clears BSS, but initialized runtime data survives.
         * Preserve the fixed callback pointer; reset mutable service values. */
        r->interpreter.request=0;
        memcpy(&r->file_mode,service_defaults,sizeof service_defaults);
    }
    if(r->interpreter.request==BASIC_REQUEST_COMMIT && !r->interpreter.error) {
        basic* b=&r->interpreter;
        b->host.read=basic_store_read; b->host.write=basic_store_write;
        b->host.create=basic_store_create; b->host.release=basic_store_release;
        b->request=0;
        if(basic_string_message.mid==BASIC_STRING_DISPLAY) {
            basic_string_message.mid=0; display_current=b;
            if(r->graphics&4) { r->text_cursor.x=r->text_cursor.y=0; r->graphics&=251; }
            if(!basic_store_read(b,r->service_store,BASIC_STATE_OFFSET+offsetof(basic_device_state,color),
                                (char*)&r->text_cursor.foreground,2)) b->error=BASIC_IO;
            if(!b->error && r->text_cursor.y<30 && !app_bitmap_text(&r->text_cursor,
               (const unsigned char*)basic_string_message.value,basic_string_message.length,display_checkpoint) && !b->error)
                b->error=BASIC_IO;
            if(!b->error) {
                basic_string_message.mid=BASIC_STRING_DISPLAY_READY;
                b->request=BASIC_REQUEST_PRINT; r->module_kind=4; return BASIC_OP_IO;
            }
        } else {
            unsigned char reading=(unsigned char)(basic_string_message.mid==BASIC_STRING_READ);
            basic_string_apply(b);
            if(reading && !b->error) {
                b->request=BASIC_REQUEST_READ_MORE; r->module_kind=3; return BASIC_OP_IO;
            }
        }
        return BASIC_OP_RESUME;
    }
    if(!r->phase) {
        if(app_get_version()<0x002E) {
            app_puts("BASIC requires OS ABI 002E\n"); r->interpreter.error=BASIC_UNSUPPORTED;
            return BASIC_OP_DONE;
        }
        r->phase=1; return BASIC_OP_INIT;
    }
    if(r->phase==1) {
        if(r->interpreter.error) { basic_report(&r->interpreter); return BASIC_OP_DONE; }
        argc=app_get_args(arguments,argv,APP_MAX_ARGS);
        if(argc>2) { app_puts("Usage: BASIC [file.bas]\n"); r->interpreter.error=BASIC_SYNTAX; return BASIC_OP_DONE; }
        r->file_mode=(unsigned char)(argc==2);
        if(r->file_mode) {
            if(strlen(argv[1])>=sizeof r->interpreter.text) { r->interpreter.error=BASIC_FULL; return BASIC_OP_DONE; }
            strcpy(r->interpreter.text,argv[1]);
            r->phase=2; return BASIC_OP_LOAD;
        }
        app_puts("JRE8BOS BASIC integer prototype\nBYE returns to JRE8BOS\n");
    } else if(r->phase==2) {
        if(r->interpreter.error) { basic_report(&r->interpreter); return BASIC_OP_DONE; }
        strcpy(r->interpreter.text,"RUN"); r->module_kind=0; r->phase=4; return BASIC_OP_SUBMIT;
    } else {
        if(r->interpreter.request && !r->interpreter.error) {
            if(r->interpreter.request==BASIC_REQUEST_DEVICE) return BASIC_OP_DEVICE;
            r->module_kind=r->interpreter.request>=BASIC_REQUEST_COMMIT?5:
                           r->interpreter.request>=BASIC_REQUEST_PRINT?4:3;
            return BASIC_OP_IO;
        }
        if(r->operation==BASIC_OP_IO || r->operation==BASIC_OP_DEVICE) return BASIC_OP_RESUME;
        if(r->graphics || r->audio) return BASIC_OP_STOP;
        if(r->save_pending && !r->interpreter.error) { r->save_pending=0; return BASIC_OP_WRITE; }
        basic_string_message.mid=0;
        basic_report(&r->interpreter);
        if(r->phase==4) return BASIC_OP_DONE;
        return prompt(r);
    }
    return prompt(r);
}
const basic_control_api app_overlay_api={{app_overlay_store},next};
