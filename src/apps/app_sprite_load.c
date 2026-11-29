#include "app_common.h"
#include "app_sprite_load.h"
#include "app_vera_gfx.h"
#include "app_platform_vera.h"
unsigned char app_sprite_load_16(const char* path,unsigned long address,unsigned char* scratch,
                                  unsigned char (*checkpoint)(void)) {
    unsigned char handle,ok=0,total=0,n;
    unsigned int count;
    if(!scratch || address<0x1C040UL || address>0x1F940UL || ((unsigned char)address&31)) return 0;
    app_vera_set_vram_addr(0x1FC06UL,0x10); app_platform_vera_write_reg(3,0);
    if(app_file_open_read(path,&handle)!=FAT_OK) return 0;
    for(;;) {
        if(checkpoint && checkpoint()) break;
        n=128-total; if(n>64) n=64; if(!n) n=1;
        if(app_file_read(handle,scratch,n,&count)!=FAT_OK) break;
        if(!count) { ok=(unsigned char)(total==128); break; }
        if(count>128-total) break;
        app_vera_set_vram_addr(address+total,0x10); app_vera_write_vram(scratch,count);
        total+=count;
    }
    app_file_close(handle); return ok;
}
