#include "jre8emu/runner.h"
#include "jre8emu/rom.h"
#include "jre8emu/snapshot.h"
#include "jre8emu/debug.h"
#include "jre8emu/replay.h"
#include "jre8emu/file.h"
#include "jre8emu/hash.h"
#include "jre8emu/video.h"
#include "build_identity.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    puts("Usage: jre8emu --machine 6502|z80\n"
         "       jre8emu --machine 6502|z80 --rom FILE --cpu-hz HZ --cycles N [--trace CSV]\n"
         "Clock frequency must be explicit (1..1000000000 Hz).\n"
         "Serial: --uart-hz HZ --serial-in FILE --serial-start-ms MS --serial-out FILE\n"
         "Storage: --sd-image FILE (read-only base), --sd-mode sdhc|sdsc\n"
         "Video: --vera-profile r48.156.1|r48.156.1-z80|rev4 (board default; snapshot restores its profile)\n"
         "         --sd-overlay-in FILE --sd-overlay-out FILE (omit output to discard writes)\n"
         "State: --snapshot-in FILE --snapshot-out FILE --replay FILE\n"
         "Input: --adapter-firmware FILE (ATtiny861A raw flash; optional)\n"
         "RTC: --rtc present|absent (default absent on 6502, present on z80)\n"
         "Debug: --debug-script FILE (regs, peek, break, watch, run, step, clear)\n"
         "Evidence: --digest-out FILE (new manifest: identities, final state/frame, run audio)\n"
         "CPU runs stop on unimplemented/unmapped devices. Clocks/timing remain unverified.");
}

static bool number(const char *text, uint64_t *value)
{
    uint64_t n = 0;
    if (!*text) return false;
    while (*text) {
        unsigned digit;
        if (*text < '0' || *text > '9') return false;
        digit = (unsigned)(*text++ - '0');
        if (n > (UINT64_MAX - digit) / 10) return false;
        n = n * 10 + digit;
    }
    *value = n;
    return n != 0;
}

static void serial_output(void *context, emu_tick tick, uint8_t data)
{
    FILE *file = context;
    (void)tick;
    fputc(data, file);
}
typedef struct { emu_sha256 hash; uint64_t frames; } audio_digest;
static void digest_audio(void *context,int16_t left,int16_t right)
{
    audio_digest *capture=context; uint16_t l=(uint16_t)left,r=(uint16_t)right;
    uint8_t bytes[4]={(uint8_t)l,(uint8_t)(l>>8),(uint8_t)r,(uint8_t)(r>>8)};
    emu_sha256_update(&capture->hash,bytes,sizeof bytes); ++capture->frames;
}
static void print_digest(FILE *file,const char *key,const uint8_t digest[32])
{
    unsigned i; fprintf(file,"%s=",key);
    for(i=0;i<32;++i) fprintf(file,"%02x",(unsigned)digest[i]);
    fputc('\n',file);
}
static emu_result write_manifest(const char *path,emu_runner *runner,emu_host_input *input,audio_digest *audio,emu_result run_result)
{
    uint8_t state[32],rom[32],frame[32],sound[32]; emu_sha256 hash;
    uint32_t *pixels; size_t i; FILE *file; bool failed;
    emu_result result=emu_snapshot_digest(runner,input,state); if(result!=EMU_OK) return result;
    pixels=malloc(EMU_VIDEO_WIDTH*EMU_VIDEO_HEIGHT*sizeof *pixels); if(!pixels) return EMU_IO_ERROR;
    emu_vera_render(&runner->machine->vera,pixels); emu_sha256_init(&hash);
    for(i=0;i<EMU_VIDEO_WIDTH*EMU_VIDEO_HEIGHT;++i) {
        uint8_t rgb[3]={(uint8_t)(pixels[i]>>16),(uint8_t)(pixels[i]>>8),(uint8_t)pixels[i]};
        emu_sha256_update(&hash,rgb,sizeof rgb);
    }
    free(pixels); emu_sha256_finish(&hash,frame); emu_sha256_finish(&audio->hash,sound);
    emu_sha256_init(&hash); emu_sha256_update(&hash,runner->machine->rom,EMU_ROM_SIZE); emu_sha256_finish(&hash,rom);
    file=fopen(path,"wx"); if(!file) return EMU_IO_ERROR;
    fprintf(file,"format=J8RUN1\nversion=%s\nsource_revision=%s\nsource_dirty=%s\nmachine=%s\n"
        "cpu_hz=%" PRIu64 "\ncycles=%" PRIu64 "\nvirtual_ns=%" PRIu64 "\nresult=%s\nfaulted=%u\n",
        EMU_BUILD_VERSION,EMU_SOURCE_REVISION,EMU_SOURCE_DIRTY,runner->machine->board->name,
        runner->clock.denominator,runner->cycles,runner->machine->now,emu_result_name(run_result),(unsigned)runner->faulted);
    print_digest(file,"rom_sha256",rom);
    fprintf(file,"vera_profile=%s\n",emu_vera_profile_name(runner->machine->vera.profile));
    fprintf(file,"rtc_present=%u\n",(unsigned)runner->machine->gpio.rtc.main_power);
    if(runner->machine->gpio.adapter.enabled) {
        uint8_t flash[32]; emu_sha256_init(&hash);
        emu_sha256_update(&hash,runner->machine->gpio.adapter.avr.flash,8192); emu_sha256_finish(&hash,flash);
        fputs("input_adapter=firmware\nadapter_hz=8000000\n",file); print_digest(file,"adapter_flash_sha256",flash);
    } else fputs("input_adapter=packet\n",file);
    if(runner->machine->vera.card.image) print_digest(file,"sd_base_sha256",runner->machine->vera.card.base_digest);
    else fputs("sd_base_sha256=none\n",file);
    print_digest(file,"state_sha256",state); print_digest(file,"frame_rgb8_sha256",frame); print_digest(file,"audio_s16le_sha256",sound);
    fprintf(file,"frame_width=%u\nframe_height=%u\naudio_frames=%" PRIu64 "\n",
        EMU_VIDEO_WIDTH,EMU_VIDEO_HEIGHT,audio->frames);
    failed=ferror(file)!=0; if(fclose(file)) failed=true;
    if(failed) { remove(path); return EMU_IO_ERROR; } return EMU_OK;
}

