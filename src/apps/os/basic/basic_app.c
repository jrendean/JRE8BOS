#include "basic_runtime.h"
typedef char basic_control_cache_fits[(BASIC_CONTROL_BYTES<=65535U-BASIC_CONTROL_OFFSET)?1:-1];
#include "app_common.h"
#include "platform.h"
#include "basic_overlay.h"
#include "basic_io.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>
#include "basic_mouse_queue.h"

static void console_output(char);
static unsigned char cancel(void);
static int key(void);
static int query(unsigned char);
static unsigned char event(os_input_event_t*);
/* Initialize the live context directly, rather than retaining a second host
 * callback table. Unspecified interpreter fields start at zero as before. */
static basic_runtime runtime={
    {{console_output,cancel,0,0,0,0,0,0,0,key,query
#ifdef JRE8BOS_APP
      ,0 /* math service, bound at startup */
#endif
    }},
    0,0,0,0,0, /* phase, file mode, operation, save, module */
    0,0,0,0,BASIC_NO_STORE, /* graphics, audio, service state */
    {0,0,0,0,0,0,0,0,0,0,0,0,0,-1,-1},{OS_INVALID_HANDLE,OS_INVALID_HANDLE},event,{0},
    0,0,BASIC_NO_STORE,0,app_overlay_load,{0}
};
#define interpreter runtime.interpreter
#define input interpreter.text
static unsigned char cache_valid,device_slot_owner;
/* Page-rounded high-water extent overwritten since a verified engine image. */
static unsigned char engine_dirty;
static unsigned char io_store=BASIC_NO_STORE;
#define state_store runtime.service_store
#ifdef _Z80
/* Keep the shared interpreter layout unchanged. Restore code through a fixed
 * buffer below the mapped bank window, checking input between chunks. */
static unsigned char restore_buffer[256];
static os_input_event_t events[32];
#define event_next(n) ((unsigned char)(((n)+1)&31))
static unsigned char event_head,event_tail;
#else
#define event_next(n) (((n)+4)&(BASIC_INPUT_BYTES-1))
typedef char event_ring_layout[(sizeof(os_input_event_t)==4 &&
    !(BASIC_INPUT_OFFSET&(BASIC_INPUT_BYTES-1)))?1:-1];
static unsigned int event_head,event_tail;
#endif
static unsigned char event_lost,characters[16],char_head,char_tail,break_pending;
/* io is scratch at every module return; text, variables and mail survive. */
#define engine_buffer ((unsigned char*)interpreter.io)
static const basic_overlay_api* engine;
#ifdef BASIC_INPUT_DIAGNOSTICS
static unsigned char traced_host_loss;
static void trace_loss(const char* reason) {
    if(!runtime.graphics) { app_puts("BASIC input: "); app_puts(reason); app_putc('\n'); }
}
static void trace_detail(const char* reason,unsigned char value) {
    if(!runtime.graphics) {
        app_puts("BASIC input: "); app_puts(reason); app_put_hex8(value); app_putc('\n');
    }
}
#endif


