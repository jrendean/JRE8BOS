#include "basic_runtime.h"
#include "basic_value.h"
#include "app_vera_gfx.h"
void basic_sprite_execute(basic_runtime* r) {
    basic* b=&r->interpreter;
    int v[5]; unsigned char n;
    v[2]=1; v[3]=v[4]=0; n=basic_arguments(b,v,5);
    if(b->error) return;
    if(n<2 || !basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    if((unsigned int)v[0]>=320 || (unsigned int)v[1]>=240 ||
       (unsigned int)v[2]>1 || (unsigned int)v[3]>3 || (unsigned int)v[4]>3) { b->error=BASIC_RANGE; return; }
    if(!(r->graphics&BASIC_SPRITE_IMAGE_MASK(v[4]))) { b->error=BASIC_UNSUPPORTED; return; }
    app_vera_sprite_set_format(app_vera_app_sprite_index((unsigned char)v[3]),BASIC_SPRITE_IMAGE_ADDRESS(v[4]),(unsigned int)v[0],(unsigned int)v[1],(unsigned char)v[2],0x50);
}
