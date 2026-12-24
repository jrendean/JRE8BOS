#include "jre8emu/snapshot.h"
#include "jre8emu/state.h"
#include "jre8emu/file.h"
#include <stdlib.h>
#include <string.h>

/* Every persistent field is listed explicitly. Endian conversion belongs to
 * state.c; callbacks, file handles, pointers and struct padding never enter
 * this format. Increment its version when this field order changes. */
static void clock_state(emu_state_stream *s,emu_clock *o)
{
#define F(M) EMU_FIELD(emu_clock,M,8)
    static const emu_state_field f[]={F(next),F(whole),F(fraction),F(denominator),F(remainder)};
#undef F
    EMU_FIELDS(s,o,f);
}
static void uart_state(emu_state_stream *s,emu_uart *o)
{
#define F(M,W) EMU_FIELD(emu_uart,M,W)
#define B(M) EMU_BOOL(emu_uart,M)
    static const emu_state_field f[]={F(now,8),F(rx_earliest,8),F(timeout_deadline,8),F(clock_hz,8),F(dropped_tx,8),
        F(dll,1),F(dlm,1),F(ier,1),F(lcr,1),F(mcr,1),F(fcr,1),F(scr,1),F(modem,1),F(modem_delta,1),
        F(rx_head,1),F(rx_count,1),F(tx_head,1),F(tx_count,1),F(rx,1),F(rx_shift,1),F(input,1),F(tx,1),
        F(tx_shift,1),F(input_head,4),F(input_count,4),B(tx_busy),B(rx_busy),B(thre_irq),B(overrun),B(timeout),B(tx_loopback)};
#undef F
#undef B
    _Static_assert(sizeof(emu_uart_byte)==2,"UART byte serialization requires two byte fields");
    EMU_FIELDS(s,o,f); clock_state(s,&o->tx_clock); clock_state(s,&o->rx_clock);
}
static void gpio_state(emu_state_stream *s,emu_gpio *o)
{
#define F(M,W) EMU_FIELD(emu_gpio,M,W)
#define B(M) EMU_BOOL(emu_gpio,M)
    static const emu_state_field f[]={F(ppi,1),F(input,4),F(shift,4),F(input_head,4),F(input_count,4),F(bit,4),
        B(latch),B(clock),B(active),F(lcd_ddram,1),F(lcd_cgram,1),F(lcd_address,1),F(lcd_control,1),
        F(lcd_write,1),F(lcd_read,1),F(lcd_nibble,1),F(lcd_display,1),F(lcd_shift,1),F(lcd_function,1),
        B(lcd_four_bit),B(lcd_half),B(lcd_read_half),B(lcd_cgram_mode),F(now,8),F(lcd_busy,8)};
#undef F
#undef B
#define F(M,W) EMU_FIELD(emu_rtc,M,W)
#define B(M) EMU_BOOL(emu_rtc,M)
    static const emu_state_field rtc[]={F(now,8),F(trim_phase,8),F(fraction,8),F(regs,1),F(pointer,1),F(byte,1),
        F(bits,1),F(phase,1),F(ack_stage,1),F(read_latch,1),B(scl),B(sda),B(drive_low),B(addressed),
        B(reading),B(expect_pointer),B(ack),B(main_power),B(battery_power)};
#undef F
#undef B
    _Static_assert(sizeof(emu_ppi)==4,"PPI serialization requires four byte fields");
    EMU_FIELDS(s,o,f); EMU_FIELDS(s,&o->rtc,rtc);
}
static void vera_state(emu_state_stream *s,emu_vera *o)
{
#define F(M,W) EMU_FIELD(emu_vera,M,W)
#define B(M) EMU_BOOL(emu_vera,M)
    static const emu_state_field f[]={F(now,8),F(spi_deadline,8),F(raster_next,8),F(line_irq_at,8),F(frames,8),
        F(raster_line,2),F(composer_line,2),F(composer_previous,2),F(render_y,2),F(collision_frame,1),F(collisions,1),
        B(render_started),B(sprite_attrs_dirty),B(collision_armed),F(address,4),F(address_high,1),F(ctrl,1),
        F(regs,1),F(composer,1),F(vram,1),F(spi_ctrl,1),F(spi_received,1),F(spi_sending,1),B(spi_busy)};
#undef F
#undef B
#define F(M,W) EMU_FIELD(emu_audio,M,W)
    static const emu_state_field audio[]={F(next,8),F(phase,4),F(noise,2),F(lfsr,2),F(jump,2),F(fifo,1),
        F(control,1),F(rate,1),F(rate_phase,1),F(head,4),F(count,4),F(pcm_left,4),F(pcm_right,4),F(samples,8)};
#undef F
    EMU_FIELDS(s,o,f); EMU_FIELDS(s,&o->audio,audio); emu_sd_serialize(&o->card,s);
}
static void input_state(emu_state_stream *s,emu_host_input *o)
{
#define F(M,W) EMU_FIELD(emu_host_input,M,W)
    static const emu_state_field f[]={F(packets,4),F(head,4),F(count,4),EMU_BOOL(emu_host_input,held),
        EMU_BOOL(emu_host_input,caps),EMU_BOOL(emu_host_input,lost),F(mouse_buttons,1),F(snes,2),F(overflow,8)};
#undef F
    EMU_FIELDS(s,o,f);
    if(s->version==5) {
        static const emu_state_field native[]={EMU_BOOL(emu_host_input,firmware),EMU_BOOL(emu_host_input,transmitted)};
        EMU_FIELDS(s,o,native);
    }
}
static void write_status_state(emu_state_stream *s,emu_sd *card,unsigned version)
{
    static const emu_state_field f[]={EMU_FIELD(emu_sd,written_blocks,4)};
    if(version==1) return;
    EMU_FIELDS(s,card,f);
    if(version>=4) {
        static const emu_state_field erase[]={EMU_FIELD(emu_sd,erase_first,4),EMU_FIELD(emu_sd,erase_last,4),
            EMU_FIELD(emu_sd,erase_phase,1),EMU_FIELD(emu_sd,status2,1)};
        EMU_FIELDS(s,card,erase);
        if(s->reading && (card->erase_phase>2 ||
           (card->erase_phase && card->erase_first>=card->sectors) ||
           (card->erase_phase==2 && (card->erase_last<card->erase_first || card->erase_last>=card->sectors)) ||
           (!card->erase_phase && (card->erase_first || card->erase_last)))) s->failed=true;
    }
    if(s->reading && ((version==2 && !card->written_blocks) || card->written_blocks>card->sectors ||
       card->written_blocks>card->writes)) s->failed=true;
}
static void runner_state(emu_state_stream *s,emu_runner *o)
{
#define F(M,W) EMU_FIELD(emu_runner,M,W)
    static const emu_state_field f[]={F(cycles,8),EMU_BOOL(emu_runner,faulted),
        EMU_BOOL(emu_runner,inputs.irq),EMU_BOOL(emu_runner,inputs.nmi),EMU_BOOL(emu_runner,inputs.stall),
        EMU_BOOL(emu_runner,inputs.reset),F(last.bus.tick,8),F(last.bus.address,4),F(last.bus.space,4),
        F(last.bus.direction,4),F(last.bus.data,1),EMU_BOOL(emu_runner,last.active),EMU_BOOL(emu_runner,last.sync),F(last.signals,4)};
#undef F
    EMU_FIELDS(s,o,f); clock_state(s,&o->clock); emu_cpu_serialize(o->cpu,s);
}
static void machine_state(emu_state_stream *s,emu_machine *o)
{
#define F(M,W) EMU_FIELD(emu_machine,M,W)
    static const emu_state_field f[]={F(now,8),EMU_BOOL(emu_machine,mmu.rom_disabled),EMU_BOOL(emu_machine,mmu.bank_enabled),
        F(mmu.bank,1),EMU_BOOL(emu_machine,uart_irq_connected),EMU_BOOL(emu_machine,vera_irq_connected),F(ram,1),F(rom,1)};
#undef F
    EMU_FIELDS(s,o,f); uart_state(s,&o->uart); gpio_state(s,&o->gpio); vera_state(s,&o->vera);
    if(s->version==5) emu_adapter_serialize(&o->gpio.adapter,s);
}
static bool valid(const emu_runner *r,const emu_host_input *input)
{
    const emu_machine *m=r->machine; const emu_uart *u=&m->uart; const emu_gpio *g=&m->gpio;
    return m->mmu.bank<32 && r->last.bus.address<=0xffff && r->last.bus.space<=EMU_IO &&
        r->last.bus.direction<=EMU_WRITE && r->clock.denominator && r->clock.denominator<=1000000000 &&
        r->clock.fraction<r->clock.denominator && r->clock.remainder<r->clock.denominator &&
        r->clock.whole==1000000000/r->clock.denominator && r->clock.fraction==1000000000%r->clock.denominator &&
        (r->clock.next>m->now || (r->faulted && r->clock.next==m->now)) &&
        u->rx_head<16 && u->rx_count<=16 && u->tx_head<16 && u->tx_count<=16 &&
        u->input_head<EMU_UART_INPUT_CAPACITY && u->input_count<=EMU_UART_INPUT_CAPACITY &&
        (!u->tx_busy || (u->tx_clock.denominator && u->tx_clock.remainder<u->tx_clock.denominator)) &&
        (!u->rx_busy || (u->rx_clock.denominator && u->rx_clock.remainder<u->rx_clock.denominator)) &&
        g->input_head<16 && g->input_count<=15 && g->bit<=32 && (!g->active || g->bit<32) &&
        g->lcd_address<128 && g->lcd_shift<80 && g->rtc.bits<=8 && g->rtc.phase<=4 && g->rtc.ack_stage<=2 &&
        g->rtc.fraction>-1000000000 && g->rtc.fraction<1000000000 &&
        m->vera.address[0]<0x20000 && m->vera.address[1]<0x20000 && m->vera.raster_line<525 &&
        m->vera.audio.head<4096 && m->vera.audio.count<=4095 &&
        input->head<EMU_HOST_INPUT_CAPACITY && input->count<=EMU_HOST_INPUT_CAPACITY;
}
static void pipeline_state(emu_state_stream *s,emu_runner *r,emu_host_input *in)
{
    emu_audio_pipeline *p=&r->machine->vera.audio.pipe; emu_adapter *adapter=&r->machine->gpio.adapter;
#define F(M,W) EMU_FIELD(emu_audio_pipeline,M,W)
#define B(M) EMU_BOOL(emu_audio_pipeline,M)
    /* Format 6: 144 audio bytes, then native-backend flag and optional state. */
    static const emu_state_field fields[]={F(clock,8),F(now,8),F(attrs,1),F(attr,4),F(read_phase,4),F(noise_shift,2),F(read_noise,2),
        F(state,1),F(channel,1),F(byte,1),F(attr_read,1),F(work_index,1),B(work_write),
        F(accum_left,4),F(accum_right,4),F(left,4),F(right,4),F(pcm_state,1),F(pcm_read,1),F(rate_bit,1),
        F(pcm_sample_left,2),F(pcm_sample_right,2),F(scaled_left,4),F(scaled_right,4),F(dac_left,4),F(dac_right,4),
        B(trigger),F(attr_index,1),F(attr_value,1),F(write_value,1),B(attr_pending),B(write_pending),B(reset_pending)};
#undef F
#undef B
    static const emu_state_field enabled[]={EMU_BOOL(emu_adapter,enabled)};
    static const emu_state_field input[]={EMU_BOOL(emu_host_input,firmware),EMU_BOOL(emu_host_input,transmitted)};
    if(s->version<6) return;
    EMU_FIELDS(s,p,fields); EMU_FIELDS(s,adapter,enabled);
    if(adapter->enabled) { emu_adapter_serialize(adapter,s); EMU_FIELDS(s,in,input); }
    if(s->reading && (p->state>2 || p->channel>15 || p->byte>5 || p->work_index>15 || p->pcm_state>5 ||
       p->rate_bit>1 || p->read_phase>0x1ffff || p->read_noise>1023 || p->noise_shift>1023 || p->attr_index>63 ||
       p->clock<=p->now || p->clock-p->now>40 || p->now!=r->machine->vera.now ||
       r->machine->vera.audio.next<=p->now || r->machine->vera.audio.next-p->now>20520 ||
       p->accum_left< -4194304 || p->accum_left>4194303 || p->accum_right< -4194304 || p->accum_right>4194303 ||
       p->left< -4194304 || p->left>4194303 || p->right< -4194304 || p->right>4194303 ||
       p->scaled_left< -4194304 || p->scaled_left>4194303 || p->scaled_right< -4194304 || p->scaled_right>4194303 ||
       p->dac_left< -8388608 || p->dac_left>8388607 || p->dac_right< -8388608 || p->dac_right>8388607)) s->failed=true;
    if(s->reading) for(unsigned i=0;i<16;++i)
        if(r->machine->vera.audio.phase[i]>0x1ffff || r->machine->vera.audio.noise[i]>1023) s->failed=true;
}
static emu_result identity(emu_runner *r,uint8_t rom[32])
{
    emu_sha256 hash; uint8_t actual[32]; emu_result result;
    emu_sha256_init(&hash); emu_sha256_update(&hash,r->machine->rom,EMU_ROM_SIZE); emu_sha256_finish(&hash,rom);
    if(r->machine->vera.card.image) {
        result=emu_sha256_file(r->machine->vera.card.image,actual); if(result!=EMU_OK) return result;
        if(memcmp(actual,r->machine->vera.card.base_digest,32)) return EMU_INVALID;
    }
    return EMU_OK;
}
static void vera_bus_state(emu_state_stream *s,emu_vera *v)
{
    static const emu_state_field fields[]={EMU_FIELD(emu_vera_bus,address,4),EMU_FIELD(emu_vera_bus,fetch_address,4),
        EMU_FIELD(emu_vera_bus,delay,1),EMU_FIELD(emu_vera_bus,port,1),EMU_FIELD(emu_vera_bus,value,1),
        EMU_FIELD(emu_vera_bus,latch,1),EMU_FIELD(emu_vera_bus,cache,1),EMU_BOOL(emu_vera_bus,write)};
    EMU_FIELDS(s,&v->bus,fields);
    if(s->reading && (v->bus.address>=0x20000 || v->bus.fetch_address>=0x20000 || v->bus.delay>4 || v->bus.port>1)) s->failed=true;
    if(s->version>=9) {
        static const emu_state_field registers[]={EMU_FIELD(emu_sd,csd_flags,1),EMU_BOOL(emu_sd,program_csd)};
        EMU_FIELDS(s,&v->card,registers);
        if(s->reading && ((v->card.csd_flags&3) || (!v->card.sdsc && (v->card.csd_flags&0x8c)) ||
           (v->card.program_csd && (!v->card.write_pending || v->card.multi_write || v->card.write_count>18)))) s->failed=true;
    }
}
static void vera_r48_state(emu_state_stream *s,emu_vera *v)
{
    if(s->version<10) {
        if(s->reading) {
            v->profile=EMU_VERA_REV4;v->audio.r48=false;v->fx_read=0;
            emu_fx_init(&v->fx);memset(&v->fx_pending,0,sizeof v->fx_pending);
            memset(v->palette,0,sizeof v->palette);memset(v->sprite_attrs,0,sizeof v->sprite_attrs);
        }
        return;
    }
    static const emu_state_field fields[]={EMU_FIELD(emu_vera,profile,1),EMU_FIELD(emu_vera,fx_read,1),
        EMU_FIELD(emu_vera,palette,1),EMU_FIELD(emu_vera,sprite_attrs,1)};
    static const emu_state_field inputs[]={EMU_FIELD(emu_fx_inputs,reg,1),EMU_FIELD(emu_fx_inputs,dcsel,1),
        EMU_FIELD(emu_fx_inputs,addrsel,1),EMU_FIELD(emu_fx_inputs,value,1),EMU_FIELD(emu_fx_inputs,vram,1),
        EMU_BOOL(emu_fx_inputs,read),EMU_BOOL(emu_fx_inputs,write),EMU_BOOL(emu_fx_inputs,reset)};
    EMU_FIELDS(s,v,fields);emu_fx_state(&v->fx,s);EMU_FIELDS(s,&v->fx_pending,inputs);
    if(!s->reading) return;
    v->audio.r48=v->profile!=EMU_VERA_REV4;
    if(v->profile>EMU_VERA_R48_Z80 || v->fx_pending.reg>31 || v->fx_pending.dcsel>63 || v->fx_pending.addrsel>1 ||
       v->fx_pending.reset || (v->fx_pending.read && v->fx_pending.write) ||
       (v->ctrl&~(v->profile!=EMU_VERA_REV4?127u:3u))) s->failed=true;
    if(v->profile!=EMU_VERA_REV4) {
        for(unsigned i=0;i<2;++i) if(v->address[i]!=v->fx.address[i] ||
            v->address_high[i]!=(v->fx.flags[i]|(v->fx.address[i]>>16)) || v->bus.cache[i]!=v->fx.data[i]) s->failed=true;
        for(unsigned i=1;i<512;i+=2) if(v->palette[i]>15) s->failed=true;
        emu_audio_pipeline *p=&v->audio.pipe;
        if(p->noise_shift>63 || p->read_noise>63 || p->accum_left< -32768 || p->accum_left>32767 ||
           p->accum_right< -32768 || p->accum_right>32767 || p->left< -32768 || p->left>32767 ||
           p->right< -32768 || p->right>32767 || p->scaled_left< -2097152 || p->scaled_left>2097151 ||
           p->scaled_right< -2097152 || p->scaled_right>2097151) s->failed=true;
        for(unsigned i=0;i<16;++i) if(v->audio.noise[i]>63) s->failed=true;
    }
}
emu_result emu_snapshot_save(emu_runner *r,emu_host_input *input,const char *path)
{
    emu_state_stream s={0}; emu_host_input empty={0}; char *temporary;
    uint8_t header[44]={'J','8','S','T','A','T','E',10},digest[32]; emu_result result;
    if(!r->cpu || r->scheduler.count!=1 || r->int_ack) return EMU_UNIMPLEMENTED;
    if(input && input->firmware!=r->machine->gpio.adapter.enabled) return EMU_INVALID;
    if(r->machine->vera.card.image && emu_file_same(r->machine->vera.card.image,path)) return EMU_INVALID;
    result=identity(r,header+12); if(result!=EMU_OK) return result;
    header[8]=(uint8_t)r->machine->board->id;
    empty.firmware=r->machine->gpio.adapter.enabled;
    s.version=header[7];
    result=emu_file_begin(path,&s.file,&temporary); if(result!=EMU_OK) return result;
    emu_sha256_init(&s.hash); emu_state_bytes(&s,header,sizeof header);
    runner_state(&s,r); machine_state(&s,r->machine); input_state(&s,input?input:&empty);
    write_status_state(&s,&r->machine->vera.card,header[7]);
    pipeline_state(&s,r,input?input:&empty);
    emu_scanout_state(&r->machine->vera.scanout,&s);
    vera_bus_state(&s,&r->machine->vera);
    vera_r48_state(&s,&r->machine->vera);
    emu_sha256_finish(&s.hash,digest);
    if(!s.failed && fwrite(digest,1,32,s.file)!=32) s.failed=true;
    return emu_file_finish(s.file,temporary,path,!s.failed);
}
emu_result emu_snapshot_digest(emu_runner *r,emu_host_input *input,uint8_t digest[32])
{
    emu_state_stream s={0}; emu_host_input empty={0};
    uint8_t header[44]={'J','8','S','T','A','T','E',10}; emu_result result;
    if(!r->cpu || r->scheduler.count!=1 || r->int_ack) return EMU_UNIMPLEMENTED;
    if(input && input->firmware!=r->machine->gpio.adapter.enabled) return EMU_INVALID;
    result=identity(r,header+12); if(result!=EMU_OK) return result;
    header[8]=(uint8_t)r->machine->board->id;
    empty.firmware=r->machine->gpio.adapter.enabled;
    s.version=header[7];
    emu_sha256_init(&s.hash); emu_state_bytes(&s,header,sizeof header);
    runner_state(&s,r); machine_state(&s,r->machine); input_state(&s,input?input:&empty);
    write_status_state(&s,&r->machine->vera.card,header[7]);
    pipeline_state(&s,r,input?input:&empty);
    emu_scanout_state(&r->machine->vera.scanout,&s);
    vera_bus_state(&s,&r->machine->vera);
    vera_r48_state(&s,&r->machine->vera);
    emu_sha256_finish(&s.hash,digest); return s.failed?EMU_IO_ERROR:EMU_OK;
}
emu_result emu_snapshot_load(emu_runner *r,emu_host_input *input,const char *path)
{
    emu_state_stream s={0}; emu_host_input host={0}; emu_machine *draft;
    emu_runner candidate; uint8_t header[44],expected[32],actual[32],rom[32];
    emu_result result=EMU_INVALID; bool initialized=false;
    emu_trace_fn trace=r->trace; void *trace_context=r->trace_context;
    if(!r->cpu || r->scheduler.count!=1 || r->int_ack) return EMU_UNIMPLEMENTED;
    if(identity(r,rom)!=EMU_OK) return EMU_INVALID;
    s.file=fopen(path,"rb"); if(!s.file) return EMU_IO_ERROR;
    draft=malloc(sizeof *draft); if(!draft) { fclose(s.file); return EMU_IO_ERROR; }
    emu_machine_init(draft,r->machine->board);
    draft->vera.card.image=r->machine->vera.card.image; draft->vera.card.sectors=r->machine->vera.card.sectors;
    memcpy(draft->vera.card.base_digest,r->machine->vera.card.base_digest,32);
    s.reading=true; emu_sha256_init(&s.hash); emu_state_bytes(&s,header,sizeof header);
    if(s.failed || memcmp(header,"J8STATE",7) || header[7]<1 || header[7]>10 ||
       header[8]!=r->machine->board->id ||
       header[9] || header[10] || header[11] || memcmp(rom,header+12,32)) goto done;
    if(emu_runner_init(&candidate,draft,10000000)!=EMU_OK) { result=EMU_IO_ERROR; goto done; }
    s.version=header[7];
    initialized=true; runner_state(&s,&candidate); machine_state(&s,draft); input_state(&s,&host);
    write_status_state(&s,&draft->vera.card,header[7]);
    pipeline_state(&s,&candidate,&host);
    if(header[7]>=7) {
        emu_scanout_state(&draft->vera.scanout,&s);
        if(draft->vera.scanout.clock<=draft->vera.now || draft->vera.scanout.clock-draft->vera.now>40) s.failed=true;
    }
    if(header[7]>=8) vera_bus_state(&s,&draft->vera);
    vera_r48_state(&s,&draft->vera);
    emu_sha256_finish(&s.hash,actual);
    if(s.failed || fread(expected,1,32,s.file)!=32 || memcmp(expected,actual,32) ||
       fgetc(s.file)!=EOF || ferror(s.file) || !valid(&candidate,&host)) goto done;
    emu_sha256_init(&s.hash); emu_sha256_update(&s.hash,draft->rom,EMU_ROM_SIZE); emu_sha256_finish(&s.hash,actual);
    if(memcmp(actual,rom,32)) goto done;
    if(host.firmware!=draft->gpio.adapter.enabled) goto done;
    if(draft->gpio.adapter.enabled && (!r->machine->gpio.adapter.enabled ||
       memcmp(draft->gpio.adapter.avr.flash,r->machine->gpio.adapter.avr.flash,8192))) goto done;
    if(header[7]<6 && emu_audio_legacy(&draft->vera.audio,draft->vera.now,draft->vera.vram+0x1f9c0)!=EMU_OK) goto done;
    if(header[7]<7) {
        emu_vera *v=&draft->vera;
        if(v->raster_next<=v->now || v->raster_next-v->now>32000) goto done;
        emu_scanout_init(v);
        v->scanout.clock=v->raster_next-((v->raster_next-v->now-1)/40)*40;
        v->scanout.x=(uint16_t)(799-(v->raster_next-v->scanout.clock)/40);
        v->scanout.vertical=v->render_started; v->scanout.scaled_y=v->render_y;
    }
    if(header[7]<8) for(unsigned i=0;i<2;++i) draft->vera.bus.cache[i]=draft->vera.vram[draft->vera.address[i]];
    if(fclose(s.file)) { s.file=NULL; result=EMU_IO_ERROR; goto done; } s.file=NULL;
    draft->uart.output=r->machine->uart.output; draft->uart.output_context=r->machine->uart.output_context;
    draft->vera.audio.output=r->machine->vera.audio.output;
    draft->vera.audio.output_context=r->machine->vera.audio.output_context;
    emu_sd_overlay_discard(&r->machine->vera.card); emu_cpu_destroy(r->cpu);
    *r->machine=*draft; candidate.machine=r->machine; *r=candidate;
    if(r->machine->gpio.adapter.enabled) emu_adapter_bind(&r->machine->gpio.adapter);
    r->trace=trace; r->trace_context=trace_context; r->scheduler.now=r->machine->now;
    r->scheduler.events[r->cpu_event].deadline=r->clock.next;
    r->scheduler.events[r->cpu_event].context=r;
    if(input) *input=host;
    draft->vera.card.overlay=NULL; initialized=false; result=EMU_OK;
done:
    if(s.file && fclose(s.file)) result=EMU_IO_ERROR;
    if(initialized) emu_runner_destroy(&candidate);
    draft->vera.card.image=NULL; emu_machine_destroy(draft); free(draft); return result;
}
