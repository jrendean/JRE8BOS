#include "jre8emu/bindings.h"
/* Host key IDs are Win32 virtual-key numbers, with left/right modifiers
 * normalized by the Windows event adapter. Zero means unassigned. */
const char *const emu_pad_names[]={"B","Y","Select","Start","Up","Down","Left","Right","A","X","L","R"};
void emu_pad_bindings_default(emu_pad_bindings *b)
{
    static const unsigned keys[]={'Z','A',0xa1,0x0d,0x26,0x28,0x25,0x27,'X','S','Q','W'};
    unsigned i; for(i=0;i<EMU_PAD_BUTTONS;++i) { b->keys[i]=keys[i]; b->buttons[i]=1u<<i; }
}
bool emu_pad_key_allowed(unsigned key)
{ return !key || (key>=8 && key<256 && key!=0x10 && key!=0x11 && key!=0x12); }
bool emu_pad_bindings_valid(const emu_pad_bindings *b)
{
    unsigned i,j;
    for(i=0;i<EMU_PAD_BUTTONS;++i) {
        unsigned button=b->buttons[i];
        if(!emu_pad_key_allowed(b->keys[i]) || button>2048 || (button && (button&(button-1)))) return false;
        for(j=0;j<i;++j) if((b->keys[i] && b->keys[i]==b->keys[j]) || (button && button==b->buttons[j])) return false;
    }
    return true;
}
bool emu_pad_key_event(const emu_pad_bindings *b,bool held[256],unsigned key,bool down)
{
    unsigned i; if(!key || key>=256) return false;
    for(i=0;i<EMU_PAD_BUTTONS;++i) if(b->keys[i]==key) { held[key]=down; return true; }
    return false;
}
uint16_t emu_pad_keyboard(const emu_pad_bindings *b,const bool held[256])
{
    unsigned i; uint16_t mask=0;
    for(i=0;i<EMU_PAD_BUTTONS;++i) if(b->keys[i] && b->keys[i]<256 && held[b->keys[i]]) mask|=(uint16_t)(1u<<i);
    return mask;
}
uint16_t emu_pad_physical(const emu_pad_bindings *b,uint16_t buttons)
{
    unsigned i; uint16_t mask=0;
    for(i=0;i<EMU_PAD_BUTTONS;++i) if(buttons&b->buttons[i]) mask|=(uint16_t)(1u<<i);
    return mask;
}
