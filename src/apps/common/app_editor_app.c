#include "app_editor.h"
#include "app_common.h"
#include "app_overlay.h"
#include "app_file_overlay.h"
#include "app_file_picker.h"
#include <string.h>
static app_editor_state state;
typedef char absolute_name_fits[(sizeof state.command>OS_PATH_MAX)?1:-1];
static unsigned char cache_object;
#define EDITOR_RESIDENT (EDITOR_CODE_BSS+EDITOR_CODE_BSS_BYTES-APP_OVERLAY_BASE)
#define LIBRARY_OFFSET EDITOR_RESIDENT
#define WORK_OFFSET (EDITOR_RESIDENT+ELIB_CODE_BYTES)
#ifdef APP_EDITOR_MODELESS
#define CACHE_BYTES (0UL+WORK_OFFSET+APP_EDITOR_WORK_BYTES+APP_EDITOR_SCREEN_BYTES)
#else
#define CACHE_BYTES (0UL+WORK_OFFSET+APP_EDITOR_WORK_BYTES)
#endif
typedef char editor_cache_fits[(CACHE_BYTES<=65535UL)?1:-1];
static const unsigned int library_exact[4]={ELIB_CODE_BYTES,ELIB_CODE_ENTRY,ELIB_CODE_BSS,ELIB_CODE_BSS_BYTES};
static const unsigned int editor_exact[4]={EDITOR_CODE_BYTES,EDITOR_CODE_ENTRY,EDITOR_CODE_BSS,EDITOR_CODE_BSS_BYTES};
#ifdef __CC65__
/* Synchronous OS bank copies cannot reenter this adapter. */
#pragma static-locals(on)
#endif
static unsigned char transfer(void* context,unsigned int at,unsigned char* data,unsigned int n,unsigned char write) {
    unsigned int done;
    unsigned char id=*(unsigned char*)context;
    if(write) return app_mem_bank_object_write(id,at,data,n,&done)==MEMORY_BANK_OK && done==n;
    return app_mem_bank_object_read(id,at,data,n,&done)==MEMORY_BANK_OK && done==n;
}
#ifdef __CC65__
#pragma static-locals(off)
/* Allocation is serialized during launch/buffer creation. Reuse its bounded
 * counters to reduce 6502 stack-indexing code without widening app memory. */
