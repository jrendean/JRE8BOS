#ifndef APP_EDITOR_H
#define APP_EDITOR_H
#include "app_text_buffer.h"
#include "app_overlay_cache.h"
#include "os.h"
#define APP_EDITOR_CAPACITY 32767U
#define APP_EDITOR_REGISTERS 27
#ifndef APP_EDITOR_SLOT_BYTES
#define APP_EDITOR_SLOT_BYTES 1024U
#endif
#define APP_EDITOR_WORK_BYTES ((APP_EDITOR_REGISTERS+2)*APP_EDITOR_SLOT_BYTES)
/* EDIT's 25x80 character shadow follows history in the same object.
 * It is private UI storage; library/history operations never touch it. */
#define APP_EDITOR_SCREEN_BYTES 2000U
enum { APP_EDITOR_EDIT=0,APP_EDITOR_SAVE=1,APP_EDITOR_QUIT=2,APP_EDITOR_OPEN=3,
       APP_EDITOR_CLOSE=4,APP_EDITOR_LOAD_FAILED=5,APP_EDITOR_ACTION=6 };
enum { APP_EDITOR_DELETE=1,APP_EDITOR_COPY,APP_EDITOR_PASTE,APP_EDITOR_UNDO,APP_EDITOR_FIND,APP_EDITOR_LOAD,APP_EDITOR_COMMAND,APP_EDITOR_POINT,APP_EDITOR_INSERT,APP_EDITOR_ADOPT,APP_EDITOR_DROP };
enum { APP_EDITOR_LEFT=256,APP_EDITOR_RIGHT,APP_EDITOR_UP,APP_EDITOR_DOWN,
       APP_EDITOR_F10,APP_EDITOR_F3,APP_EDITOR_F1,APP_EDITOR_F6,APP_EDITOR_POINTER,APP_EDITOR_CLICK,
       APP_EDITOR_DRAG,APP_EDITOR_SCROLL_UP,APP_EDITOR_SCROLL_DOWN };
typedef struct {unsigned int at,added,removed,cursor;unsigned char dirty,valid;} app_editor_undo;
typedef struct {
    unsigned int gap_start,gap_end,cursor,top,left;
    unsigned char object,dirty,loaded,load_error,fault;
    char path[OS_PATH_MAX];app_editor_undo undo;
} app_editor_buffer;
/* Fixed, nonbanked session state. UI images may be replaced by FWRITE, but
 * documents, per-buffer undo and registers survive in owned bank objects.
 * The work object's immutable code prefix is excluded from all history I/O. */
typedef struct app_editor_state app_editor_state;
struct app_editor_state {
    app_text_buffer text;
    unsigned int cursor,top,left;
    unsigned char object,dirty,loaded,load_error,slot;
    /* Stored paths are canonical/root-relative; requested is user input until
     * prepare resolves it. Add root qualification only at user-path services. */
    char path[OS_PATH_MAX],requested[OS_PATH_MAX],message[80];
    app_editor_buffer other;app_editor_undo undo;
    app_text_transfer work;void* work_context;unsigned int work_base;
    unsigned int reg_length[APP_EDITOR_REGISTERS];
    unsigned char reg_line[APP_EDITOR_REGISTERS],last_register,group,repaint;
    char search[32];unsigned char search_back;
    unsigned char (*checkpoint)(app_editor_state*);
    /* Bounded UI state, shared allocation rather than an extra low-RAM buffer.
     * VI and EDIT interpret their own command/menu fields. */
    unsigned char insert,quit_after_save,command_length,command_mode,pending_d;
    char command[OS_PATH_MAX+8];
    unsigned int count,operator_count,mark;
    unsigned char selected_register,register_pending,marked,menu,menu_item;
    unsigned int keys[8];unsigned char key_head,key_count;
    unsigned char action,resume,action_reg,action_flag,operation;
    unsigned int action_at,action_n,action_repeat;
    char action_pattern[32];
    unsigned char (*pick)(char*,const char*,unsigned char);
    void* (*dialog)(const char*,unsigned char,unsigned int,const unsigned int*);
    const char* dialog_paths[2];
};
typedef struct {
    app_overlay_cache_api cache;
    unsigned char (*run)(app_editor_state*);
} app_editor_api;
typedef struct {app_overlay_cache_api cache;void (*execute)(app_editor_state*);} app_editor_library_api;
unsigned int app_editor_line_start(app_editor_state*,unsigned int);
unsigned int app_editor_line_end(app_editor_state*,unsigned int);
void app_editor_vertical(app_editor_state*,unsigned char);
unsigned char app_editor_insert(app_editor_state*,unsigned char);
unsigned char app_editor_backspace(app_editor_state*);
unsigned char app_editor_delete(app_editor_state*,unsigned int,unsigned int,unsigned char,unsigned char);
unsigned char app_editor_copy(app_editor_state*,unsigned int,unsigned int,unsigned char,unsigned char);
unsigned char app_editor_paste(app_editor_state*,unsigned char,unsigned char,unsigned int);
unsigned char app_editor_undo_change(app_editor_state*);
unsigned char app_editor_find(app_editor_state*,const char*,unsigned char);
unsigned char app_editor_switch(app_editor_state*);
void app_editor_adopt(app_editor_state*,unsigned char,const char*);
void app_editor_close(app_editor_state*);
unsigned char app_editor_any_dirty(const app_editor_state*);
void app_editor_list(app_editor_state*);
typedef unsigned char (*app_editor_key_fn)(app_editor_state*,int);
#ifdef APP_EDITOR_MODELESS
extern app_editor_state* app_editor_display;
#endif
int app_editor_input(void);
unsigned char app_editor_checkpoint(app_editor_state*);
void app_editor_screen_row(unsigned char,const char*);
/* Panel edge: 0 body, 1 top, 2 bottom, 3 shadow, 4 separator.
 * Internal callers use fixed geometries. */
void app_editor_screen_panel(unsigned char,unsigned char,unsigned char,const char*,unsigned char,unsigned char);
void app_editor_screen_cursor(unsigned char,unsigned char);
const char* app_editor_prompt_label(unsigned char);
unsigned char app_editor_screen_run(app_editor_state*,app_editor_key_fn,const char*,void (*)(app_editor_state*));
#endif
