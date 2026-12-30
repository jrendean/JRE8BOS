/* Native ROM -> FAT -> shell -> shipping GAMES app acceptance. Reuses the
 * emulator core and shared frame exporter; no device/model modifications. */
#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static emu_machine* machine;
static emu_runner runner;
static char serial[32768];
static unsigned used;
static unsigned soft_min=0x7f00,z80_min=0xffff,stack_active;
static unsigned watch_count,watch_bad[3],watch_writes[3],watch_view_writes;
static unsigned watch_first_column,expect_center_order;
static uint64_t watch_center_last,watch_pose;
static uint8_t responsive_reference[23040];
static uint8_t shadow_view[23040],changed_low[80],changed_high[80];
static unsigned changed_bytes,watch_half,column_pc;
static unsigned bench_active_at,bench_id_at,bench_running;
static uint64_t bench_start,bench_reads,bench_cycles[8];
static uint8_t bench_view[2][23040];
static const char* bench_map;
static unsigned bench_sample_pc,bench_game_pc,bench_frame_at,bench_sync;
static unsigned bench_samples,bench_applied,bench_shown;
static uint64_t bench_sample_time[32],bench_delay_sum,bench_delay_max;
static uint8_t watch_expected[3];
static const unsigned watch_address[3]={0x10000+164*160+78,0x10000+104*160+78,0x10000+112*160+84};
static unsigned cost_active;
static unsigned campaign_enabled,menu_enabled;
static int tile_bench,pattern_bench;
static unsigned plan_flag,plan_rows,plan_masks;
static const char* capture_prefix;
static const char* capture_cpu;
static unsigned hit_pending_at,hit_expiry_checked;
static unsigned rows_pc,pair_pc,rows_half_at,rows_return,rows_sync,rows_column,rows_source,rows_checked;
static uint8_t rows_column_bytes[144];
static emu_cpu_state rows_registers;
static void column_equivalence(const emu_cpu_cycle* c);
static void cost_trace(const emu_cpu_cycle* c);
static void cost_begin(const char* map);
static void cost_report(const char* cpu);
#define CHECK(c) do {if(!(c)){fprintf(stderr,"FAIL %u: %s\n%s\n",__LINE__,#c,serial);exit(1);}}while(0)
#include "../../common/guest_video.h"
static void output(void* context,emu_tick tick,uint8_t data) {
    (void)context;(void)tick;CHECK(used+1<sizeof serial);serial[used++]=(char)data;
}
static void cycles(uint64_t n) {CHECK(emu_runner_cycles(&runner,n)==EMU_OK);}
static void verify_wall_plans(void) {
    unsigned h,k;
    if(plan_masks) CHECK(plan_masks+8<=0x7d00);
    else CHECK(plan_rows && plan_rows+1024<=0x7d00);
    for(h=17;h<=144;++h) {
        uint8_t seen[144]={0},expected[144]={0};
        unsigned y=(144-h)/2,rem=0,line=y;
        for(k=0;k<8;++k) {
            unsigned loc,size=h/8;
            if(plan_masks) {
                unsigned gap=h/8+!!(machine->ram[plan_masks+(h&7)]&(128>>k));
                if(gap>2) seen[line]=1;
                line+=gap;
            } else {
                loc=machine->ram[plan_rows+128*k+h-17];
                CHECK(loc<144);
                seen[loc]=1;
            }
            rem+=h%8;
            if(rem>=8) {rem-=8;++size;}
            if(size>2) expected[y]=1;
            y+=size;
        }
        CHECK(!memcmp(seen,expected,144));
    }
}
#include "tile_scenes.inc"
/* Sample paired 6502 stack changes at calls and returns, avoiding torn updates. */
static void stack_trace(void* context,const emu_cpu_cycle* c,emu_result result) {
    emu_cpu_state state;unsigned pc,op,sp;
    (void)context;CHECK(result==EMU_OK);
    if(fixture_zone) fixture_trace(c);
    if(rows_pc) column_equivalence(c);
    if(bench_active_at && c->active && c->bus.space==EMU_MEMORY && c->bus.direction==EMU_WRITE && c->bus.address==bench_active_at) {
        unsigned id=machine->ram[bench_id_at];
        if(c->bus.data && id<8) {CHECK(!bench_running);fixture_index=0;bench_running=1;bench_start=runner.cycles;bench_reads=machine->vera.card.reads;bench_samples=bench_applied=bench_shown=0;bench_delay_sum=bench_delay_max=0;if(getenv("JRE8BOS_RAYCAST_BENCH_COST")) cost_begin(bench_map);}
        else if(bench_running) {
            unsigned row,x;CHECK(id<8);bench_running=0;bench_cycles[id]=runner.cycles-bench_start;CHECK(bench_reads==machine->vera.card.reads);
            if(bench_sample_pc && id>=4) {
                CHECK(bench_samples>=32 && bench_applied==32 && bench_shown==32);
                printf("PRESENT cpu=%s id=%u commands=32 mean_cycles=%llu max_cycles=%llu\n",capture_cpu,id,(unsigned long long)(bench_delay_sum/32),(unsigned long long)bench_delay_max);
            }
            if(cost_active){printf("BENCH_COST cpu=%s id=%u\n",capture_cpu,id);cost_report(capture_cpu);}
            if(fixture_zone) {CHECK(fixture_index==32);}
            else if(plan_flag) {
                unsigned alt=(id&3)==1 || (id&3)==2;
                const uint8_t *picture=machine->vera.vram+0x11400;
                CHECK(machine->ram[plan_flag]==alt);
                if(!id) verify_wall_plans();
                if(id<2) {
                    unsigned saved_valid=machine->vera.scanout.valid;
                    char bmp[512];
                    machine->vera.scanout.valid=0;
                    snprintf(bmp,sizeof bmp,"%s-%s-%s.bmp",capture_prefix,capture_cpu,alt?"plan":"bitmap");
                    guest_frame(&machine->vera,bmp);
                    machine->vera.scanout.valid=(uint8_t)saved_valid;
                    memcpy(bench_view[id],picture,23040);
                } else if(id<4) CHECK(!memcmp(bench_view[alt],picture,23040));
            }
            else if(tile_bench) {
                int tiles=(id&3)==1 || (id&3)==2;
                CHECK((machine->vera.composer[0][0]&32)==(tiles?32:0));
                if(id<2) {
                    /* This marker is a completed draw, not vertical blank.
                     * Read live VRAM instead of the last scanned (torn) turn.
                     * No emulated cycles run while exporting either view. */
                    unsigned valid=machine->vera.scanout.valid;
                    char bmp[512];
                    machine->vera.scanout.valid=0;
                    snprintf(bmp,sizeof bmp,"%s-%s-%s.bmp",capture_prefix,capture_cpu,tiles?"tile":"bitmap");
                    guest_frame(&machine->vera,bmp);
                    machine->vera.scanout.valid=(uint8_t)valid;
                }
                if(!(id&3)) memcpy(bench_view[id/4],machine->vera.vram+0x11400,23040);
                if(tiles) {
                    unsigned populated=0;
                    CHECK(machine->vera.regs[20]==0x10 && machine->vera.regs[21]==32 && machine->vera.regs[22]==40);
                    /* Fixed poses must sample precisely the matching bitmap.
                     * Every transparent cell retains all original scene pixels. */
                    for(row=0;row<18;++row) for(x=0;x<40;++x) {
                        unsigned char ink=machine->vera.vram[0x4201+row*128+x*2];
                        unsigned at=row*1280+x*4;
                        if(ink) ++populated;
                        if(id<4) {
                            if(ink) {
                                check_wall_cell(row,x,bench_view[0]+at,ink);
                            } else {
                                unsigned y;
                                for(y=0;y<8;++y) CHECK(!memcmp(machine->vera.vram+0x11400+at+y*160,bench_view[0]+at+y*160,4));
                            }
                        }
                    }
                    CHECK(populated && populated<720);
                }
            } else if(!(id&3)) memcpy(bench_view[id/4],machine->vera.vram+0x11400,23040);
            else for(row=0;row<144;++row) for(x=0;x<160;++x) {
                unsigned char expected=((id&3)!=3 && (row&1))?0x11:bench_view[id/4][row*160+x];
                CHECK(machine->vera.vram[0x11400+row*160+x]==expected);
            }
        }
    }
    if(bench_sample_pc && bench_running && machine->ram[bench_id_at]>=4) {
        if(c->sync && !bench_sync && c->active && c->bus.direction==EMU_READ) {
            if(c->bus.address==bench_sample_pc) {if(bench_samples<32) bench_sample_time[bench_samples]=runner.cycles;++bench_samples;}
            if(c->bus.address==bench_game_pc) {CHECK(bench_applied<32 && bench_applied<bench_samples);++bench_applied;}
        }
        if(c->active && c->bus.space==EMU_MEMORY && c->bus.direction==EMU_WRITE && c->bus.address==bench_frame_at) {
            while(bench_shown<bench_applied) {
                uint64_t delay=runner.cycles-bench_sample_time[bench_shown++];
                bench_delay_sum+=delay;if(delay>bench_delay_max) bench_delay_max=delay;
            }
        }
    }
    bench_sync=(unsigned)c->sync;
    if(cost_active) cost_trace(c);
    if(column_pc && c->sync && c->active && c->bus.direction==EMU_READ && c->bus.address==column_pc) CHECK(machine->vera.ctrl==0);
    if(watch_count && c->active && c->bus.direction==EMU_WRITE &&
       ((machine->board->id==EMU_6502 && c->bus.space==EMU_MEMORY && (c->bus.address==0xfe63 || c->bus.address==0xfe64)) ||
        (machine->board->id==EMU_Z80 && c->bus.space==EMU_IO && ((c->bus.address&255)==0x63 || (c->bus.address&255)==0x64)))) {
        static const unsigned steps[16]={0,1,2,4,8,16,32,64,128,256,512,40,80,160,320,640};
        unsigned port=(c->bus.address&255)-0x63;
        unsigned step=steps[machine->vera.address_high[port]>>4],i;
        unsigned addr=(machine->vera.address[port]+((machine->vera.address_high[port]&8)?step:0x20000-step))&0x1ffff;
        if(addr>=0x10000+32*160 && addr<0x10000+176*160) {
            unsigned col=((addr-0x11400)%160)/2;
            unsigned offset=addr-0x11400,row=offset/160;
            if(shadow_view[offset]!=c->bus.data) {
                ++changed_bytes;if(row<changed_low[col]) changed_low[col]=(uint8_t)row;
                if(row>changed_high[col]) changed_high[col]=(uint8_t)row;
                shadow_view[offset]=c->bus.data;
            }
            if(!watch_view_writes) watch_first_column=col;
            ++watch_view_writes;
            if(col==39 || col==40) watch_center_last=runner.cycles;
        }
        for(i=0;i<watch_count;++i) if(addr==watch_address[i]) {
            ++watch_writes[i];if(c->bus.data!=watch_expected[i]) ++watch_bad[i];
        }
    }
    if(!c->sync || !c->active || c->bus.direction!=EMU_READ) return;
    pc=c->bus.address;if(pc==0x2d00) stack_active=1;
    if(!stack_active) return;
    if(machine->board->id==EMU_6502) {
        op=machine->ram[pc];
        if(op==0x20 || op==0x60) {sp=machine->ram[0]+256u*machine->ram[1];if(sp<soft_min) soft_min=sp;}
    } else {state=emu_cpu_inspect(runner.cpu);if(state.sp<z80_min) z80_min=state.sp;}
}
static void wait_text(unsigned offset,const char* needle) {
    uint64_t start=runner.cycles;
    printf("WAIT %s\n",needle);fflush(stdout);
    while(!strstr(serial+offset,needle) && runner.cycles-start<1200000000) cycles(50000);
    if(!strstr(serial+offset,needle)) {emu_cpu_state s=emu_cpu_inspect(runner.cpu);fprintf(stderr,"Timeout PC=%04X serial=%u\n",s.pc,used);}
    CHECK(strstr(serial+offset,needle));
}
static void send(const char* s) {
    for(;*s;++s) {
        uint8_t c=(uint8_t)*s;uint64_t start=runner.cycles;
        CHECK(emu_uart_queue_input(&machine->uart,&c,1,machine->now)==EMU_OK);
        do {cycles(1000);CHECK(runner.cycles-start<10000000);}
        while(machine->uart.input_count||machine->uart.rx_busy||machine->uart.rx_count);
    }
}
static unsigned symbol_find(const char* path,const char* name) {
    FILE* f=fopen(path,"r");char line[512];unsigned addr=0;CHECK(f);
    while(fgets(line,sizeof line,f)) {
        char* found=strstr(line,name);if(!found) continue;
        if(found!=line && found[-1]!=' ' && found[-1]!='\t') continue;
        if(found[strlen(name)]!=' ' && found[strlen(name)]!='\t') continue;
        if(sscanf(found+strlen(name)," = $%x",&addr)==1 || sscanf(found+strlen(name)," %x",&addr)==1) break;
    }
    CHECK(fclose(f)==0);return addr;
}
static unsigned symbol(const char* path,const char* name) {
    unsigned addr=symbol_find(path,name);CHECK(addr>=0x1000 && addr<0x7e00);return addr;
}
static unsigned peek(unsigned addr) {
    uint8_t lo,hi;CHECK(emu_machine_peek(machine,EMU_MEMORY,(uint16_t)addr,&lo)==EMU_OK);
    CHECK(emu_machine_peek(machine,EMU_MEMORY,(uint16_t)(addr+1),&hi)==EMU_OK);
    return lo|((unsigned)hi<<8);
}
#include "composed.inc"
/* Read-only oracle for partial transfers: the already composed full RAM
 * column is the expected image, including every byte outside the dirty span.
 * Check both VRAM stripes at the raw leaf's return, before another callback. */