static emu_result serial_input(emu_uart *uart, const char *path, emu_tick start)
{
    uint8_t bytes[EMU_UART_INPUT_CAPACITY];
    size_t count;
    int extra;
    bool failed;
    FILE *file = fopen(path,"rb");
    if (!file) return EMU_IO_ERROR;
    count = fread(bytes,1,sizeof bytes,file);
    extra = fgetc(file); failed = ferror(file) != 0;
    if (fclose(file) != 0 || failed) return EMU_IO_ERROR;
    if (extra != EOF) return EMU_INVALID;
    return emu_uart_queue_input(uart,bytes,(unsigned)count,start);
}

static void free_machine(emu_machine *machine)
{
    emu_machine_destroy(machine); free(machine);
}

/* Sidecars replace existing files atomically. Keep that policy from replacing
 * a ROM, base image, command file or capture supplied to this invocation. */
static bool safe_output(const char *path,const char *const *inputs,size_t count)
{
    size_t i;
    if(!path) return true;
    for(i=0;i<count;++i) if(inputs[i]) {
        FILE *source; bool same;
        if(!strcmp(path,inputs[i])) return false;
        source=fopen(inputs[i],"rb");
        if(!source) continue;
        same=emu_file_same(source,path);
        if(fclose(source) || same) return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    const emu_board *board;
    const char *name = NULL, *rom = NULL, *trace_path = NULL;
    const char *serial_in = NULL, *serial_out = NULL;
    const char *sd_image = NULL;
    const char *overlay_in=NULL,*overlay_out=NULL,*sd_mode=NULL;
    const char *snapshot_in=NULL,*snapshot_out=NULL,*debug_path=NULL,*replay_path=NULL;
    const char *digest_out=NULL,*firmware=NULL,*vera_profile=NULL,*rtc=NULL;
    audio_digest audio;
    emu_host_input input={0};
    uint64_t hz = 0, cycles = 0;
    uint64_t uart_hz = 0, serial_ms = 0;
    emu_machine *machine;
    emu_runner runner;
    emu_result result;
    emu_cpu_state state;
    FILE *trace = NULL;
    FILE *serial = NULL;
    int i, exit_code = 0;
    if (argc == 2 && strcmp(argv[1], "--help") == 0) { usage(); return 0; }
    for (i = 1; i < argc; i += 2) {
        if (i + 1 == argc) { usage(); return 2; }
        if (strcmp(argv[i], "--machine") == 0 && !name) name = argv[i+1];
        else if (strcmp(argv[i], "--rom") == 0 && !rom) rom = argv[i+1];
        else if (strcmp(argv[i], "--trace") == 0 && !trace_path) trace_path = argv[i+1];
        else if (strcmp(argv[i], "--serial-in") == 0 && !serial_in) serial_in = argv[i+1];
        else if (strcmp(argv[i], "--serial-out") == 0 && !serial_out) serial_out = argv[i+1];
        else if (strcmp(argv[i], "--sd-image") == 0 && !sd_image) sd_image = argv[i+1];
        else if (strcmp(argv[i], "--sd-overlay-in") == 0 && !overlay_in) overlay_in=argv[i+1];
        else if (strcmp(argv[i], "--sd-overlay-out") == 0 && !overlay_out) overlay_out=argv[i+1];
        else if (strcmp(argv[i], "--sd-mode") == 0 && !sd_mode) sd_mode=argv[i+1];
        else if (strcmp(argv[i], "--snapshot-in") == 0 && !snapshot_in) snapshot_in=argv[i+1];
        else if (strcmp(argv[i], "--snapshot-out") == 0 && !snapshot_out) snapshot_out=argv[i+1];
        else if (strcmp(argv[i], "--debug-script") == 0 && !debug_path) debug_path=argv[i+1];
        else if (strcmp(argv[i], "--replay") == 0 && !replay_path) replay_path=argv[i+1];
        else if (strcmp(argv[i], "--digest-out") == 0 && !digest_out) digest_out=argv[i+1];
        else if (strcmp(argv[i], "--adapter-firmware") == 0 && !firmware) firmware=argv[i+1];
        else if (strcmp(argv[i], "--vera-profile") == 0 && !vera_profile) vera_profile=argv[i+1];
        else if (strcmp(argv[i], "--rtc") == 0 && !rtc) rtc=argv[i+1];
        else if (strcmp(argv[i], "--uart-hz") == 0 && !uart_hz) {
            if (!number(argv[i+1], &uart_hz) || uart_hz > EMU_TICKS_PER_SECOND) { usage(); return 2; }
        } else if (strcmp(argv[i], "--serial-start-ms") == 0 && !serial_ms) {
            if (!number(argv[i+1], &serial_ms) || serial_ms > UINT64_MAX/1000000) { usage(); return 2; }
        }
        else if (strcmp(argv[i], "--cpu-hz") == 0 && !hz) {
            if (!number(argv[i+1], &hz)) { usage(); return 2; }
        } else if (strcmp(argv[i], "--cycles") == 0 && !cycles) {
            if (!number(argv[i+1], &cycles)) { usage(); return 2; }
        } else { usage(); return 2; }
    }
    if (!name || !(board = emu_board_find(name)) ||
        (rom && (!hz || (!cycles && !debug_path) || hz > EMU_TICKS_PER_SECOND)) ||
        (!rom && (hz || cycles || trace_path || serial_in || serial_out || uart_hz || serial_ms || sd_image)) ||
        (serial_ms && !serial_in) || ((overlay_in || overlay_out || sd_mode) && !sd_image) ||
        ((snapshot_in || snapshot_out || debug_path || replay_path || digest_out || firmware) && !rom) || (replay_path && (debug_path || serial_in)) ||
        (snapshot_in && overlay_in) ||
        (sd_mode && strcmp(sd_mode,"sdsc") && strcmp(sd_mode,"sdhc")) ||
        (vera_profile && strcmp(vera_profile,"rev4") && strcmp(vera_profile,"r48.156.1") && strcmp(vera_profile,"r48.156.1-z80")) ||
        (rtc && strcmp(rtc,"present") && strcmp(rtc,"absent"))) { usage(); return 2; }
    if (rom && trace_path && strcmp(rom, trace_path) == 0) {
        fputs("ROM and trace paths must differ.\n", stderr); return 2;
    }
    {
        const char *protected_inputs[]={rom,sd_image,serial_in,replay_path,debug_path,serial_out,trace_path,firmware};
        const char *overlay_inputs[]={snapshot_in,snapshot_out};
        const char *snapshot_inputs[]={overlay_in,overlay_out};
        const char *manifest_inputs[]={snapshot_in,snapshot_out,overlay_in,overlay_out};
        if(!safe_output(overlay_out,protected_inputs,sizeof protected_inputs/sizeof *protected_inputs) ||
           !safe_output(snapshot_out,protected_inputs,sizeof protected_inputs/sizeof *protected_inputs) ||
           !safe_output(overlay_out,overlay_inputs,2) || !safe_output(snapshot_out,snapshot_inputs,2) ||
           !safe_output(digest_out,protected_inputs,sizeof protected_inputs/sizeof *protected_inputs) ||
           !safe_output(digest_out,manifest_inputs,4)) {
            fputs("Sidecar outputs must differ from other inputs and outputs.\n",stderr); return 2;
        }
    }
    machine = malloc(sizeof *machine);
    if (!machine) return 1;
    emu_machine_init(machine, board);
    {
        uint8_t profile=board->id==EMU_Z80?EMU_VERA_R48_Z80:EMU_VERA_R48;
        if(vera_profile) profile=!strcmp(vera_profile,"rev4")?EMU_VERA_REV4:!strcmp(vera_profile,"r48.156.1")?EMU_VERA_R48:EMU_VERA_R48_Z80;
        (void)emu_vera_set_profile(&machine->vera,profile);
    }
    if(rtc?!strcmp(rtc,"absent"):board->id==EMU_6502) emu_rtc_power(&machine->gpio.rtc,false,false);
    if(firmware) {
        result=emu_adapter_load(&machine->gpio.adapter,firmware,0);
        if(result!=EMU_OK) { fprintf(stderr,"Adapter firmware load failed: %s\n",emu_result_name(result)); free_machine(machine); return 1; }
        input.firmware=true;
    }
    if (uart_hz) machine->uart.clock_hz = uart_hz;
    printf("JRE8BOS emulator: %s / %s\nDecoder: %s\nMMU: %s\n",
           board->name, board->cpu, board->decoder_source, board->mmu_source);
    if (!rom) {
        puts("W65C02S/Z80 adapters, functional decode/MMU, scheduler and trace runner available.\n"
             "Timed UART, VERA VRAM/SPI/SD, GPIO and basic RTC/LCD/input transport available.\n"
             "Windows desktop, snapshot video and sample-level PSG/PCM are available.\n"
             "VGA VSYNC/raster/collision status runs headlessly; physical CPU IRQ wires stay disconnected.\n"
             "Optional ATtiny firmware executes with digital PS/2/SNES devices. FPGA/electrical timing remains unverified.");
        free_machine(machine); return 0;
    }
    result = emu_rom_load(machine, rom);
    if (result != EMU_OK) {
        fprintf(stderr, "ROM load failed (%s): expected exactly 32768 bytes: %s\n",
                emu_result_name(result), rom);
        free_machine(machine); return 1;
    }
    if (sd_image) {
        result=emu_sd_open(&machine->vera.card,sd_image);
        if(result!=EMU_OK) {
            if(result==EMU_IO_ERROR)
                fprintf(stderr,"Cannot open SD image '%s': %s. Paths are relative to the current working directory.\n",
                        sd_image,strerror(errno));
            else
                fprintf(stderr,"SD image load failed for '%s': %s (expected 512-byte sectors, 512 bytes to 32 MiB).\n",
                        sd_image,emu_result_name(result));
            free_machine(machine); return 1;
        }
    }
    if(sd_mode) machine->vera.card.sdsc=!strcmp(sd_mode,"sdsc");
    if(overlay_in && emu_sd_overlay_load(&machine->vera.card,overlay_in)!=EMU_OK) {
        fputs("Cannot load SD overlay: invalid file, base identity or checksum.\n",stderr);
        free_machine(machine); return 1;
    }
    result = emu_runner_init(&runner, machine, hz);
    if (result != EMU_OK) {
        fprintf(stderr, "CPU setup failed: %s\n", emu_result_name(result));
        free_machine(machine); return 1;
    }
    if(snapshot_in && emu_snapshot_load(&runner,&input,snapshot_in)!=EMU_OK) {
        fputs("Snapshot load failed: check board, ROM, base SD and checksum.\n",stderr);
        emu_runner_destroy(&runner); free_machine(machine); return 1;
    }
    if(digest_out) {
        emu_sha256_init(&audio.hash); audio.frames=0;
        machine->vera.audio.output=digest_audio; machine->vera.audio.output_context=&audio;
    }
    if (trace_path) {
        /* Exclusive creation protects inputs even through path aliases/links. */
        trace = fopen(trace_path, "wx");
        if (!trace) {
            fprintf(stderr, "Cannot create trace (must be a new file): %s\n", trace_path);
            emu_runner_destroy(&runner); free_machine(machine); return 1;
        }
        emu_trace_csv_header(trace);
        runner.trace = emu_trace_csv; runner.trace_context = trace;
    }
    if (serial_out) {
        serial = fopen(serial_out,"wbx");
        if (!serial) {
            fprintf(stderr,"Cannot create serial capture (must be new): %s\n",serial_out);
            if (trace) fclose(trace);
            emu_runner_destroy(&runner); free_machine(machine); return 1;
        }
    }
    machine->uart.output = serial_output;
    machine->uart.output_context = serial ? serial : stdout;
    if (serial_in) {
        result = serial_input(&machine->uart, serial_in,
            (serial_ms ? serial_ms : 1000) * UINT64_C(1000000));
        if (result != EMU_OK) {
            fprintf(stderr,"Serial input failed: %s (maximum 4096 bytes)\n",emu_result_name(result));
            if (trace) fclose(trace);
            if (serial) fclose(serial);
            emu_runner_destroy(&runner); free_machine(machine); return 1;
        }
    }
    printf("ROM: %s; configured CPU: %" PRIu64 " Hz (hardware clock unverified)\n", rom, runner.clock.denominator);
    printf("Configured UART reference: %" PRIu64 " Hz (installed oscillator unverified)\n",machine->uart.clock_hz);
    result=EMU_OK;
    if(result==EMU_OK && replay_path) {
        emu_replay replay; emu_replay_init(&replay);
        result=emu_replay_load(&replay,replay_path);
        if(result==EMU_OK) result=emu_replay_run(&replay,&runner,&input,cycles);
        emu_replay_free(&replay);
    } else if(result==EMU_OK && debug_path) {
        FILE *commands=fopen(debug_path,"r"); emu_debug debug;
        if(!commands) result=EMU_IO_ERROR;
        else { emu_debug_init(&debug,&runner); result=emu_debug_script(&debug,commands,stdout); if(fclose(commands)) result=EMU_IO_ERROR; }
    } else if(result==EMU_OK) result=emu_runner_cycles(&runner,cycles);
    state = emu_cpu_inspect(runner.cpu);
    printf("Cycles: %" PRIu64 "; virtual ns: %" PRIu64 "; PC: %04X; A: %02X; SP: %04X; %s\n",
           runner.cycles, machine->now, (unsigned)state.pc, (unsigned)state.a,
           (unsigned)state.sp, emu_result_name(result));
    if (result != EMU_OK) {
        fprintf(stderr, "Stopped at %04" PRIX32 " (%s): %s\n", runner.last.bus.address,
                runner.last.bus.direction == EMU_READ ? "read" : "write", emu_result_name(result));
        exit_code = 1;
    }
    if(sd_image) printf("SD commands: %" PRIu64 "; sectors read: %" PRIu64 "; written (overlay): %" PRIu64 "\n",
        machine->vera.card.commands,machine->vera.card.reads,machine->vera.card.writes);
    if (trace) {
        bool failed = ferror(trace) != 0;
        if (fclose(trace) != 0 || failed) {
            fputs("Trace write failed.\n", stderr); exit_code = 1;
        }
    }
    if (serial) {
        bool failed = ferror(serial) != 0;
        if (fclose(serial) != 0 || failed) { fputs("Serial capture write failed.\n",stderr); exit_code=1; }
    } else if (fflush(stdout) != 0 || ferror(stdout)) exit_code=1;
    {
        /* Captures now exist: recheck aliases such as a/../capture which
         * could not be compared by file identity before their creation. */
        const char *outputs[]={serial_out,trace_path,overlay_out};
        if(overlay_out && (!safe_output(overlay_out,outputs,2) ||
            emu_sd_overlay_save(&machine->vera.card,overlay_out)!=EMU_OK)) {
            fputs("Cannot save SD overlay; base image and previous overlay preserved.\n",stderr); exit_code=1;
        }
        if(snapshot_out && (!safe_output(snapshot_out,outputs,3) ||
            emu_snapshot_save(&runner,&input,snapshot_out)!=EMU_OK)) {
            fputs("Snapshot save failed; previous snapshot preserved.\n",stderr); exit_code=1;
        }
    }
    if(digest_out && write_manifest(digest_out,&runner,&input,&audio,result)!=EMU_OK) {
        fputs("Run manifest could not be written to a new file.\n",stderr); exit_code=1;
    }
    emu_runner_destroy(&runner);
    free_machine(machine);
    return exit_code;
}
