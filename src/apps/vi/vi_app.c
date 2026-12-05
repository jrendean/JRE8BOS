#include "vi.h"
#include "app_common.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include <string.h>
static vi_state state;
static unsigned char cache_object;
static const unsigned int editor_exact[4]={VI_CODE_BYTES,VI_CODE_ENTRY,VI_CODE_BSS,VI_CODE_BSS_BYTES};
static unsigned char transfer(void* context,unsigned int at,unsigned char* data,unsigned int n,unsigned char write) {
    unsigned int done;
    unsigned char id=*(unsigned char*)context;
    if(write) return app_mem_bank_object_write(id,at,data,n,&done)==MEMORY_BANK_OK && done==n;
    return app_mem_bank_object_read(id,at,data,n,&done)==MEMORY_BANK_OK && done==n;
}
static unsigned char create(unsigned int capacity,unsigned char* id) {
    unsigned char banks[2],count=0,object;
    unsigned int remaining=capacity;
    while(remaining) {
        if(app_mem_bank_alloc(&banks[count])!=MEMORY_BANK_OK) break;
        ++count; remaining=remaining>16384U?remaining-16384U:0;
    }
    if(!remaining && app_mem_bank_object_register("VI",capacity,banks,count,&object)==MEMORY_BANK_OK) {
        *id=object; return 1;
    }
    while(count) app_mem_bank_free(banks[--count]); return 0;
}
static const vi_api* restore(void) {
    unsigned int at=0,n,done;
    while(at<VI_CODE_BYTES) {
        n=VI_CODE_BYTES-at; if(n>APP_TEXT_CHUNK) n=APP_TEXT_CHUNK;
        if(app_mem_bank_object_read(cache_object,at,state.text.scratch,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        memcpy((void*)(APP_OVERLAY_BASE+at),state.text.scratch,n); at+=n;
    }
    memset((void*)VI_CODE_BSS,0,VI_CODE_BSS_BYTES);
    return (const vi_api*)VI_CODE_ENTRY;
}
void transient_main(void) {
    char arguments[APP_INPUT_BUFFER]; char* argv[3];
    const vi_api* editor;
    const app_file_overlay_api* writer;
    unsigned char operation,failed=0;
    /* Cached COM launches clear BSS, but do not restore initialized DATA.
     * Only release objects acquired by this invocation, including early errors. */
    state.object=cache_object=255;
    if(app_get_args(arguments,argv,3)!=2 || !app_path_resolve(argv[1],state.path,sizeof state.path,1)) {
        app_puts("Usage: VI <file> (ASCII, 32767 bytes maximum)\n"); app_exit(1); return;
    }
    if(!create(VI_CAPACITY,&state.object) || !create(VI_CODE_BYTES,&cache_object)) {
        app_puts("VI: needs three free RAM banks and two object slots\n"); failed=1;
    } else {
        state.text.transfer=transfer; state.text.context=&state.object;
        state.text.capacity=state.text.gap_end=VI_CAPACITY;
        editor=(const vi_api*)app_overlay_load("\\OS\\VI.OVL",APP_OVERLAY_VI,sizeof *editor,editor_exact);
        if(!editor || !editor->cache.store(cache_object,0,VI_CODE_BYTES,state.text.scratch)) {
            app_puts("VI: cannot load OS/VI.OVL\n"); failed=1;
        } else for(;;) {
            operation=editor->run(&state);
            if(operation==VI_QUIT) break;
            writer=(const app_file_overlay_api*)app_overlay_load("\\OS\\FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *writer,0);
            if(writer && writer->replace_object(state.path,state.object,state.text.capacity-(state.text.gap_end-state.text.gap_start),state.text.scratch)==FAT_OK) {
                state.dirty=0; strcpy(state.message,"Written");
                if(state.quit_after_save) break;
            } else { strcpy(state.message,"Save failed; buffer retained. Retry :w or :q! to discard"); state.quit_after_save=0; }
            editor=restore();
            if(!editor) { app_puts("VI: cannot restore editor from RAM\n"); failed=1; break; }
        }
    }
    if(state.object!=255) app_mem_bank_object_release(state.object);
    if(cache_object!=255) app_mem_bank_object_release(cache_object);
    app_exit(failed || state.load_error);
}
