#include "basic_runtime.h"
#include "app_common.h"
#include <string.h>

static unsigned char prompt(basic_runtime* r) {
    const char* p;
    app_puts("Ready\n"); app_getline(r->interpreter.text,sizeof r->interpreter.text);
    if((r->interpreter.text[0]=='B' || r->interpreter.text[0]=='b') &&
       (r->interpreter.text[1]=='Y' || r->interpreter.text[1]=='y') &&
       (r->interpreter.text[2]=='E' || r->interpreter.text[2]=='e') && !r->interpreter.text[3]) return BASIC_OP_DONE;
    p=r->interpreter.text; while(*p==' ' || *p=='\t') ++p;
    r->module_kind=(unsigned char)(*p>='0' && *p<='9');
    r->phase=3; return BASIC_OP_SUBMIT;
}
static unsigned char next(basic_runtime* r) {
    char arguments[APP_INPUT_BUFFER]; char* argv[APP_MAX_ARGS]; int argc;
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
        basic_report(&r->interpreter);
        if(r->phase==4) return BASIC_OP_DONE;
        return prompt(r);
    }
    return prompt(r);
}
const basic_control_api app_overlay_api={{app_overlay_store},next};