static void column_equivalence(const emu_cpu_cycle* c) {
    if(c->sync && !rows_sync && c->active && c->bus.direction==EMU_READ) {
        unsigned pc=c->bus.address,y;
        emu_cpu_state state;
        if(composed_wall_pc && (pc==composed_wall_pc || pc==composed_fg_pc)) {
            state=emu_cpu_inspect(runner.cpu);composed_begin(pc,&state);
        }
        if(rows_return && pc==rows_return) {
            state=emu_cpu_inspect(runner.cpu);
            CHECK(state.ix==rows_registers.ix && state.iy==rows_registers.iy);
            CHECK(state.af2==rows_registers.af2 && state.bc2==rows_registers.bc2 && state.de2==rows_registers.de2 && state.hl2==rows_registers.hl2);
            CHECK(!memcmp(machine->ram+rows_source,rows_column_bytes,144));
            for(y=0;y<144;++y) if(!machine->ram[rows_half_at] || !(y&1)) {
                unsigned address=0x11400+y*160+rows_column*2;
                CHECK(machine->vera.vram[address]==rows_column_bytes[y] && machine->vera.vram[address+1]==rows_column_bytes[y]);
            }
            rows_return=0;++rows_checked;
        }
        if(pc==rows_pc || pc==pair_pc) {
            unsigned address=machine->vera.address[0],row,previous=rows_column;
            CHECK(!rows_return && address>=0x11400 && address<0x16e00);
            state=emu_cpu_inspect(runner.cpu);rows_registers=state;
            row=(address-0x11400)/160;rows_column=((address-0x11400)%160)/2;
            rows_source=(pc==rows_pc?peek(state.hl):state.hl)-row;
            CHECK(rows_source>=0x1000 && rows_source+144<=0x8000);
            if(composed_wall_pc) {
                /* Only the untimed split mirrors an actor stripe into the
                 * second panel. Check both writes against the same raster. */
                CHECK(composed_ready || (tile_bench && !bench_running &&
                    machine->ram[bench_id_at]==8 && rows_column==previous+40));
                for(y=0;y<144;++y) if(!machine->ram[rows_half_at] || !(y&1))
                    CHECK(machine->ram[rows_source+y]==composed_pixels[y]);
                composed_ready=0;++composed_checked;
            }
            memcpy(rows_column_bytes,machine->ram+rows_source,144);rows_return=peek(state.sp);
        }
    }
    rows_sync=(unsigned)c->sync;
}
static uint64_t next_frame(unsigned addr,unsigned old) {
    uint64_t start=runner.cycles;
    while(peek(addr)==old && runner.cycles-start<200000000) cycles(1000);
    CHECK(peek(addr)!=old);return runner.cycles-start;
}
static void watch_begin(unsigned count) {
    unsigned i;watch_count=count;watch_view_writes=0;watch_pose=watch_center_last=0;watch_first_column=80;
    memcpy(shadow_view,machine->vera.vram+0x11400,sizeof shadow_view);
    memset(changed_low,144,sizeof changed_low);memset(changed_high,0,sizeof changed_high);changed_bytes=0;
    for(i=0;i<3;++i) {watch_expected[i]=machine->vera.vram[watch_address[i]];watch_bad[i]=watch_writes[i]=0;}
}
static void watch_end(const char* cpu,const char* phase,unsigned stationary) {
    unsigned col,ideal=0;
    unsigned i,bad=0;
    for(i=0;i<watch_count;++i) bad+=watch_bad[i];
    printf("REDRAW cpu=%s phase=%s view_writes=%u gun_bad=%u crosshair_bad=%u sentinel_bad=%u\n",cpu,phase,watch_view_writes,watch_bad[0],watch_bad[1],watch_bad[2]);
    for(col=0;col<80;++col) if(changed_low[col]<144) ideal+=2*((changed_high[col]-changed_low[col])/(watch_half?2:1)+1);
    printf("TRAFFIC cpu=%s phase=%s written=%u changed=%u bounding_span_bytes=%u\n",cpu,phase,watch_view_writes,changed_bytes,ideal);
    watch_count=0;
    if(!getenv("JRE8BOS_RAYCAST_REDRAW_BASELINE")) {CHECK(!bad);if(stationary) CHECK(!watch_view_writes);}
    if(watch_pose && watch_center_last>=watch_pose) {
        printf("CENTER cpu=%s phase=%s first_column=%u completed_cycles=%llu\n",cpu,phase,watch_first_column,(unsigned long long)(watch_center_last-watch_pose));
        if(expect_center_order && watch_view_writes==23040) CHECK(watch_first_column==38);
    }
}
static void wait_value(unsigned addr,unsigned char value) {
    uint64_t start=runner.cycles;
    while((peek(addr)&255)!=value && runner.cycles-start<100000000) cycles(1000);
    if((peek(addr)&255)!=value) {
        emu_cpu_state s=emu_cpu_inspect(runner.cpu);FILE* dump=fopen("output/tests/raycast/failure-ram.bin","wb");
        fprintf(stderr,"VALUE address=%04X wanted=%u actual=%u PC=%04X\n",addr,value,peek(addr)&255,s.pc);
        if(dump) {fwrite(machine->ram,1,65536,dump);fclose(dump);}
        guest_frame(&machine->vera,"output/tests/raycast/failure.bmp");
    }
    CHECK((peek(addr)&255)==value);
}
static void adapter(uint8_t type,uint8_t device,uint8_t lo,uint8_t hi) {
    if(machine->gpio.input_count>=15) fprintf(stderr,"INPUT_CAPACITY cpu=%s cycles=%llu type=%02X device=%u\n",capture_cpu,(unsigned long long)runner.cycles,type,device);
    CHECK(emu_gpio_queue_input(&machine->gpio,type|((uint32_t)device<<8)|((uint32_t)lo<<16)|((uint32_t)hi<<24))==EMU_OK);
}
static void reset_game(unsigned frames,unsigned world) {
    unsigned old;
    CHECK(!machine->mmu.bank_enabled);
    /* A frame already in progress is not proof that R was consumed. Make the
     * reset observable before waiting for its newly rendered frame. */
    /* Legacy rendering/combat fixtures deliberately choose the first zone;
     * campaign progression itself is checked separately below. Old frozen
     * builds have no level byte and must not receive this extra write. */
    if(campaign_enabled) {machine->ram[world+29]=0;machine->ram[world+41]=0;}
    machine->ram[world+27]=99;send("r");wait_value(world+27,100);
    old=peek(frames);next_frame(frames,old);
}
static void digit(unsigned x,unsigned char ch) {
    unsigned row,pair;
    for(row=0;row<8;++row) {
        unsigned char bits=machine->vera.vram[0xf000+ch*8+row];
        for(pair=0;pair<4;++pair) {
            unsigned char expected=(unsigned char)(((bits&128?15:1)<<4)|(bits&64?15:1));
            if(machine->vera.vram[0x10000+(192+row)*160+x*4+pair]!=expected) {
                fprintf(stderr,"DIGIT x=%u wanted=%c row=%u pair=%u actual=%02X expected=%02X\n",x,ch,row,pair,machine->vera.vram[0x10000+(192+row)*160+x*4+pair],expected);
                guest_frame(&machine->vera,"output/tests/raycast/digit-failure.bmp");
            }
            CHECK(machine->vera.vram[0x10000+(192+row)*160+x*4+pair]==expected);bits<<=2;
        }
    }
}
static int setting_matches(unsigned x,unsigned char ch) {
    unsigned row,pair;
    for(row=0;row<8;++row) {
        unsigned char bits=machine->vera.vram[0xf000+ch*8+row];
        for(pair=0;pair<4;++pair) {
            unsigned char expected=(unsigned char)(((bits&128?15:1)<<4)|(bits&64?15:1));
            if(machine->vera.vram[0x10000+(16+row)*160+x*4+pair]!=expected) return 0;
            bits<<=2;
        }
    }
    return 1;
}
static void wait_setting(unsigned x,unsigned char ch) {
    uint64_t start=runner.cycles;
    while(!setting_matches(x,ch) && runner.cycles-start<100000000) cycles(1000);
    CHECK(setting_matches(x,ch));
}
static void paused_label(void) {
    uint64_t start=runner.cycles;unsigned row;int match;
    do {
        match=1;
        for(row=0;row<8;++row) {
            unsigned char bits=machine->vera.vram[0xf000+'D'*8+row],pair;
            for(pair=0;pair<4;++pair) {
                unsigned char expected=(unsigned char)(((bits&128?11:1)<<4)|(bits&64?11:1));
                if(machine->vera.vram[0x10000+(8+row)*160+19*4+pair]!=expected) match=0;
                bits<<=2;
            }
        }
        if(!match) cycles(1000);
    }while(!match && runner.cycles-start<100000000);
    CHECK(match);
}
#include "cost.inc"
#include "transfer.inc"
static int glyph_at(unsigned x,unsigned y,unsigned char ch,unsigned fg) {
    unsigned row,pair;
    for(row=0;row<8;++row) {
        unsigned char bits=machine->vera.vram[0xf000+ch*8+row];
        for(pair=0;pair<4;++pair) {
            unsigned char expected=(unsigned char)(((bits&128?fg:1)<<4)|(bits&64?fg:1));
            if(machine->vera.vram[0x10000+(y*8+row)*160+x*4+pair]!=expected) return 0;
            bits<<=2;
        }
    }
    return 1;
}
static void label(unsigned x,unsigned y,const char* text,unsigned fg) {
    uint64_t start=runner.cycles;unsigned i,match;
    do {match=1;for(i=0;text[i];++i) if(!glyph_at(x+i,y,(unsigned char)text[i],fg)) {match=0;break;}
        if(!match) cycles(1000);
    } while(!match && runner.cycles-start<150000000);
    if(!match) {
        FILE* dump=fopen("output/tests/raycast/failure-ram.bin","wb");
        if(dump) {fwrite(machine->ram,1,65536,dump);fclose(dump);}
        guest_frame(&machine->vera,"output/tests/raycast/failure.bmp");
    }
    CHECK(match);
}
static void changed(unsigned at,unsigned old) {
    uint64_t start=runner.cycles;
    while(peek(at)==old && runner.cycles-start<150000000) cycles(1000);
    CHECK(peek(at)!=old);
}
static uint64_t move_once(const char* key,unsigned at,int delta,unsigned frames) {
    unsigned before=peek(at),old;uint64_t start,delivered=runner.cycles;
    send(key);changed(at,before);old=peek(frames);start=runner.cycles;if(watch_count) watch_pose=start;next_frame(frames,old);
    CHECK(peek(at)==(unsigned)(before+delta));
    if(getenv("JRE8BOS_RAYCAST_COST")) printf("LATENCY cpu=%s sample_cycles=%llu complete_cycles=%llu\n",capture_cpu,(unsigned long long)(start-delivered),(unsigned long long)(runner.cycles-delivered));
    return runner.cycles-start;
}
static void fire_sentinel(unsigned world,unsigned frames) {
    unsigned old;char path[1024];
    CHECK(hit_pending_at);
    send(" ");wait_value(world+4,1);
    if(!hit_expiry_checked) {
        wait_value(hit_pending_at,1);machine->ram[world+38]=0;hit_expiry_checked=1;
    }
    old=peek(frames);next_frame(frames,old);
    CHECK(!(peek(world+39)&255) && !(peek(hit_pending_at)&255));
    CHECK(machine->vera.vram[0x10000+112*160+84]==0xFF);
    snprintf(path,sizeof path,"%s-%s-hit.bmp",capture_prefix,capture_cpu);guest_frame(&machine->vera,path);
    wait_value(world+38,0);old=peek(frames);next_frame(frames,old);
    CHECK(machine->vera.vram[0x10000+112*160+84]!=0xFF);
    wait_value(world+30,0);send(" ");wait_value(world+4,0);old=peek(frames);next_frame(frames,old);
    CHECK((peek(world+28)&255)==1);
}
static void psg(unsigned channel,unsigned frequency) {
    uint64_t start=runner.cycles;unsigned at=0x1f9c0+channel*4;
    while((machine->vera.vram[at]+256u*machine->vera.vram[at+1]!=frequency || !(machine->vera.vram[at+2]&63)) && runner.cycles-start<10000000) cycles(1000);
    CHECK(machine->vera.vram[at]+256u*machine->vera.vram[at+1]==frequency && (machine->vera.vram[at+2]&63));
}
static void silence(void) {
    unsigned i;uint64_t start=runner.cycles;
    while(((machine->vera.vram[0x1f9c2]|machine->vera.vram[0x1f9c6])&63) && runner.cycles-start<5000000) cycles(1000);
    for(i=0;i<16;++i) CHECK(!(machine->vera.vram[0x1f9c2+i*4]&63));
}
static void put_word(unsigned at,unsigned value) {CHECK(!machine->mmu.bank_enabled);machine->ram[at]=(uint8_t)value;machine->ram[at+1]=(uint8_t)(value>>8);}
static void responsive_check(void) {
    unsigned row,x;
    for(row=0;row<144;++row) for(x=0;x<160;++x)
        CHECK(machine->vera.vram[0x11400+row*160+x]==(row&1?0x11:responsive_reference[row*160+x]));
}
/* Host-only controlled fixtures. These are sampled scenes, not a proof of the
 * worst possible game frame. Mutate state only while the real game is paused. */
