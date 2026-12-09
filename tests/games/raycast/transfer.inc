static unsigned native_writes;
static void native_trace(void* context,const emu_cpu_cycle* c,emu_result result) {
    (void)context;CHECK(result==EMU_OK);
    if(c->active && c->bus.direction==EMU_WRITE &&
       ((machine->board->id==EMU_6502 && c->bus.space==EMU_MEMORY && (c->bus.address==0xfe63 || c->bus.address==0xfe64)) ||
        (machine->board->id==EMU_Z80 && c->bus.space==EMU_IO && ((c->bus.address&255)==0x63 || (c->bus.address&255)==0x64)))) ++native_writes;
}
static int transfer_probe(char** argv) {
    FILE* file;unsigned done,i;long size;uint32_t at;uint8_t expected;
    unsigned sweep=!strcmp(argv[1],"sweep");
    unsigned half=!strcmp(argv[1],"half-columns");
    unsigned columns=!strcmp(argv[1],"columns") || half;
    machine=malloc(sizeof *machine);CHECK(machine);emu_machine_init(machine,emu_board_find(argv[2]));
    machine->mmu.rom_disabled=true;memset(machine->vera.vram,0xA5,sizeof machine->vera.vram);
    file=fopen(argv[3],"rb");CHECK(file);CHECK(fseek(file,0,SEEK_END)==0);size=ftell(file);CHECK(size>0 && size<20000);
    rewind(file);CHECK(fread(machine->ram+0x2d00,1,(size_t)size,file)==(size_t)size);CHECK(!fclose(file));
    if(machine->board->id==EMU_6502) {machine->ram[0xfffc]=0;machine->ram[0xfffd]=0x2d;}
    else {static const uint8_t start[]={0x31,0xff,0x83,0xc3,0,0x2d};memcpy(machine->ram,start,sizeof start);}
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK);runner.trace=native_trace;
    done=symbol(argv[4],"_native_finished");
    while(!(peek(done)&255) && runner.cycles<200000000) cycles(1000);
    CHECK(peek(done)&255);
    if(!strcmp(argv[1],"kernel")) {
        CHECK(!native_writes);
        printf("PASS: %s kernel checksum=%u cycles=%llu\n",argv[2],peek(symbol(argv[4],"_native_checksum")),(unsigned long long)runner.cycles);
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    CHECK(native_writes==(columns?(half?11520u:23040u):sweep?32640u:912u));
    for(at=0;at<0x20000;++at) {
        expected=0xA5;
        if(columns) {
            if(at>=0x11400 && at<0x16e00 && (!half || !(((at-0x11400)/160)&1))) expected=(uint8_t)(((at-0x11400)/160)^0x5A);
        } else if(sweep) {
            if(at<0x10000 && (at&255)<((at>>8)&255)) expected=(uint8_t)((at&255)^0x5A);
        } else if(at==0x5000) expected=255^0xA5;
        else if(at==0x6001) expected=0x3C;
        else if(at>=0x6100 && at<0x61ff) expected=0x69;
        else if(at>=0x6300 && at<0x6400) expected=0x7B;
        else if(at>=0x5100 && at<0x51ff) expected=(uint8_t)((at-0x5100+1)^0xA5);
        else if(at>=0x10000 && at<0x10000+144*160 && (at-0x10000)%160==0) expected=(uint8_t)(((at-0x10000)/160)^0xA5);
        if(machine->vera.vram[at]!=expected) fprintf(stderr,"VRAM at=%05X actual=%02X expected=%02X sweep=%u\n",(unsigned)at,machine->vera.vram[at],expected,sweep);
        CHECK(machine->vera.vram[at]==expected);
    }
    if(columns) {
        CHECK(machine->vera.ctrl==0 && machine->vera.address[1]==0x12345 && machine->vera.address_high[1]==0x71);
        printf("PASS: %s paired columns half=%u writes=%u, all VRAM guards, page crossing and DATA1 restoration cycles=%llu\n",argv[2],half,native_writes,(unsigned long long)runner.cycles);
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    if(sweep) {
        printf("PASS: %s all 256 span counts, forced source page crossing; exactly 32640 writes cycles=%llu\n",argv[2],(unsigned long long)runner.cycles);
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    i=peek(symbol(argv[4],"_native_bytes"));CHECK(i==((1^0xA5)*256+0xA5));
    printf("PASS: %s native buffer/fill zero/1/255/256/stride/page crossing; exactly 912 writes cycles=%llu\n",argv[2],(unsigned long long)runner.cycles);
    emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
}