static void console_output(char c) {
    if(runtime.graphics) interpreter.error=BASIC_UNSUPPORTED;
    else app_putc(c);
}
/* Discard a failed/full retained queue and report one loss sample. */
static void mark_event_loss(void) { event_tail=event_head; event_lost=1; }
static unsigned char capture_one(void) {
    os_input_event_t event;
#ifdef _6502
    unsigned int done,next;
#else
    unsigned char next;
#endif
    if(!app_input_poll(&event)) return 0;
#ifdef BASIC_INPUT_DIAGNOSTICS
    if(event.type==INPUT_ADAPTER_MSG_STATUS && event.value_lo==INPUT_ADAPTER_STATUS_PS2_RX_ERROR) {
        traced_host_loss=1;
        trace_detail(event.device==INPUT_ADAPTER_DEV_MOUSE?"mouse RX error $":"keyboard RX error $",event.value_hi);
        return 1;
    }
    if(event.type==INPUT_ADAPTER_MSG_STATUS && event.device==0) {
        if(event.value_lo==INPUT_ADAPTER_STATUS_BAD_FRAME) {
            traced_host_loss=1;
            trace_detail("invalid frame $",event.value_hi);
            return 1;
        }
        if(event.value_lo==INPUT_ADAPTER_STATUS_INPUT_LOST && !event.value_hi) {
            if(!traced_host_loss) trace_loss("adapter overflow");
            traced_host_loss=0;
        }
    }
#endif
#ifdef _Z80
    next=basic_mouse_push(&event);
    if(next) {
        if(next==2) {
            event_lost=1;
#ifdef BASIC_INPUT_DIAGNOSTICS
            trace_loss("motion accumulator overflow");
#endif
        }
        return 1;
    }
#endif
    if(event.type==INPUT_ADAPTER_MSG_KEY_CHAR && event.device==0) {
        if(event.value_lo==3) { break_pending=1; return 0; }
        else {
            next=(unsigned char)((char_head+1)&15);
            if(next!=char_tail) { characters[char_head]=event.value_lo; char_head=next; }
            else {
                event_lost=1;
#ifdef BASIC_INPUT_DIAGNOSTICS
                trace_loss("character queue overflow");
#endif
            }
        }
    }
    next=event_next(event_head);
    if(next==event_tail) {
        mark_event_loss();
#ifdef BASIC_INPUT_DIAGNOSTICS
        trace_loss("event queue overflow");
#endif
#ifdef _Z80
        basic_mouse_reset();
#endif
    }
    else {
#ifdef _6502
        if(app_mem_bank_object_write(state_store,BASIC_INPUT_OFFSET|event_head,
            (const unsigned char*)&event,4,&done)!=MEMORY_BANK_OK || done!=4) {
            mark_event_loss(); return 1;
        }
#else
        events[event_head]=event;
#endif
        event_head=next;
    }
#ifdef _Z80
    /* Yield after a character so the longer mouse batch cannot flood INKEY. */
    return event.type!=INPUT_ADAPTER_MSG_KEY_CHAR;
#else
    return 1;
#endif
}
#define capture basic_input_capture
void basic_input_capture(void) {
#ifdef _Z80
    unsigned char budget=32;
#else
    unsigned char budget=8;
#endif
    if(state_store==BASIC_NO_STORE) return;
    while(budget-- && capture_one()) {}
}
static int key(void)
{
    unsigned char c;
    if(char_head==char_tail) capture();
    /* INPUT consumes its cancellation here, ahead of buffered characters.
     * Discard that cancelled edit instead of prefixing the next INPUT. */
    if(break_pending) { break_pending=0; char_tail=char_head; return 3; }
    if(char_head==char_tail) return -1;
    c=characters[char_tail]; char_tail=(unsigned char)((char_tail+1)&15); return c;
}
static unsigned char cancel(void) {
    unsigned char result; capture(); result=break_pending; break_pending=0; return result;
}
#ifdef _6502
static unsigned char bank_read(unsigned char object,unsigned int offset,void* data,unsigned int length) {
    unsigned int done;
    return app_mem_bank_object_read(object,offset,(unsigned char*)data,length,&done)==MEMORY_BANK_OK && done==length;
}
#endif
static unsigned char event(os_input_event_t* out) {
    static const os_input_event_t lost={INPUT_ADAPTER_MSG_STATUS,0,INPUT_ADAPTER_STATUS_INPUT_LOST,0};
    /* A retained backlog must not starve the physical adapter while POLL
     * drains it. Keep the same bounded capture budget on every event read. */
    capture();
    /* Capture can itself lose the backlog and retain fresh state. Publish its
     * marker first, so the consumer cannot clear that fresh state afterwards. */
    if(event_lost) goto emit_loss;
    if(event_head==event_tail) {
#ifdef _Z80
        return basic_mouse_pop(out);
#else
        return 0;
#endif
    }
#ifdef _6502
    if(!bank_read(state_store,BASIC_INPUT_OFFSET|event_tail,out,4)) {
        mark_event_loss(); goto emit_loss;
    }
#else
    *out=events[event_tail];
#endif
    event_tail=event_next(event_tail); return 1;
emit_loss:
    event_lost=0; *out=lost; return 1;
}
static int query(unsigned char index) {
    return runtime.values[index];
}

