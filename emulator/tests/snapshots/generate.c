#include "jre8emu/snapshot.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    const uint8_t fw[]={0x0c,0xe0,0x07,0xbb,0x08,0xe0,0x08,0xbb,0xff,0xcf};
    uint8_t bytes[4096]={0}; FILE *f=fopen("output/experiments/emulator-audio/legacy/base.img","wb");
    if(!f || fwrite(bytes,1,sizeof bytes,f)!=sizeof bytes || fclose(f)) return 1;
    f=fopen("output/experiments/emulator-audio/legacy/firmware.bin","wb");
    if(!f || fwrite(fw,1,sizeof fw,f)!=sizeof fw || fclose(f)) return 1;
    for(unsigned v=1;v<=5;++v) {
        emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0}; char path[256];
        int z80=v==3 || v==5; if(!m) return 1;
        emu_machine_init(m,emu_board_find(z80?"z80":"6502"));
        m->rom[0]=z80?0xc3:0x4c; m->rom[1]=0; m->rom[2]=z80?0:0x80;
        m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80;
        snprintf(path,sizeof path,"output/experiments/emulator-audio/legacy/%s.rom",z80?"z80":"6502");
        f=fopen(path,"wb"); if(!f || fwrite(m->rom,1,32768,f)!=32768 || fclose(f)) return 1;
        if(emu_sd_open(&m->vera.card,"output/experiments/emulator-audio/legacy/base.img")!=EMU_OK) return 1;
        if(v==2) { m->vera.card.written_blocks=1; m->vera.card.writes=1; }
        if(v==4) { m->vera.card.initialized=true; m->vera.card.idle=false; m->vera.card.erase_phase=2; m->vera.card.erase_first=1; m->vera.card.erase_last=2; }
        if(v==5) { if(emu_adapter_load(&m->gpio.adapter,"output/experiments/emulator-audio/legacy/firmware.bin",0)!=EMU_OK) return 1; in.firmware=true; }
        if(emu_runner_init(&r,m,10000000)!=EMU_OK || emu_runner_cycles(&r,1000)!=EMU_OK) return 1;
        snprintf(path,sizeof path,"output/experiments/emulator-audio/legacy/v%u.state",v);
        if(emu_snapshot_save(&r,&in,path)!=EMU_OK) return 1;
        emu_runner_destroy(&r); emu_machine_destroy(m); free(m);
    }
    return 0;
}
