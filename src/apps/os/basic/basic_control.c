#include "basic_runtime.h"
#include "app_overlay.h"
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

/* No evaluator frame survives a graphics or console transfer. */
static void emit(register basic_runtime* r,unsigned int length) {
    const unsigned char* p=(const unsigned char*)basic_string_message.value;
    if(r->graphics) {
        if(r->text_cursor.y<30 && !app_bitmap_text(&r->text_cursor,p,length,display_checkpoint)
           && !r->interpreter.error) r->interpreter.error=BASIC_IO;
        r->print_column=r->text_cursor.x;
    } else while(length--) {
        unsigned char c=*p++;
        app_putc((char)c);
        if(c=='\n' || c=='\r' || ++r->print_column==80) r->print_column=0;
    }
}
static void display_item(register basic_runtime* r) {
    char* bytes=basic_string_message.value;
    unsigned int n=basic_string_message.length;
    unsigned char pad=1;
    if(r->graphics) {
        if(r->graphics&4) { r->text_cursor.x=r->text_cursor.y=0; r->graphics&=251; }
        if(!basic_store_read(&r->interpreter,r->service_store,BASIC_STATE_OFFSET+offsetof(basic_device_state,color),
                             (char*)&r->text_cursor.foreground,2)) { r->interpreter.error=BASIC_IO; return; }
    }
    if(basic_string_message.start) {
        if(*bytes!='-') { memmove(bytes+1,bytes,n); bytes[0]=' '; ++n; }
        bytes[n++]=' ';
    }
    if(basic_string_message.target.selector=='\n') bytes[n++]='\n';
    emit(r,n);
    if(!r->interpreter.error && basic_string_message.target.selector==',') {
        pad=(unsigned char)(14-r->print_column%14);
        if(r->print_column+pad>=(r->graphics?40:80)) { pad=1; bytes[0]='\n'; }
        else memset(bytes,' ',pad);
        emit(r,pad);
    }
}

static unsigned char submit(register basic_runtime* r) {
    r->interpreter.request=BASIC_REQUEST_SOURCE; r->module_kind=8; return BASIC_OP_IO;
}
static unsigned char prompt(register basic_runtime* r) {
    const char* p;
    r->print_column=0;
    app_puts("Ready\n"); app_getline(r->interpreter.text,sizeof r->interpreter.text);
    p=r->interpreter.text;
    if((p[0]=='B' || p[0]=='b') && (p[1]=='Y' || p[1]=='y') &&
       (p[2]=='E' || p[2]=='e') && !p[3]) return BASIC_OP_DONE;
    while(*p==' ' || *p=='\t') ++p;
    r->module_kind=(unsigned char)(*p>='0' && *p<='9');
    r->phase=3; return submit(r);
}
#ifdef __CC65__
#pragma register-vars (on)
#endif
static unsigned char next(register basic_runtime* r) {
    char arguments[APP_INPUT_BUFFER]; char* argv[APP_MAX_ARGS]; int argc;
    if(!r->phase) {
        /* Cached .COM entry clears BSS, but initialized runtime data survives.
         * Preserve the fixed callback pointer; reset mutable service values. */
        r->interpreter.request=0;
        memcpy(&r->file_mode,service_defaults,sizeof service_defaults);
        r->output.channel=r->output.printing=0;
    }
    if(r->save_pending==2) {
        if(r->operation!=BASIC_OP_WRITE) return BASIC_OP_WRITE;
        r->save_pending=0;
        r->output.channel=0; r->interpreter.request=0;
        return BASIC_OP_RESUME;
    }
    if(r->interpreter.request==BASIC_REQUEST_COMMIT && !r->interpreter.error) {
        register basic* b=&r->interpreter;
        if(b->pending==BASIC_PENDING_SUBMIT) return BASIC_OP_SUBMIT;
        b->host.read=basic_store_read; b->host.write=basic_store_write;
        b->host.create=basic_store_create; b->host.release=basic_store_release;
        b->request=0;
        if(basic_string_message.mid==BASIC_STRING_DISPLAY) {
            if(r->output.printing) {
                b->request=BASIC_REQUEST_OUTPUT_DATA; r->module_kind=8; return BASIC_OP_IO;
            }
            basic_string_message.mid=0; display_current=b;
            display_item(r);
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
        r->interpreter.host.math=(const basic_math_api*)r->load_aux("\\OS\\BASICNUM.OVL",
            APP_OVERLAY_BASICNUM,sizeof(basic_math_api),0);
        if(!r->interpreter.host.math) {
            app_puts("cannot load OS\\BASICNUM.OVL\n");
            r->interpreter.error=BASIC_IO; return BASIC_OP_DONE;
        }
        r->phase=1; return BASIC_OP_INIT;
    }
    if(r->phase==1) {
        if(r->interpreter.error) { basic_report(&r->interpreter); return BASIC_OP_DONE; }
        argc=app_get_args(arguments,argv,APP_MAX_ARGS);
        r->interpreter.clock_resume=r->print_column=r->lcd_ready=0;
        if(argc>2) { app_puts("Usage: BASIC [file.bas]\n"); r->interpreter.error=BASIC_SYNTAX; return BASIC_OP_DONE; }
        r->file_mode=(unsigned char)(argc==2);
        if(r->file_mode) {
            if(strlen(argv[1])>=sizeof r->interpreter.text) { r->interpreter.error=BASIC_FULL; return BASIC_OP_DONE; }
            strcpy(r->interpreter.text,argv[1]);
            r->phase=2; return BASIC_OP_LOAD;
        }
        app_puts("JRE8BOS BASIC\nBYE returns to JRE8BOS\n");
    } else if(r->phase==2) {
        if(r->interpreter.error) { basic_report(&r->interpreter); return BASIC_OP_DONE; }
        strcpy(r->interpreter.text,"RUN"); r->module_kind=0; r->phase=4; return submit(r);
    } else {
        if(r->interpreter.request && !r->interpreter.error) {
            if(r->interpreter.request==BASIC_REQUEST_DEVICE) return BASIC_OP_DEVICE;
            r->module_kind=3+(r->interpreter.request>>4);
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
