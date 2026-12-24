#include "jre8emu/snapshot.h"
#include "jre8emu/hash.h"
#include "jre8emu/replay.h"
#include "jre8emu/debug.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c);exit(1);} } while(0)
static void digest(const char *path,uint8_t bytes[32])
{
    FILE *file=fopen(path,"rb"); CHECK(file);
    CHECK(emu_sha256_file(file,bytes)==EMU_OK && !fclose(file));
}
static void test(const char *name)
{
    emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input input={0};
    emu_replay log; emu_debug debug;
    uint8_t before[32],after[32]; uint64_t cycles; FILE *file; emu_cpu_state expected,actual;
    CHECK(m); emu_machine_init(m,emu_board_find(name));
    {
        uint8_t sector[512]={0}; unsigned i;
        file=fopen("snapshot-base.img","wbx"); CHECK(file);
        for(i=0;i<8;++i) CHECK(fwrite(sector,1,sizeof sector,file)==sizeof sector);
        CHECK(!fclose(file));
        CHECK(emu_sd_open(&m->vera.card,"snapshot-base.img")==EMU_OK);
        memset(sector,0x5a,sizeof sector);
        CHECK(emu_sd_sector_write(&m->vera.card,3,sector)==EMU_OK);
        m->vera.card.write_pending=true; m->vera.card.write_lba=4;
        m->vera.card.write_count=19; memset(m->vera.card.write_data,0xa7,19);
    }
    if(m->board->id==EMU_6502) {
        static const uint8_t code[]={0xa9,0x37,0x8d,0,2,0xee,1,2,0x4c,0,0x80};
        memcpy(m->rom,code,sizeof code); m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80;
    } else {
        static const uint8_t code[]={0x3e,0x37,0x32,0,0x82,0x21,1,0x82,0x34,0xc3,0,0};
        memcpy(m->rom,code,sizeof code);
    }
    CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    CHECK(emu_host_key(&input,0x1c,false,true)==EMU_OK);
    m->gpio.lcd_half=true; m->gpio.lcd_write=0xa0;
    m->gpio.rtc.bits=3; m->gpio.rtc.phase=0; m->gpio.rtc.byte=5;
    m->vera.spi_busy=true; m->vera.spi_deadline=100000;
    CHECK(emu_runner_cycles(&r,17)==EMU_OK);
    CHECK(emu_snapshot_save(&r,&input,"checkpoint.state")==EMU_OK);
    CHECK(emu_snapshot_save(&r,&input,"snapshot-base.img")==EMU_INVALID);
    emu_debug_init(&debug,&r);
    {
        uint8_t bytes[2],first[32],last[32];
        CHECK(emu_snapshot_digest(&r,&input,first)==EMU_OK);
        CHECK(emu_debug_peek(&debug,EMU_MEMORY,m->board->id==EMU_6502?0x8000:0,bytes,2)==EMU_OK);
        CHECK(emu_debug_peek(&debug,EMU_MEMORY,0xffff,bytes,2)==EMU_INVALID);
        CHECK(emu_snapshot_digest(&r,&input,last)==EMU_OK && !memcmp(first,last,32));
    }
    emu_replay_init(&log); CHECK(emu_replay_begin(&log,&r,&input)==EMU_OK);
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_KEY,0x32,2,0})==EMU_OK);
    CHECK(emu_host_key(&input,0x32,false,true)==EMU_OK);
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_MOUSE,-17,23,3})==EMU_OK);
    CHECK(emu_host_mouse(&input,-17,23,3)==EMU_OK);
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_PAD,2,0x805,0})==EMU_OK);
    CHECK(emu_host_snes(&input,2,0x805)==EMU_OK);
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_WHEEL,-3,0,0})==EMU_OK);
    CHECK(emu_host_wheel(&input,-3)==EMU_OK);
    {
        const uint8_t serial[]={'A','B'}; unsigned i; bool overflow=false;
        for(i=0;i<sizeof serial;++i) CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_SERIAL,serial[i],0,0})==EMU_OK);
        CHECK(emu_uart_queue_input(&m->uart,serial,sizeof serial,m->now)==EMU_OK);
        for(i=0;i<EMU_HOST_INPUT_CAPACITY+32;++i) {
            emu_result result;
            CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_MOUSE,1,0,0})==EMU_OK);
            result=emu_host_mouse(&input,1,0,0); CHECK(result==EMU_OK || result==EMU_OVERFLOW);
            if(result==EMU_OVERFLOW) overflow=true;
        }
        CHECK(overflow);
    }
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_DRAIN,0,0,0})==EMU_OK);
    emu_host_input_drain(&input,&m->gpio);
    CHECK(emu_runner_cycles(&r,100)==EMU_OK);
    CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_RELEASE,0,0,0})==EMU_OK);
    emu_host_release(&input);
    CHECK(emu_runner_cycles(&r,631)==EMU_OK); expected=emu_cpu_inspect(r.cpu);
    CHECK(emu_snapshot_save(&r,&input,"expected.state")==EMU_OK);
    CHECK(emu_replay_save(&log,"inputs.replay")==EMU_OK);
    digest("expected.state",before);
    CHECK(emu_snapshot_load(&r,&input,"checkpoint.state")==EMU_OK);
    CHECK(r.cycles==17 && m->gpio.lcd_half && m->gpio.rtc.bits==3 && m->vera.spi_busy);
    CHECK(input.count && input.held[0x1c]);
    CHECK(m->vera.card.overlay_dirty && m->vera.card.write_pending && m->vera.card.write_count==19 &&
        m->vera.card.write_data[18]==0xa7);
    {
        uint8_t sector[512];
        /* Reading increments the model's counters, so restore afterwards for replay. */
        CHECK(emu_sd_sector_read(&m->vera.card,3,sector)==EMU_OK && sector[0]==0x5a && sector[511]==0x5a);
        CHECK(emu_snapshot_load(&r,&input,"checkpoint.state")==EMU_OK);
    }
    CHECK(emu_replay_load(&log,"inputs.replay")==EMU_OK);
    CHECK(emu_replay_run(&log,&r,&input,50)==EMU_OK);
    CHECK(emu_replay_run(&log,&r,&input,681)==EMU_OK); actual=emu_cpu_inspect(r.cpu);
    CHECK(expected.pc==actual.pc && expected.a==actual.a && expected.sp==actual.sp);
    CHECK(emu_snapshot_save(&r,&input,"actual.state")==EMU_OK);
    digest("actual.state",after); CHECK(!memcmp(before,after,32));
    CHECK(emu_debug_run(&debug,1000,true)==EMU_OK && debug.hit);
    debug.breaks[0]=m->board->id==EMU_6502?0x8000:0; debug.break_count=1;
    CHECK(emu_debug_run(&debug,1000,false)==EMU_OK && debug.hit && r.last.bus.address==debug.breaks[0]);
    debug.break_count=0; debug.watch_count=1;
    debug.watches[0]=(emu_watch){EMU_MEMORY,EMU_WRITE,
        m->board->id==EMU_6502?0x0200:0x8200,m->board->id==EMU_6502?0x0200:0x8200};
    CHECK(emu_debug_run(&debug,1000,false)==EMU_OK && debug.hit && r.last.bus.direction==EMU_WRITE);
    CHECK(emu_snapshot_load(&r,&input,"expected.state")==EMU_OK);
    /* Failed identity checks must retain the running machine and input. */
    m->rom[31]^=1;
    CHECK(emu_snapshot_load(&r,&input,"checkpoint.state")==EMU_INVALID);
    m->rom[31]^=1;
    CHECK(emu_snapshot_save(&r,&input,"actual.state")==EMU_OK);
    digest("actual.state",after); CHECK(!memcmp(before,after,32));
    cycles=r.cycles;
    file=fopen("checkpoint.state","r+b"); CHECK(file && !fseek(file,128,SEEK_SET));
    CHECK(fputc(0x55,file)!=EOF && !fclose(file));
    CHECK(emu_snapshot_load(&r,&input,"checkpoint.state")==EMU_INVALID && r.cycles==cycles);
    CHECK(emu_snapshot_save(&r,&input,"actual.state")==EMU_OK);
    digest("actual.state",after); CHECK(!memcmp(before,after,32));
    {
        /* Failed replay loads retain the previous usable recording. */
        uint32_t count=log.count;
        file=fopen("inputs.replay","ab"); CHECK(file && fputc(0,file)!=EOF && !fclose(file));
        CHECK(emu_replay_load(&log,"inputs.replay")==EMU_INVALID && log.count==count);
        CHECK(emu_replay_begin(&log,&r,&input)==EMU_OK);
        CHECK(emu_replay_append(&log,(emu_input_event){m->now,EMU_INPUT_PAD,4,0,0})==EMU_INVALID);
        CHECK(emu_runner_cycles(&r,1)==EMU_OK);
        CHECK(emu_replay_run(&log,&r,&input,1)==EMU_INVALID);
    }
    {
        uint8_t header[8];
        m->vera.card.written_blocks=1;
        CHECK(emu_snapshot_save(&r,&input,"write-status.state")==EMU_OK);
        file=fopen("write-status.state","rb"); CHECK(file);
        CHECK(fread(header,1,8,file)==8 && header[7]==10 && !fclose(file));
        CHECK(emu_snapshot_digest(&r,&input,before)==EMU_OK);
        m->vera.card.written_blocks=0;
        CHECK(emu_snapshot_load(&r,&input,"write-status.state")==EMU_OK);
        CHECK(m->vera.card.written_blocks==1);
        CHECK(emu_snapshot_digest(&r,&input,after)==EMU_OK && !memcmp(before,after,32));
        CHECK(emu_snapshot_load(&r,&input,"expected.state")==EMU_OK);
        CHECK(m->vera.card.written_blocks==0);
        CHECK(!remove("write-status.state"));
    }
    {
        m->vera.card.csd_flags=0x50; m->vera.card.program_csd=true;
        m->vera.card.write_pending=true; m->vera.card.multi_write=false; m->vera.card.write_count=11;
        CHECK(emu_snapshot_save(&r,&input,"csd.state")==EMU_OK);
        CHECK(emu_snapshot_digest(&r,&input,before)==EMU_OK);
        m->vera.card.csd_flags=0x40; m->vera.card.program_csd=false; m->vera.card.write_count=0;
        CHECK(emu_snapshot_load(&r,&input,"csd.state")==EMU_OK);
        CHECK(m->vera.card.csd_flags==0x50 && m->vera.card.program_csd && m->vera.card.write_count==11);
        CHECK(emu_snapshot_digest(&r,&input,after)==EMU_OK && !memcmp(before,after,32));
        CHECK(emu_snapshot_load(&r,&input,"expected.state")==EMU_OK && !remove("csd.state"));
    }
    {
        unsigned phase;
        for(phase=1;phase<=2;++phase) {
            uint8_t header[8];
            m->vera.card.erase_phase=(uint8_t)phase;
            m->vera.card.erase_first=2; m->vera.card.erase_last=phase==2?4:0;
            m->vera.card.status2=0x20;
            CHECK(emu_snapshot_save(&r,&input,"erase.state")==EMU_OK);
            file=fopen("erase.state","rb"); CHECK(file);
            CHECK(fread(header,1,8,file)==8 && header[7]==10 && !fclose(file));
            CHECK(emu_snapshot_digest(&r,&input,before)==EMU_OK);
            m->vera.card.erase_phase=m->vera.card.status2=0;
            m->vera.card.erase_first=m->vera.card.erase_last=0;
            CHECK(emu_snapshot_load(&r,&input,"erase.state")==EMU_OK);
            CHECK(m->vera.card.erase_phase==phase && m->vera.card.erase_first==2 &&
                m->vera.card.erase_last==(phase==2?4u:0u) && m->vera.card.status2==0x20);
            CHECK(emu_snapshot_digest(&r,&input,after)==EMU_OK && !memcmp(before,after,32));
        }
        CHECK(emu_snapshot_load(&r,&input,"expected.state")==EMU_OK);
        CHECK(!m->vera.card.erase_phase && !m->vera.card.status2);
        CHECK(!remove("erase.state"));
    }
    emu_replay_free(&log); emu_runner_destroy(&r); emu_machine_destroy(m); free(m);
    CHECK(!remove("checkpoint.state") && !remove("expected.state") && !remove("actual.state") && !remove("inputs.replay"));
    CHECK(!remove("snapshot-base.img"));
}
static void test_faulted(const char *name)
{
    emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0}; uint8_t before[32],after[32];
    CHECK(m); emu_machine_init(m,emu_board_find(name));
    if(m->board->id==EMU_6502) {
        const uint8_t code[]={0xad,0x80,0xfe}; memcpy(m->rom,code,sizeof code); m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80;
    } else { m->rom[0]=0xdb; m->rom[1]=0x80; }
    CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    CHECK(emu_runner_cycles(&r,128)==EMU_UNMAPPED && r.faulted && r.clock.next==m->now);
    CHECK(emu_snapshot_digest(&r,&in,before)==EMU_OK);
    CHECK(emu_snapshot_save(&r,&in,"faulted.state")==EMU_OK);
    emu_runner_destroy(&r); CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    CHECK(emu_snapshot_load(&r,&in,"faulted.state")==EMU_OK && r.faulted);
    CHECK(emu_snapshot_digest(&r,&in,after)==EMU_OK && !memcmp(before,after,32));
    CHECK(emu_runner_cycles(&r,1)==EMU_INVALID); /* inspect/reset, never silently resume a fault */
    emu_runner_destroy(&r); emu_machine_destroy(m); free(m); CHECK(!remove("faulted.state"));
}
static void test_z80_history(void)
{
    /* Check every T-state across flag-writing, POP AF, prefix and carry ops.
     * Each restored continuation must reproduce the complete state digest. */
    const uint8_t code[]={0x31,0x00,0x90,0x21,0x29,0x00,0xe5,0xf1,
        0x37,0x3f,0x3c,0xdd,0x37,0x3f,0xc3,0x03,0x00};
    emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0};
    uint8_t expected[32],actual[32]; unsigned i;
    CHECK(m); emu_machine_init(m,emu_board_find("z80"));
    CHECK(emu_vera_set_profile(&m->vera,EMU_VERA_REV4)==EMU_OK);memcpy(m->rom,code,sizeof code);
    CHECK(emu_runner_init(&r,m,10000000)==EMU_OK);
    for(i=0;i<100;++i) {
        CHECK(emu_snapshot_save(&r,&in,"history.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,61)==EMU_OK);
        CHECK(emu_snapshot_digest(&r,&in,expected)==EMU_OK);
        CHECK(emu_snapshot_load(&r,&in,"history.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,61)==EMU_OK);
        CHECK(emu_snapshot_digest(&r,&in,actual)==EMU_OK && !memcmp(expected,actual,32));
        CHECK(emu_snapshot_load(&r,&in,"history.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,1)==EMU_OK);
    }
    /* Construct the documented old wire layout, independently of the writer:
     * 44-byte header + 80-byte runner + 64-byte Z80, then two new Q bytes.
     * Format 1 omits 14 SD extension bytes plus the 145-byte format-6
     * audio/backend suffix, plus the format-7 graphics extension. */
    {
        FILE *file=fopen("history.state","rb"); long length; uint8_t *bytes; emu_sha256 hash;
        CHECK(file && !fseek(file,0,SEEK_END)); length=ftell(file); CHECK(length>224);
        CHECK(!fseek(file,0,SEEK_SET)); bytes=malloc((size_t)length); CHECK(bytes);
        CHECK(fread(bytes,1,(size_t)length,file)==(size_t)length && !fclose(file));
        CHECK(bytes[7]==10);
        length-=EMU_VERA_R48_STATE_BYTES;
        bytes[7]=9;
        emu_sha256_init(&hash);emu_sha256_update(&hash,bytes,(size_t)length-32);
        emu_sha256_finish(&hash,bytes+length-32);
        file=fopen("legacy9.state","wb");CHECK(file);
        CHECK(fwrite(bytes,1,(size_t)length,file)==(size_t)length && !fclose(file));
        CHECK(emu_snapshot_load(&r,&in,"legacy9.state")==EMU_OK && m->vera.profile==EMU_VERA_REV4 && emu_runner_cycles(&r,100)==EMU_OK);
        CHECK(!remove("legacy9.state"));
        long legacy8=length-2;
        bytes[7]=8;
        emu_sha256_init(&hash); emu_sha256_update(&hash,bytes,(size_t)legacy8-32);
        emu_sha256_finish(&hash,bytes+legacy8-32);
        file=fopen("legacy8.state","wb"); CHECK(file);
        CHECK(fwrite(bytes,1,(size_t)legacy8,file)==(size_t)legacy8 && !fclose(file));
        CHECK(emu_snapshot_load(&r,&in,"legacy8.state")==EMU_OK && emu_runner_cycles(&r,100)==EMU_OK);
        CHECK(!remove("legacy8.state"));
        long legacy7=length-EMU_VERA_BUS_STATE_BYTES-2;
        bytes[7]=7;
        emu_sha256_init(&hash); emu_sha256_update(&hash,bytes,(size_t)legacy7-32);
        emu_sha256_finish(&hash,bytes+legacy7-32);
        file=fopen("legacy7.state","wb"); CHECK(file);
        CHECK(fwrite(bytes,1,(size_t)legacy7,file)==(size_t)legacy7 && !fclose(file));
        CHECK(emu_snapshot_load(&r,&in,"legacy7.state")==EMU_OK && emu_runner_cycles(&r,100)==EMU_OK);
        CHECK(!remove("legacy7.state"));
        /* Format 6 ends immediately before the graphics block. */
        long legacy6=length-EMU_SCANOUT_STATE_BYTES-EMU_VERA_BUS_STATE_BYTES-2;
        bytes[7]=6;
        emu_sha256_init(&hash); emu_sha256_update(&hash,bytes,(size_t)legacy6-32);
        emu_sha256_finish(&hash,bytes+legacy6-32);
        file=fopen("legacy6.state","wb"); CHECK(file);
        CHECK(fwrite(bytes,1,(size_t)legacy6,file)==(size_t)legacy6 && !fclose(file));
        CHECK(emu_snapshot_load(&r,&in,"legacy6.state")==EMU_OK && emu_runner_cycles(&r,100)==EMU_OK);
        CHECK(!remove("legacy6.state"));
        bytes[7]=1;
        memmove(bytes+188,bytes+190,(size_t)length-190); length-=163+EMU_SCANOUT_STATE_BYTES+EMU_VERA_BUS_STATE_BYTES;
        emu_sha256_init(&hash); emu_sha256_update(&hash,bytes,(size_t)length-32);
        emu_sha256_finish(&hash,bytes+length-32);
        file=fopen("legacy.state","wb"); CHECK(file);
        CHECK(fwrite(bytes,1,(size_t)length,file)==(size_t)length && !fclose(file)); free(bytes);
        CHECK(emu_snapshot_load(&r,&in,"legacy.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,100)==EMU_OK);
        CHECK(!remove("legacy.state"));
    }
    emu_runner_destroy(&r); emu_machine_destroy(m); free(m); CHECK(!remove("history.state"));
}
static void test_audio_history(const char *name)
{
    emu_machine *m=malloc(sizeof *m); emu_runner r; emu_host_input in={0}; uint8_t expected[32],actual[32];
    CHECK(m); emu_machine_init(m,emu_board_find(name));
    m->rom[0]=m->board->id==EMU_Z80?0xc3:0x4c; m->rom[1]=0; m->rom[2]=m->board->id==EMU_Z80?0:0x80;
    m->rom[0x7ffc]=0; m->rom[0x7ffd]=0x80;
    m->vera.composer[0][0]=0x71;
    m->vera.regs[13]=m->vera.regs[20]=7;
    m->vera.regs[15]=0x20; m->vera.regs[22]=0x40;
    memset(m->vera.vram+0x4000,1,0x4000);
    memset(m->vera.vram+0x8000,2,0x4000);
    m->vera.vram[0x1fa02]=0xf0; m->vera.vram[0x1fa05]=0x0f;
    m->vera.vram[0x1fc00]=0x80; m->vera.vram[0x1fc01]=0x80;
    m->vera.vram[0x1fc06]=0x1c; m->vera.vram[0x1fc07]=0x30;
    memset(m->vera.vram+0x1000,3,64);
    for(unsigned i=0;i<64;++i) {
        uint8_t value=i%4==2?255:i%4==3?(uint8_t)((i/4)*16):255;
        emu_audio_attr(&m->vera.audio,i,value); m->vera.vram[0x1f9c0+i]=value;
        CHECK(emu_machine_advance(m,m->now+40)==EMU_OK);
    }
    emu_audio_control(&m->vera.audio,0x3f); m->vera.audio.rate=128;
    for(unsigned i=0;i<5;++i) {
        emu_audio_write(&m->vera.audio,(uint8_t)(0x40+i)); CHECK(emu_machine_advance(m,m->now+40)==EMU_OK);
    }
    CHECK(emu_runner_init(&r,m,10000000)==EMU_OK && emu_runner_cycles(&r,400)==EMU_OK);
    for(unsigned i=0;i<100;++i) {
        uint8_t value=(uint8_t)i;
        CHECK(emu_vera_access(&m->vera,3,EMU_WRITE,&value)==EMU_OK);
        CHECK(emu_snapshot_save(&r,&in,"audio.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,517)==EMU_OK && emu_snapshot_digest(&r,&in,expected)==EMU_OK);
        CHECK(emu_snapshot_load(&r,&in,"audio.state")==EMU_OK);
        CHECK(emu_runner_cycles(&r,517)==EMU_OK && emu_snapshot_digest(&r,&in,actual)==EMU_OK && !memcmp(expected,actual,32));
        CHECK(emu_snapshot_load(&r,&in,"audio.state")==EMU_OK && emu_runner_cycles(&r,1)==EMU_OK);
    }
    emu_runner_destroy(&r); emu_machine_destroy(m); free(m); CHECK(!remove("audio.state"));
}
int main(void)
{
    test("6502"); test("z80");
    test_faulted("6502"); test_faulted("z80");
    test_z80_history();
    test_audio_history("6502"); test_audio_history("z80");
    puts("PASS: both CPU mid-instruction snapshots, pending device transactions, deterministic continuation and corrupt-load retention");
    return 0;
}
