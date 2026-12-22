#ifndef JRE8EMU_TERMINAL_H
#define JRE8EMU_TERMINAL_H
#include <stdbool.h>
#include <stdint.h>
enum { EMU_TERM_COLS=80,EMU_TERM_ROWS=30,EMU_TERM_HISTORY=512,
    EMU_TERM_BOLD=1,EMU_TERM_UNDERLINE=2,EMU_TERM_REVERSE=4 };
typedef struct { uint8_t ch,fg,bg,attributes; } emu_terminal_cell;
typedef struct {
    emu_terminal_cell cells[EMU_TERM_ROWS][EMU_TERM_COLS];
    emu_terminal_cell history[EMU_TERM_HISTORY][EMU_TERM_COLS];
    unsigned row,col,top,bottom,history_head,history_count,view_offset;
    unsigned saved_row,saved_col,params[8],param,escape;
    uint8_t fg,bg,attributes,saved_fg,saved_bg,saved_attributes;
    bool wrap_pending,autowrap,cursor_visible,private_mode,invalid;
} emu_terminal;
/* Host presentation only; not part of hardware snapshots or replay state. */
void emu_terminal_init(emu_terminal *terminal);
void emu_terminal_write(emu_terminal *terminal,uint8_t byte);
void emu_terminal_scroll(emu_terminal *terminal,int lines,unsigned visible_rows);
const emu_terminal_cell *emu_terminal_line(const emu_terminal *terminal,unsigned visible_rows,unsigned row);
#endif