static void scene_samples(unsigned frames,unsigned camera,unsigned world,unsigned map_at,const char* map) {
    static const char* names[]={"open","near-wall","five-actors"};
    static const unsigned xs[]={384,288,1920},ys[]={384,288,3200},angles[]={0,64,96};
    unsigned scene,i,n,old,angle;uint64_t start,elapsed,maximum,reads;
    for(scene=0;scene<3;++scene) {
        reset_game(frames,world);send("p");paused_label();
        put_word(camera,xs[scene]);put_word(camera+2,ys[scene]);machine->ram[camera+4]=(uint8_t)angles[scene];
        CHECK(!machine->ram[map_at+(ys[scene]>>8)*16+(xs[scene]>>8)]);
        for(i=0;i<5;++i) {
            unsigned x=1664+i*80,y=2816;
            put_word(world+i*5,x);put_word(world+i*5+2,y);machine->ram[world+i*5+4]=(uint8_t)(scene==2?2:0);
            CHECK(!machine->ram[map_at+(y>>8)*16+(x>>8)]);
        }
        send("p");old=peek(frames);next_frame(frames,old);maximum=0;reads=machine->vera.card.reads;
        cost_begin(map);
        for(n=0;n<3;++n) {
            angle=peek(camera+4)&255;send("d");wait_value(camera+4,(uint8_t)((angle+1)&127));
            old=peek(frames);start=runner.cycles;next_frame(frames,old);elapsed=runner.cycles-start;
            if(elapsed>maximum) maximum=elapsed;
            printf("SCENE cpu=%s name=%s sample=%u cycles=%llu\n",capture_cpu,names[scene],n,(unsigned long long)elapsed);
        }
        CHECK(reads==machine->vera.card.reads);cost_report(capture_cpu);
        printf("TAIL cpu=%s name=%s samples=3 max_cycles=%llu\n",capture_cpu,names[scene],(unsigned long long)maximum);
    }
}
static void manual_label(void) {
    label(menu_enabled?14:8,6,"FIELD MANUAL",14);
    /* Wait for the bottom prompt before injecting Return. The Z80 can
     * still be drawing the key table when the heading appears. */
    if(menu_enabled) label(3,28,"H / PAD Y OR ENTER / A B  RETURN",14);
}
#include "campaign.inc"
int main(int argc,char** argv) {
    unsigned frames,camera,world,scene,offset,run,i,old,angle,turned,queued,map_at,video,dropped,ticks;
    uint64_t elapsed,start,next,reads,device_frames;uint8_t saved[512];char path[1024],engine_map[1024];const char* slash;
    if(argc==5 && (!strcmp(argv[1],"transfer") || !strcmp(argv[1],"irq") || !strcmp(argv[1],"kernel") || !strcmp(argv[1],"sweep") || !strcmp(argv[1],"columns") || !strcmp(argv[1],"half-columns") || !strcmp(argv[1],"rows") || !strcmp(argv[1],"half-rows"))) return transfer_probe(argv);
    unsigned has_tiles;
    CHECK(argc==6 || argc==7);capture_prefix=argv[5];capture_cpu=argv[1];
    machine=malloc(sizeof *machine);CHECK(machine);CHECK(emu_board_find(argv[1]));
    emu_machine_init(machine,emu_board_find(argv[1]));CHECK(emu_rom_load(machine,argv[2])==EMU_OK);
    CHECK(emu_sd_open(&machine->vera.card,argv[3])==EMU_OK);CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK);machine->uart.output=output;
    wait_text(0,"A:\\>");offset=used;send("CD GAMES\r");wait_text(offset,"GAMES>");
    frames=symbol(argv[4],"_rc_frames");camera=symbol(argv[4],"_rc_camera");world=symbol(argv[4],"_rc_world");scene=symbol(argv[4],"_rc_scene");
    expect_center_order=symbol_find(argv[4],"_rc_render_column")!=0;
    column_pc=symbol_find(argv[4],"_rc_column_write");
    plan_flag=symbol_find(argv[4],"_rc_wall_plan");
    if(machine->board->id==EMU_Z80) {
        rows_pc=symbol_find(argv[4],"_rc_column_pair_rows");
        if(rows_pc){
            pair_pc=symbol(argv[4],"_rc_column_pair_span");rows_half_at=symbol(argv[4],"_rc_column_half");
            composed_wall_pc=symbol(argv[4],"_rc_wall_build");composed_fg_pc=symbol(argv[4],"_rc_foreground_build");
        }
    }
    hit_pending_at=symbol_find(argv[4],"_rc_hit_pending");
    video=symbol(argv[4],"_rc_video_frames");dropped=symbol(argv[4],"_rc_dropped_steps");
    slash=strrchr(argv[4],'/');if(!slash) slash=strrchr(argv[4],'\\');CHECK(slash);
    snprintf(engine_map,sizeof engine_map,"%.*s/raycast-build/RAYENG.map",(int)(slash-argv[4]),argv[4]);map_at=symbol(engine_map,"_rc_map");
    campaign_enabled=symbol_find(engine_map,"_rc_stage")!=0;
    /* The performance runner also replays archived pre-menu binaries. */
    menu_enabled=symbol_find(argv[4],"_rc_menu")!=0;
    has_tiles=symbol_find(argv[4],"_rc_tile_attributes")!=0;
    memcpy(saved,machine->vera.vram+0x1fa00,512);
    if(getenv("JRE8BOS_RAYCAST_BOARD_BENCH")) {
        const char* record;unsigned id,drawn,steps,video_count,drops,pose,health,health_first=0,count=0;
        pattern_bench=symbol_find(argv[4],"_rc_pattern_column")!=0;
        if(plan_flag) {
            plan_masks=symbol_find(argv[4],"_rc_joint_masks");
            if(!plan_masks) plan_rows=symbol(argv[4],"_rc_joint_rows");
        }
        if(plan_flag) printf("PLAN: bitmap 40 vs %s\n",plan_masks?"packed":"absolute");
        if(pattern_bench) puts("PATTERN: 256 native wall masks");
        tile_bench=strstr(argv[4],"RAYBNCH2.map")!=NULL;
        unsigned char layer1[7];
        memcpy(layer1,machine->vera.regs+20,7);
        bench_map=argv[4];bench_active_at=symbol(argv[4],"_rc_bench_active");bench_id_at=symbol(argv[4],"_rc_bench_id");runner.trace=stack_trace;
        if(argc==7) {
            CHECK((tile_bench || plan_flag) && argv[6][0]>='1' && argv[6][0]<='3' && !argv[6][1]);
            fixture_zone=argv[6][0]-'0';
            fixture_start=symbol(engine_map,"_rc_game_start");
            fixture_prepare=symbol(argv[4],"_rc_prepare_foreground");
            fixture_stage=symbol(engine_map,"_rc_stage");
            fixture_frames=frames;fixture_world=world;fixture_camera=camera;fixture_map=map_at;
        }
        if(machine->board->id==EMU_Z80 && getenv("JRE8BOS_RAYCAST_BENCH_LATENCY")) {
            bench_sample_pc=symbol(argv[4],"_sample");bench_game_pc=symbol(engine_map,"_rc_game_tick");bench_frame_at=frames;
        }
        offset=used;send(tile_bench?"RAYBNCH2\r":"RAYBENCH\r");
        if(fixture_zone) {
            wait_text(offset,"RB DATA 0003");fixture_report();
            emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
        }
        if(tile_bench) {
            char bmp[512];
            wait_text(offset,"RB COMPARE");cycles(400000);
            snprintf(bmp,sizeof bmp,"%s-%s-comparison.bmp",capture_prefix,capture_cpu);
            guest_frame(&machine->vera,bmp);
        }
        wait_text(offset,"RAYBENCH: complete");wait_text(offset,"GAMES>");
        record=serial+offset;
        while((record=strstr(record,"RB DATA "))!=NULL) {
            CHECK(sscanf(record,"RB DATA %x frames=%x steps=%x video=%x dropped=%x angle=%x health=%x",&id,&drawn,&steps,&video_count,&drops,&pose,&health)==7);
            if(!(id==count && id<8 && steps==32 && !drops && drawn>0 && drawn<=32 && bench_cycles[id])) {
                printf("BENCH_REJECT id=%u expected=%u frames=%u steps=%u drops=%u cycles=%llu\n",id,count,drawn,steps,drops,(unsigned long long)(id<8?bench_cycles[id]:0));fflush(stdout);
            }
            CHECK(id==count && id<8 && steps==32 && !drops && drawn>0 && drawn<=32 && bench_cycles[id]);
            if(id<4) CHECK(drawn==32 && pose==96 && health==100);
            else {CHECK(pose==0 && video_count>=192);if(id==4) health_first=health;CHECK(health==health_first);}
            {
                const char* mode=(id&3)==1 || (id&3)==2 ?
                    (plan_flag?"plan":tile_bench?"tile":"40R"):(tile_bench?"bitmap":"40");
                printf("BOARD cpu=%s id=%u mode=%s phase=%s cycles=%llu frames=%u steps=%u video=%u health=%u\n",capture_cpu,id,mode,id<4?"render":"paced",(unsigned long long)bench_cycles[id],drawn,steps,video_count,health);
            }
            ++count;++record;
        }
        if(tile_bench) CHECK(!memcmp(layer1,machine->vera.regs+20,7));
        CHECK(count==8 && !bench_running);silence();CHECK(machine->vera.regs[13]!=6);
        CHECK(!memcmp(machine->vera.vram+0x1fa20,saved+32,480));
        if(machine->board->id==EMU_6502) {CHECK(soft_min>=0x7d00);printf("BENCH STACK cpu=6502 used=%u\n",0x7f00-soft_min);}
        else {CHECK(z80_min>=0x8000);printf("BENCH STACK cpu=z80 minimum=%04X\n",z80_min);}
        offset=used;send(tile_bench?"RAYBNCH2\r":"RAYBENCH\r");wait_text(offset,"RB BEGIN 0000");send("q");wait_text(offset,"GAMES>");CHECK(strstr(serial+offset,"RAYBENCH: cancelled"));
        offset=used;send(tile_bench?"RAYBNCH2\r":"RAYBENCH\r");cycles(200000);send("\003");wait_text(offset,"GAMES>");
        CHECK(machine->vera.regs[13]!=6);silence();CHECK(!memcmp(machine->vera.vram+0x1fa20,saved+32,480));
        if(tile_bench) CHECK(!memcmp(layer1,machine->vera.regs+20,7));
        puts("PASS: board benchmark sequence, real sampler, no timed SD reads, stack, cancellation and cleanup");
        if(rows_pc){CHECK(rows_checked && !rows_return);printf("COLUMN_EQUIV cpu=z80 checked=%u full-column pixels/source/registers composed=%u\n",rows_checked,composed_checked);}
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    for(run=0;run<2;++run) {
        if(!run) runner.trace=stack_trace;
        memset(machine->vera.vram+0x10000+29*8*160+3*4,0,4);
        start=runner.cycles;offset=used;send("RAYCAST\r");wait_text(offset,"RAYCAST: native");
        if(getenv("JRE8BOS_RAYCAST_FAULT") && !strncmp(getenv("JRE8BOS_RAYCAST_FAULT"),"menu",4)) goto fault_exit;
        if(menu_enabled) {
            label(5,28,"W/S      MOVE   ENTER  SELECT",6);
            label(12,13,">",11);
            wait_setting(25,'8');
        } else label(3,29,expect_center_order?"T:AUTO []:SPEED V:80/40/40R":"T: AUTO TURN []: SPEED V: DETAIL",6);
        printf("TRANSITION cpu=%s phase=title cached=%u cycles=%llu\n",capture_cpu,run,(unsigned long long)(runner.cycles-start));
        CHECK(!(peek(scene)&255));snprintf(path,sizeof path,"%s-%s-title.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
        if(!run) {
            if(!menu_enabled) {
                send("h");manual_label();send(" ");label(8,6,"SECTOR 7 / LOCKDOWN",14);
            } else {
                /* One pad edge per selection, even if Down is held through A. */
                adapter(0x20,1,32,0);label(12,16,">",11);
                start=runner.cycles;adapter(0x20,1,32,1);manual_label();
                adapter(0x20,1,0,0);label(3,18,"NEXT/RETRY/NEW  R          X",15);
                CHECK((peek(scene)&255)==2);
                snprintf(path,sizeof path,"%s-%s-help.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
                printf("TRANSITION cpu=%s phase=help cycles=%llu\n",capture_cpu,(unsigned long long)(runner.cycles-start));
                start=runner.cycles;adapter(0x20,1,2,0);label(12,13,">",11);adapter(0x20,1,0,0);CHECK(!(peek(scene)&255));
                printf("TRANSITION cpu=%s phase=help-return cycles=%llu\n",capture_cpu,(unsigned long long)(runner.cycles-start));
            }
        }
        if(run || !menu_enabled) send(" ");else {adapter(0x20,1,0,1);adapter(0x20,1,0,0);}
        if(getenv("JRE8BOS_RAYCAST_FAULT")) goto fault_exit;
        next_frame(frames,0);CHECK((peek(scene)&255)==1 && peek(camera)==1920 && peek(camera+2)==3200);
        CHECK((peek(world+27)&255)==100 && !(peek(world+28)&255));
        digit(9,'1');digit(10,'0');digit(11,'0');digit(25,'0');digit(26,'0');digit(27,'0');
        if(plan_flag && menu_enabled) {
            label(1,2,"[] SPD:",6);
            label(12,2,"K TURN:",6);
            label(23,2,"V:",6);
        }
        CHECK(setting_matches(8,'1') && setting_matches(19,'1') && setting_matches(25,'8'));
        snprintf(path,sizeof path,"%s-%s-start.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
        if(getenv("JRE8BOS_RAYCAST_DETAIL40")) {
            send("v");wait_setting(25,'4');old=peek(frames);next_frame(frames,old);reset_game(frames,world);
        }
        if(getenv("JRE8BOS_RAYCAST_RESPONSIVE")) {
            CHECK(expect_center_order);
            send("v");wait_setting(25,'4');old=peek(frames);next_frame(frames,old);
            start=runner.cycles;send("v");wait_setting(27,'R');old=peek(frames);next_frame(frames,old);
            printf("TRANSITION cpu=%s phase=40R-entry cycles=%llu\n",capture_cpu,(unsigned long long)(runner.cycles-start));
            reset_game(frames,world);
            snprintf(path,sizeof path,"%s-%s-responsive.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
        }
        watch_half=getenv("JRE8BOS_RAYCAST_RESPONSIVE")!=NULL;
        if(getenv("JRE8BOS_RAYCAST_SCENARIOS")) {
            if(getenv("JRE8BOS_RAYCAST_DETAIL40T")) {
                CHECK(has_tiles);
                send("v");wait_setting(25,'4');
                send("v");wait_setting(27,'R');
                send("v");wait_setting(27,'T');
                reset_game(frames,world);
                CHECK(machine->vera.composer[0][0]&32);
            }
            scene_samples(frames,camera,world,map_at,argv[4]);offset=used;send("q");wait_text(offset,"GAMES>");if(rows_pc) printf("COLUMN_EQUIV cpu=z80 checked=%u composed=%u\n",rows_checked,composed_checked);return 0;
        }
        if(!run) {watch_begin(3);old=peek(frames);next_frame(frames,old);watch_end(argv[1],"idle",1);}
        if(!run && getenv("JRE8BOS_RAYCAST_COST")) cost_begin(argv[4]);
        reads=machine->vera.card.reads;if(!run) watch_begin(2);elapsed=move_once("w",camera+2,-32,frames);
        if(!run) watch_end(argv[1],"walk",0);CHECK(reads==machine->vera.card.reads);
        printf("FRAME cpu=%s movement_cycles=%llu at_10MHz_ms=%.2f\n",argv[1],(unsigned long long)elapsed,(double)elapsed/10000.0);
        if(cost_active) {
            cost_report(argv[1]);
            watch_begin(2);
            angle=peek(camera+4)&255;send("d");wait_value(camera+4,(uint8_t)((angle+1)&127));
            old=peek(frames);start=runner.cycles;watch_pose=start;next_frame(frames,old);elapsed=runner.cycles-start;
            watch_end(argv[1],"turn",0);
            printf("TURN cpu=%s movement_cycles=%llu at_10MHz_ms=%.2f\n",argv[1],(unsigned long long)elapsed,(double)elapsed/10000.0);
            elapsed=move_once("w",camera+2,-31,frames);
            printf("WARM cpu=%s movement_cycles=%llu at_10MHz_ms=%.2f\n",argv[1],(unsigned long long)elapsed,(double)elapsed/10000.0);
            return 0;
        }
        angle=peek(camera+4)&255;send("d");wait_value(camera+4,(uint8_t)((angle+1)&127));old=peek(frames);next_frame(frames,old);
        snprintf(path,sizeof path,"%s-%s-turn.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
        if(!run) {
            reset_game(frames,world);watch_begin(2);fire_sentinel(world,frames);watch_end(argv[1],"fire",0);
            /* At this sample the closed blue door can legitimately match a
             * sentinel's torso color. Check the legs against the floor. */
            CHECK(machine->vera.vram[0x10000+154*160+84]!=0xDD);
            send("p");paused_label();old=peek(frames);ticks=peek(world+25);cycles(2000000);CHECK(peek(frames)==old && peek(world+25)==ticks);
            machine->vera.vram[0x10000+200*160+8]=0xAB;send("m");cycles(1000000);
            CHECK(machine->vera.vram[0x10000+200*160+8]==0xAB && peek(frames)==old);silence();
            send("p");old=peek(frames);next_frame(frames,old);adapter(0x7f,0,1,0);paused_label();
            old=peek(frames);cycles(1000000);CHECK(peek(frames)==old);
            /* Same two-second held turn at each rendering detail setting. */
            for(i=0;i<(has_tiles?4u:expect_center_order?3u:2u);++i) {
                unsigned completed=0,seen,reports=0,hz=10,mixed=getenv("JRE8BOS_RAYCAST_MIXED_STREAM")!=NULL;
                uint64_t first_frame=0,last_frame=0;
                const char* rate=getenv("JRE8BOS_RAYCAST_STREAM_HZ");
                if(rate) {hz=(unsigned)atoi(rate);CHECK(hz>=10 && hz<=125);}
                reset_game(frames,world);
                if(i==2) memcpy(responsive_reference,machine->vera.vram+0x11400,sizeof responsive_reference);
                if(i) {send("v");wait_setting(i==1?25:27,i==3?'T':i==2?'R':'4');old=peek(frames);next_frame(frames,old);}
                if(i==3) {
                    unsigned cells=0,k;
                    reset_game(frames,world);
                    CHECK(machine->vera.composer[0][0]&32);
                    for(k=0;k<4096;k+=2) cells+=!!machine->vera.vram[0x4001+k];
                    CHECK(cells && cells<720);
                    send("h");manual_label();CHECK(!(machine->vera.composer[0][0]&32));
                    old=peek(frames);send(" ");next_frame(frames,old);
                    CHECK(setting_matches(27,'T') && (machine->vera.composer[0][0]&32));
                    snprintf(path,sizeof path,"%s-%s-tiles.bmp",argv[5],argv[1]);
                    guest_frame(&machine->vera,path);
                }
                if(i==2) {
                    reset_game(frames,world);
                    responsive_check();
                    old=peek(frames);send("h");manual_label();send(" ");next_frame(frames,old);
                    CHECK(setting_matches(27,'R'));responsive_check();
                    snprintf(path,sizeof path,"%s-%s-responsive.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
                }
                angle=peek(camera+4)&255;old=peek(video);device_frames=machine->vera.frames;
                seen=peek(frames);
                start=runner.cycles;next=start;queued=0;
                if(rate || mixed) printf("STREAM_BEGIN cpu=%s mode=%u hz=%u mixed=%u cycles=%llu\n",capture_cpu,i,hz,mixed,(unsigned long long)start);
                while(runner.cycles-start<20000000) {
                    if(reports<hz*2 && runner.cycles>=next) {
                        adapter(0x20,1,0x80,0);
                        if(mixed) adapter(0x30,5,0,0);
                        ++reports;next=start+(uint64_t)reports*10000000/hz;
                        if(machine->gpio.input_count>queued) queued=machine->gpio.input_count;
                    }
                    cycles(5000);
                    if(peek(frames)!=seen) {
                        seen=peek(frames);
                        if(!completed) first_frame=runner.cycles;
                        last_frame=runner.cycles;
                        ++completed;
                    }
                }
                adapter(0x20,1,0,0);cycles(7000000);turned=((peek(camera+4)&255)-angle)&127;angle=peek(camera+4)&255;cycles(5000000);
                printf("STREAM cpu=%s rays=%s steps=%u release=%u queue=%u dropped=%u reports=%u hz=%u mixed=%u\n",argv[1],i==3?"40T":i==2?"40R":i?"40":"80",turned,(peek(camera+4)&255)==angle,machine->gpio.input_count,peek(dropped),reports,hz,mixed);
                CHECK((peek(camera+4)&255)==angle && !machine->gpio.input_count && turned>=18 && turned<=22 && !peek(dropped));
                printf("CLOCK cpu=%s rays=%s observed=%u device=%llu\n",argv[1],i==3?"40T":i==2?"40R":i?"40":"80",(unsigned)(peek(video)-old),(unsigned long long)(machine->vera.frames-device_frames));
                CHECK((unsigned)(peek(video)-old)+2>=machine->vera.frames-device_frames);
                if(completed>1) printf("PLAY cpu=%s mode=%s intervals=%u cycles=%llu\n",argv[1],i==3?"40T":i==2?"40R":i?"40":"80",completed-1,(unsigned long long)(last_frame-first_frame));
                printf("PACE cpu=%s rays=%s turns=%u max_queue=%u dropped=%u\n",argv[1],i==3?"40T":i==2?"40R":i?"40":"80",turned,queued,peek(dropped));
            }
            if(has_tiles) {
                /* Paused cycling must not mutate the frozen picture. */
                send("p");paused_label();old=peek(frames);
                send("v");wait_setting(25,'8');CHECK(peek(frames)==old);
                send("p");next_frame(frames,old);
                CHECK(!(machine->vera.composer[0][0]&32));
                send("v");wait_setting(25,'4');old=peek(frames);next_frame(frames,old);
                send("v");wait_setting(27,'R');old=peek(frames);next_frame(frames,old);
            }
            if(expect_center_order) {
                reset_game(frames,world);watch_half=1;watch_begin(2);elapsed=move_once("w",camera+2,-32,frames);watch_end(argv[1],"responsive-walk",0);watch_half=0;
                printf("RESPONSIVE cpu=%s movement_cycles=%llu ms=%.2f\n",argv[1],(unsigned long long)elapsed,(double)elapsed/10000.0);
                CHECK(watch_view_writes<=11520 && watch_view_writes>0);
                send("p");paused_label();old=peek(frames);
                if(has_tiles) {send("v");wait_setting(27,'T');}
                send("v");wait_setting(25,'8');send("v");wait_setting(25,'4');CHECK(setting_matches(27,' '));CHECK(peek(frames)==old);
                send("p");old=peek(frames);next_frame(frames,old);CHECK(machine->vera.vram[0x10000+159*160+78]==0x44);
            }
            reset_game(frames,world);elapsed=move_once("w",camera+2,-32,frames);
            printf("DETAIL cpu=%s rays=40 movement_cycles=%llu ms=%.2f\n",argv[1],(unsigned long long)elapsed,(double)elapsed/10000.0);
            send("]");wait_setting(8,'2');CHECK(setting_matches(19,'1'));move_once("w",camera+2,-64,frames);
            send("[");wait_setting(8,'1');CHECK(setting_matches(19,'1'));reset_game(frames,world);move_once("z",camera,-32,frames);CHECK(peek(camera+2)==3200);
            /* Brackets must not affect the active turn rate. */
            send("k");wait_setting(19,'2');
            send("]");wait_setting(8,'2');CHECK(setting_matches(19,'2'));
            send("]");wait_setting(8,'3');CHECK(setting_matches(19,'2'));
            send("k");wait_setting(19,'3');CHECK(setting_matches(8,'3'));
            send("[");wait_setting(8,'2');CHECK(setting_matches(19,'3'));
            send("k");wait_setting(19,'1');CHECK(setting_matches(8,'2'));
            send("[");wait_setting(8,'1');CHECK(setting_matches(19,'1'));
            /* Independent turn setting, bounded cycle, paused dirty regions,
             * fine steps and release. Walking speed stays at one. */
            send("p");paused_label();old=peek(frames);ticks=peek(world+25);
            machine->vera.vram[0x10000+200*160+8]=0xAB;
            send("k");wait_setting(19,'2');CHECK(setting_matches(8,'1'));
            send("k");wait_setting(19,'3');send("k");wait_setting(19,'1');
            CHECK(peek(frames)==old && peek(world+25)==ticks && machine->vera.vram[0x10000+200*160+8]==0xAB);
            send("p");wait_value(symbol(argv[4],"_rc_timing_active"),1);
            angle=peek(camera+4)&255;send("d");wait_value(camera+4,(uint8_t)((angle+1)&127));old=peek(frames);next_frame(frames,old);
            send("k");wait_setting(19,'2');angle=peek(camera+4)&255;send("a");wait_value(camera+4,(uint8_t)((angle-2)&127));old=peek(frames);next_frame(frames,old);
            CHECK(setting_matches(8,'1'));send("k");wait_setting(19,'3');send("k");wait_setting(19,'1');
            /* Locked door, real key pickup, open doorway, and help-state restore. */
            reset_game(frames,world);fire_sentinel(world,frames);
            while(peek(camera+2)>2752) move_once("w",camera+2,-32,frames);
            send("e");wait_value(world+37,3);CHECK(!(peek(world+34)&255) && machine->ram[map_at+151]==5);
            reset_game(frames,world);fire_sentinel(world,frames);
            while(!(peek(world+33)&255)) move_once("z",camera,-32,frames);
            while(peek(camera)<1920) move_once("x",camera,32,frames);
            while(peek(camera+2)>2752) move_once("w",camera+2,-32,frames);
            send("\r");wait_value(world+34,1);old=peek(frames);next_frame(frames,old);CHECK(!machine->ram[map_at+151]);
            send("h");manual_label();ticks=peek(world+25);cycles(2000000);CHECK(peek(world+25)==ticks);
            send(" ");old=peek(frames);next_frame(frames,old);CHECK((peek(world+33)&255) && (peek(world+34)&255) && !machine->ram[map_at+151]);
            snprintf(path,sizeof path,"%s-%s-door.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
            send("p");paused_label();machine->ram[world+27]=70;put_word(camera,2944);put_word(camera+2,3200);
            send("p");wait_value(world+27,95);old=peek(frames);next_frame(frames,old);digit(9,'0');digit(10,'9');digit(11,'5');
            CHECK((peek(world+35)&2)!=0);
            /* Damage and firing share a tick but have independent PSG voices. */
            reset_game(frames,world);send("m");cycles(500000);send("p");paused_label();
            put_word(world,peek(camera));put_word(world+2,peek(camera+2));machine->ram[world+27]=100;put_word(world+25,7);
            send("p");wait_value(symbol(argv[4],"_rc_timing_active"),1);send(" ");wait_value(world+27,90);psg(1,1220);CHECK(machine->vera.vram[0x1f9c6+1]==0xC0);CHECK(machine->vera.vram[0x1f9c2]&63);
            psg(1,330);CHECK(machine->vera.vram[0x1f9c6+1]==0x80);label(26,3,"[^]",10);
            snprintf(path,sizeof path,"%s-%s-damage.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
            silence();printf("PASS cpu=%s distinct attacked sound, simultaneous shot, finite clocked audio\n",argv[1]);
            for(i=1;i<4;++i) {
                send("p");paused_label();machine->ram[world+27]=100;put_word(world+25,7);
                /* Stay within the clear spawn tile; its south neighbor is a
                 * wall, and a fixture inside it must not attack through it. */
                put_word(world,peek(camera)+(i==1?96:i==3?-96:0));put_word(world+2,peek(camera+2)+(i==2?96:0));
                send("p");wait_value(world+27,90);label(26,3,i==1?"[>]":i==2?"[v]":"[<]",10);silence();
            }
            wait_value(world+32,0);label(26,3,"   ",10);
            snprintf(path,sizeof path,"%s-%s-feedback.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
            send("p");paused_label();machine->ram[world+27]=10;put_word(world+25,7);send("p");wait_value(world+29,2);old=peek(frames);psg(1,330);silence();if(peek(frames)==old) next_frame(frames,old);
            old=peek(frames);cycles(1000000);CHECK(peek(frames)==old);snprintf(path,sizeof path,"%s-%s-loss.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
            if(menu_enabled) {
                label(2,27,"LOST   X/R: RETRY",10);
                adapter(0x20,1,0,2);wait_value(world+27,100);adapter(0x20,1,0,0);
                old=peek(frames);next_frame(frames,old);
            } else reset_game(frames,world);
            send("p");paused_label();
            for(i=0;i<5;++i) machine->ram[world+i*5+4]=0;machine->ram[world+28]=5;machine->ram[world+33]=machine->ram[world+34]=1;
            put_word(camera,3456);put_word(camera+2,3456);send("p");wait_value(world+29,1);old=peek(frames);next_frame(frames,old);silence();
            snprintf(path,sizeof path,"%s-%s-win.bmp",argv[5],argv[1]);guest_frame(&machine->vera,path);
            if(campaign_enabled) campaign_flow(frames,camera,world,map_at,symbol(argv[4],"_rc_timing_active"));
            reset_game(frames,world);adapter(0x20,1,0,1);wait_value(world+4,0);adapter(0x20,1,0,0);cycles(3000000);CHECK((peek(world+28)&255)==1);
            runner.trace=NULL;stack_active=0;
            if(machine->board->id==EMU_6502) {printf("STACK cpu=6502 used=%u reserve=%u\n",0x7f00-soft_min,soft_min-0x7d00);CHECK(soft_min>=0x7d00);}
            else {printf("STACK cpu=z80 minimum=%04X reserve=%u\n",z80_min,z80_min-0x8000);CHECK(z80_min>=0x8000);}
            puts("PASS: title/help, clocked controls, strafe, key/door/health, combat, terminal states and cleanup");
        }
        offset=used;send(run?"\003":"q");wait_text(offset,"GAMES>");CHECK(machine->vera.regs[13]!=6);silence();
        for(i=2;i<30;++i) CHECK(machine->vera.vram[0x1fa00+i]==saved[i]);CHECK(!memcmp(machine->vera.vram+0x1fa20,saved+32,480));
        printf("PASS cpu=%s cached_run=%u movement/turn/exit/palette\n",argv[1],run);
    }
    offset=used;send("RAYCAST\r");wait_text(offset,"RAYCAST: native");cycles(200000);send("\003");wait_text(offset,"GAMES>");CHECK(machine->vera.regs[13]!=6);
    puts("PASS: cancellation during setup restores the console");
    if(menu_enabled) {
        offset=used;send("RAYCAST\r");wait_text(offset,"RAYCAST: native");
        wait_setting(25,'8');send("w");label(12,19,">",11);
        offset=used;adapter(0x20,1,1,0);wait_text(offset,"GAMES>");
        CHECK(machine->vera.regs[13]!=6);silence();
        puts("PASS: Up wraps to Quit, pad B exits to the shell");
    }
    if(rows_pc){CHECK(rows_checked && !rows_return);printf("COLUMN_EQUIV cpu=z80 checked=%u full-column pixels/source/registers composed=%u\n",rows_checked,composed_checked);}
    emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
fault_exit:
    wait_text(offset,"GAMES>");CHECK(strstr(serial+offset,"install matching game modules"));
    CHECK(machine->vera.regs[13]!=6);silence();CHECK(!memcmp(machine->vera.vram+0x1fa20,saved+32,480));
    puts("PASS: checked module failure restores console and palette");emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
}
