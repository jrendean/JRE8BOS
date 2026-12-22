#include "jre8emu/bindings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
int main(void)
{
    emu_pad_bindings b,invalid; bool held[256]={0}; unsigned i,mask;
    emu_pad_bindings_default(&b); CHECK(emu_pad_bindings_valid(&b));
    for(mask=0;mask<4096;++mask) {
        memset(held,0,sizeof held);
        for(i=0;i<EMU_PAD_BUTTONS;++i) if(mask&(1u<<i)) held[b.keys[i]]=true;
        CHECK(emu_pad_keyboard(&b,held)==mask && emu_pad_physical(&b,(uint16_t)mask)==mask);
    }
    b.keys[0]='F'; b.buttons[0]=2; b.buttons[1]=1; CHECK(emu_pad_bindings_valid(&b));
    memset(held,0,sizeof held);
    CHECK(!emu_pad_key_event(&b,held,'Z',true) && !emu_pad_key_event(&b,held,256,true));
    CHECK(emu_pad_key_event(&b,held,'F',true) && emu_pad_keyboard(&b,held)==1);
    CHECK(emu_pad_key_event(&b,held,'F',true) && emu_pad_keyboard(&b,held)==1); /* repeat */
    CHECK(emu_pad_key_event(&b,held,'F',false) && !emu_pad_keyboard(&b,held));
    CHECK(emu_pad_physical(&b,1)==2 && emu_pad_physical(&b,2)==1 && !emu_pad_physical(&b,0));
    b.keys[0]=b.buttons[0]=0; CHECK(emu_pad_bindings_valid(&b) && !emu_pad_key_event(&b,held,0,true));
    invalid=b; invalid.keys[0]=invalid.keys[1]; CHECK(!emu_pad_bindings_valid(&invalid));
    invalid=b; invalid.keys[0]=0x10; CHECK(!emu_pad_bindings_valid(&invalid));
    invalid=b; invalid.buttons[0]=3; CHECK(!emu_pad_bindings_valid(&invalid));
    invalid=b; invalid.buttons[0]=4096; CHECK(!emu_pad_bindings_valid(&invalid));
    invalid=b; invalid.buttons[0]=invalid.buttons[1]; CHECK(!emu_pad_bindings_valid(&invalid));
    puts("PASS: configurable keyboard/physical controller mappings, unassigned/invalid keys, repeats and releases"); return 0;
}