static void release_object(unsigned char id) {
    if(id!=BASIC_NO_STORE) (void)app_mem_bank_object_release(id);
}
static void cleanup(void) {
    release_object(runtime.gw_store);
    release_object(interpreter.string_store);
    release_object(interpreter.active);
    release_object(interpreter.spare);
}

/* Inactive source is scratch between editing/LOAD operations. Keep a validated
 * engine payload there for this command; no new banks or catalog slots. Fixed
 * code and bounce buffers stay visible while the resident bank service maps. */
unsigned char basic_module_restore(unsigned char store,unsigned int offset,void* data,unsigned int length) {
    unsigned int n;
#ifdef _Z80
    unsigned int done;
#endif
    while(length) {
#ifdef _6502
        n=length; if(n>512) n=512;
        if(!bank_read(store,offset,data,n)) return 0;
#else
        n=length; if(n>sizeof restore_buffer) n=sizeof restore_buffer;
        if(app_mem_bank_object_read(store,offset,restore_buffer,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        memcpy(data,restore_buffer,n);
#endif
        data=(char*)data+n; offset+=n; length-=n;
        capture();
    }
    return 1;
}
unsigned char basic_engine_transfer(void) {
    return engine->cache.store(interpreter.spare,0,BASIC_ENGINE_BYTES,engine_buffer);
}
typedef struct { unsigned int exact[4],offset; unsigned char kind,mask; const char* path; unsigned char inverse,pages; } module;
typedef char module_descriptor_size[(sizeof(module)==16)?1:-1];
typedef char engine_data_prefix_fits[(BASIC_ENGINE_DATA_BYTES<=256)?1:-1];
#define DIRTY_PAGES(bss,size) (((bss)+(size)-APP_OVERLAY_BASE+255U)>>8)
static const module modules[9]={
    {{BASIC_CONTROL_BYTES,BASIC_CONTROL_ENTRY,BASIC_CONTROL_BSS,BASIC_CONTROL_BSS_BYTES},BASIC_CONTROL_OFFSET,APP_OVERLAY_BASICCTL,1,"\\OS\\BASICCTL.OVL",254,DIRTY_PAGES(BASIC_CONTROL_BSS,BASIC_CONTROL_BSS_BYTES)},
    {{BASIC_DEVICE_BYTES,BASIC_DEVICE_ENTRY,BASIC_DEVICE_BSS,BASIC_DEVICE_BSS_BYTES},BASIC_DEVICE_OFFSET,APP_OVERLAY_BASICDEV,2,"\\OS\\BASICDEV.OVL",253,DIRTY_PAGES(BASIC_DEVICE_BSS,BASIC_DEVICE_BSS_BYTES)},
    {{BASIC_ENGINE_BYTES,BASIC_ENGINE_ENTRY,BASIC_ENGINE_BSS,BASIC_ENGINE_BSS_BYTES},0,APP_OVERLAY_BASIC,4,"\\OS\\BASIC.OVL",251,DIRTY_PAGES(BASIC_ENGINE_BSS,BASIC_ENGINE_BSS_BYTES)},
    {{BASIC_IO_BYTES_IMAGE,BASIC_IO_ENTRY,BASIC_IO_BSS,BASIC_IO_BSS_BYTES},16384,APP_OVERLAY_BASICIO,8,"\\OS\\BASICIO.OVL",247,DIRTY_PAGES(BASIC_IO_BSS,BASIC_IO_BSS_BYTES)},
    {{BASIC_STR_BYTES,BASIC_STR_ENTRY,BASIC_STR_BSS,BASIC_STR_BSS_BYTES},32768U,APP_OVERLAY_BASICSTR,16,"\\OS\\BASICSTR.OVL",239,DIRTY_PAGES(BASIC_STR_BSS,BASIC_STR_BSS_BYTES)},
    {{BASIC_MEM_BYTES,BASIC_MEM_ENTRY,BASIC_MEM_BSS,BASIC_MEM_BSS_BYTES},49152U,APP_OVERLAY_BASICMEM,32,"\\OS\\BASICMEM.OVL",31,DIRTY_PAGES(BASIC_MEM_BSS,BASIC_MEM_BSS_BYTES)},
    {{BASIC_FIL_BYTES,BASIC_FIL_ENTRY,BASIC_FIL_BSS,BASIC_FIL_BSS_BYTES},49152U,APP_OVERLAY_BASICFIL,64,"\\OS\\BASICFIL.OVL",31,DIRTY_PAGES(BASIC_FIL_BSS,BASIC_FIL_BSS_BYTES)},
    {{BASIC_EXT_BYTES,BASIC_EXT_ENTRY,BASIC_EXT_BSS,BASIC_EXT_BSS_BYTES},49152U,APP_OVERLAY_BASICEXT,128,"\\OS\\BASICEXT.OVL",31,DIRTY_PAGES(BASIC_EXT_BSS,BASIC_EXT_BSS_BYTES)},
    {{BASIC_RTC_BYTES,BASIC_RTC_ENTRY,BASIC_RTC_BSS,BASIC_RTC_BSS_BYTES},BASIC_DEVICE_OFFSET,APP_OVERLAY_BASICRTC,2,"\\OS\\BASICRTC.OVL",253,DIRTY_PAGES(BASIC_RTC_BSS,BASIC_RTC_BSS_BYTES)}
};
#ifdef __CC65__
#pragma register-vars (on)
#endif
static void* load_module(unsigned char index) {
    register const module* m=&modules[index]; void* api; unsigned char mask=m->mask;
    unsigned char store=mask<4?state_store:index>=4?io_store:interpreter.spare;
    unsigned int bytes=m->exact[0];
    if(index!=2 && m->pages>engine_dirty) engine_dirty=m->pages;
    if(index==2 && engine_dirty<DIRTY_PAGES(APP_OVERLAY_BASE+BASIC_ENGINE_BYTES,0))
        bytes=(unsigned int)engine_dirty<<8;
    /* The device and source services share the image above saved device
     * state. An owner change invalidates the old image before any write. */
    if(mask==2 && index!=device_slot_owner) {
        cache_valid&=253; device_slot_owner=index;
    }
    if((cache_valid&mask) && basic_module_restore(store,m->offset,(void*)APP_OVERLAY_BASE,bytes)) {
        memset((void*)m->exact[2],0,m->exact[3]); api=(void*)m->exact[1];
    } else {
        /* Sibling roles share one cache slot; clear its other owner before writes. */
        cache_valid&=m->inverse;
        api=app_overlay_load(m->path,m->kind,4,m->exact);
        if(api && mask && store!=BASIC_NO_STORE && ((const app_overlay_cache_api*)api)->store(store,m->offset,m->exact[0],engine_buffer)) cache_valid|=mask;
    }
    /* The compiler/link gates put all mutable engine DATA in the first page.
     * Only the untouched CODE/RODATA suffix survives. A failed load clears
     * its cache-valid bit, so it must reload fully before reuse is possible. */
    if(index==2) engine_dirty=1;
    return api;
}
static unsigned char device(unsigned char stopping) {
    const basic_device_api* api=(const basic_device_api*)load_module(1);
    if(!api) { interpreter.error=BASIC_IO; return 0; }
    runtime.service_operation=(cache_valid&2)?stopping:2;
    api->execute(&runtime); return (unsigned char)(!stopping || (!runtime.graphics && !runtime.audio));
}
void transient_main(void) {
    union {
        const basic_control_api* control;
        const basic_io_api* io;
        const app_file_overlay_api* writer;
    } service;
#ifdef BASIC_INPUT_DIAGNOSTICS
    app_puts("BASIC input diagnostics\n");
#endif
    state_store=runtime.gw_store=interpreter.active=interpreter.spare=interpreter.array_store=interpreter.string_store=BASIC_NO_STORE;
    runtime.phase=0; /* The shell may rerun this initialized image from cache. */
    for(;;) {
        if(interpreter.request && interpreter.request!=BASIC_REQUEST_COMMIT && !interpreter.error) {
            runtime.module_kind=3+(interpreter.request>>4);
            runtime.operation=interpreter.request==BASIC_REQUEST_DEVICE?BASIC_OP_DEVICE:BASIC_OP_IO;
        } else if((runtime.operation==BASIC_OP_IO || runtime.operation==BASIC_OP_DEVICE) &&
                interpreter.request!=BASIC_REQUEST_COMMIT) runtime.operation=BASIC_OP_RESUME;
        else {
            service.control=(const basic_control_api*)load_module(0);
            if(!service.control) { runtime.operation=1; break; }
            runtime.operation=service.control->next(&runtime);
        }
        if(runtime.operation==BASIC_OP_DONE) break;
        if(runtime.operation==BASIC_OP_IO) {
            service.io=(const basic_io_api*)load_module(runtime.module_kind);
            /* CLOSE borrows the spare source prefix, including the engine cache. */
            if(interpreter.request==BASIC_REQUEST_OUTPUT_CLOSE) cache_valid&=251;
            if(service.io) service.io->execute(&interpreter);
            else { interpreter.error=BASIC_IO; interpreter.request=interpreter.clock_resume=0; }
        } else if(runtime.operation==BASIC_OP_WRITE) {
            engine_dirty=255; /* Unpinned writer may replace the whole region. */
            service.writer=(const app_file_overlay_api*)app_overlay_load("\\OS\\FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *service.writer,0);
            if(!service.writer || service.writer->replace_object(BASIC_WRITE_JOB.name,BASIC_WRITE_JOB.store,BASIC_WRITE_JOB.length,(unsigned char*)interpreter.io)!=FAT_OK)
                interpreter.error=BASIC_IO;
        } else if(runtime.operation==BASIC_OP_DEVICE || runtime.operation==BASIC_OP_STOP) {
            if(runtime.operation==BASIC_OP_DEVICE) interpreter.request=0;
            if(!device((unsigned char)(runtime.operation==BASIC_OP_STOP)) && (runtime.graphics || runtime.audio)) { runtime.operation=2; break; }
        } else {
            engine=(const basic_overlay_api*)load_module(2); if(!engine) { runtime.operation=3; break; }
            if(runtime.operation==BASIC_OP_INIT) {
                engine->init(&interpreter,&interpreter.host); interpreter.transfer_capture=capture;
                state_store=interpreter.active; io_store=interpreter.spare;
            } else if(runtime.operation==BASIC_OP_LOAD) {
                cache_valid&=243; (void)engine->load(&interpreter,input);
            } else if(runtime.operation==BASIC_OP_SUBMIT) {
                runtime.save_pending=0;
                if(runtime.module_kind) cache_valid&=243;
                (void)engine->submit(&interpreter,input);
            } else if(runtime.operation==BASIC_OP_RESUME) {
                if(interpreter.pending==BASIC_PENDING_LOAD) cache_valid&=243;
                (void)engine->resume(&interpreter);
            }
            if(!(cache_valid&4) && interpreter.spare!=BASIC_NO_STORE)
                if(basic_engine_transfer()) cache_valid|=4;
        }
    }
    if(runtime.graphics || runtime.audio) (void)device(1);
    if(runtime.operation) { app_puts("cannot load "); app_puts(modules[runtime.operation-1].path+1); app_putc('\n'); }
    cleanup(); app_exit(runtime.operation|interpreter.error);
}
