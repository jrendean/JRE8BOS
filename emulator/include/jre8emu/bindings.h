#ifndef JRE8EMU_BINDINGS_H
#define JRE8EMU_BINDINGS_H
#include <stdbool.h>
#include <stdint.h>
enum { EMU_PAD_BUTTONS=12 };
typedef struct { unsigned keys[EMU_PAD_BUTTONS],buttons[EMU_PAD_BUTTONS]; } emu_pad_bindings;
extern const char *const emu_pad_names[EMU_PAD_BUTTONS];
void emu_pad_bindings_default(emu_pad_bindings *bindings);
bool emu_pad_key_allowed(unsigned key);
bool emu_pad_bindings_valid(const emu_pad_bindings *bindings);
bool emu_pad_key_event(const emu_pad_bindings *bindings,bool held[256],unsigned key,bool down);
uint16_t emu_pad_keyboard(const emu_pad_bindings *bindings,const bool held[256]);
uint16_t emu_pad_physical(const emu_pad_bindings *bindings,uint16_t buttons);
#endif