#pragma static-locals(on)
#endif
static unsigned char create(unsigned int capacity,unsigned char* id) {
    unsigned char banks[MEMORY_BANK_OBJECT_MAX_BANKS],count=0,object;
    unsigned int remaining=capacity;
    while(remaining) {
        if(app_mem_bank_alloc(&banks[count])!=MEMORY_BANK_OK) break;
        ++count; remaining=remaining>16384U?remaining-16384U:0;
    }
    if(!remaining && app_mem_bank_object_register(EDITOR_NAME,capacity,banks,count,&object)==MEMORY_BANK_OK) {
        *id=object; return 1;
    }
    while(count) app_mem_bank_free(banks[--count]); return 0;
}
#ifdef __CC65__
#pragma static-locals(off)
#endif
#ifdef __CC65__
/* Restore is synchronous and cannot reenter the fixed frontend. */
#pragma static-locals(on)
#endif
static unsigned char restore_image(unsigned int offset,unsigned int length,unsigned int bss,unsigned int bss_bytes) {
    unsigned int at=0,n,done;
    while(at<length) {
        n=length-at; if(n>APP_TEXT_CHUNK) n=APP_TEXT_CHUNK;
        if(app_mem_bank_object_read(cache_object,offset+at,state.text.scratch,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        memcpy((void*)(APP_OVERLAY_BASE+at),state.text.scratch,n); at+=n;
    }
    if(bss_bytes) memset((void*)bss,0,bss_bytes);
    return 1;
}
#ifdef __CC65__
#pragma static-locals(off)
#endif
void transient_main(void) {
    char arguments[APP_INPUT_BUFFER];char* argv[3];
    
    const app_editor_api* editor;const app_editor_library_api* library;const app_file_overlay_api* writer;
    unsigned char operation,failed=0,new_object;
    int argc;
    state.object=state.other.object=cache_object=255;
#ifdef APP_EDITOR_MODELESS
    state.pick=app_file_picker;state.dialog=app_overlay_load;
    state.dialog_paths[0]="/OS/EDIALOG.OVL";state.dialog_paths[1]="/OS/EPROMPT.OVL";
#else
    state.pick=0;state.dialog=0;
#endif
    argc=app_get_args(arguments,argv,3);
#ifdef APP_EDITOR_MODELESS
    if(argc==1) {state.path[0]=0;state.loaded=state.insert=1;}
    else
#endif
    if(argc!=2 || !app_path_resolve(argv[1],state.path,sizeof state.path,1)) {
#ifdef APP_EDITOR_MODELESS
        app_puts("EDIT [file]\n");app_exit(1);return;
#else
        app_puts("Usage: " EDITOR_NAME " <file> (ASCII, max 32767)\n");app_exit(1);return;
#endif
    }
    if(!create(APP_EDITOR_CAPACITY,&state.object) || !create((unsigned int)CACHE_BYTES,&cache_object)) {
        app_puts(EDITOR_NAME ": needs two object slots/banks\n");failed=1;
    } else {
        state.text.transfer=state.work=transfer;state.text.context=&state.object;state.work_context=&cache_object;
        state.work_base=WORK_OFFSET;state.text.capacity=state.text.gap_end=APP_EDITOR_CAPACITY;
        library=(const app_editor_library_api*)app_overlay_load("A:/OS/ELIB.OVL",APP_OVERLAY_ELIB,sizeof *library,library_exact);
        if(!library || !library->cache.store(cache_object,LIBRARY_OFFSET,ELIB_CODE_BYTES,state.text.scratch)) {
            app_puts(EDITOR_NAME ": cannot load OS/ELIB.OVL\n");failed=1;goto cleanup;
        }
        editor=(const app_editor_api*)app_overlay_load(EDITOR_MODULE,EDITOR_KIND,sizeof *editor,editor_exact);
        if(!editor || !editor->cache.store(cache_object,0,EDITOR_RESIDENT,state.text.scratch)) {
            app_puts(EDITOR_NAME ": cannot load " EDITOR_MODULE_LABEL "\n");failed=1;
        } else for(;;) {
            operation=state.action?APP_EDITOR_ACTION:editor->run(&state);
            if(operation==APP_EDITOR_QUIT) break;
            if(operation==APP_EDITOR_ACTION) {
                if(!editor->cache.store(cache_object,0,EDITOR_RESIDENT,state.text.scratch) ||
                   !restore_image(LIBRARY_OFFSET,ELIB_CODE_BYTES,ELIB_CODE_BSS,ELIB_CODE_BSS_BYTES)) {failed=1;break;}
                library=(const app_editor_library_api*)ELIB_CODE_ENTRY;library->execute(&state);
                if(!restore_image(0,EDITOR_RESIDENT,0,0)) {failed=1;break;}
                editor=(const app_editor_api*)EDITOR_CODE_ENTRY;continue;
            }
            if(operation==APP_EDITOR_LOAD_FAILED) {
                if(state.other.object==255) {app_puts(EDITOR_NAME ": Cannot load: I/O/type/size\n");failed=1;break;}
                app_mem_bank_object_release(state.object);state.action=APP_EDITOR_DROP;
                strcpy(state.message,"Load failed; previous buffer retained");continue;
            }
            if(operation==APP_EDITOR_CLOSE) {
                if(state.other.object==255) break;
                app_mem_bank_object_release(state.object);state.action=APP_EDITOR_DROP;continue;
            }
            if(operation==APP_EDITOR_OPEN) {
                if(create(APP_EDITOR_CAPACITY,&new_object)) {state.action=APP_EDITOR_ADOPT;state.action_reg=new_object;}
                else strcpy(state.message,"No buffer RAM");
                continue;
            }
            writer=(const app_file_overlay_api*)app_overlay_load("A:/OS/FWRITE.OVL",APP_OVERLAY_FWRITE,sizeof *writer,0);
            /* Canonical names must not be rebased by FWRITE. The consumed
             * command buffer has room for '/' plus the full canonical path
             * and stays separate from the bank-transfer source scratch. */
            state.command[0]='/';strcpy(state.command+1,state.requested);
            if(writer && writer->replace_object(state.command,state.object,(state.text.capacity-(state.text.gap_end-state.text.gap_start)),state.text.scratch)==FAT_OK) {
                state.dirty=0;state.undo.dirty=1;strcpy(state.path,state.requested);
                strcpy(state.message,"Written");
                if(state.quit_after_save) {
                    if(state.other.object==255 || !state.other.dirty) break;
                    strcpy(state.message,"Other file unsaved");state.quit_after_save=0;
                }
            } else {strcpy(state.message,"Save failed; buffer retained");state.quit_after_save=0;}
            /* File commands were dispatched through ACTION, which cached the
             * complete UI and shadow. Preserve them across the FAT writer. */
            state.requested[0]=0;editor=restore_image(0,EDITOR_RESIDENT,0,0)?(const app_editor_api*)EDITOR_CODE_ENTRY:0;
            if(!editor) {app_puts(EDITOR_NAME ": restore failed\n");failed=1;break;}
        }
    }
cleanup:
    if(state.object!=255) app_mem_bank_object_release(state.object);
    if(state.other.object!=255) app_mem_bank_object_release(state.other.object);
    if(cache_object!=255) app_mem_bank_object_release(cache_object);
    app_exit(failed);
}
