static unsigned native_writes;
static unsigned rows_probe,rows_count,rows_next;
static uint32_t rows_addresses[100000];
static uint8_t rows_values[100000],rows_vram[0x20000];
static void expect_row_span(unsigned col,unsigned row,unsigned count,unsigned half) {
    unsigned end=row+count,y,port;
    if(row>=144) return;
    if(end>144) end=144;
    for(y=row;y<end;++y) if(!half || !(y&1)) for(port=0;port<2;++port) {
        uint32_t address=0x11400+y*160+col*2+port;
        CHECK(rows_count<100000);
        rows_addresses[rows_count]=address;rows_values[rows_count++]=(uint8_t)(y^0x5A);
        rows_vram[address]=(uint8_t)(y^0x5A);
    }
}
static void native_trace(void* context,const emu_cpu_cycle* c,emu_result result) {
    (void)context;CHECK(result==EMU_OK);
    if(c->active && c->bus.direction==EMU_WRITE &&
       ((machine->board->id==EMU_6502 && c->bus.space==EMU_MEMORY && (c->bus.address==0xfe63 || c->bus.address==0xfe64)) ||
        (machine->board->id==EMU_Z80 && c->bus.space==EMU_IO && ((c->bus.address&255)==0x63 || (c->bus.address&255)==0x64)))) {
        if(rows_probe) {
            static const unsigned steps[16]={0,1,2,4,8,16,32,64,128,256,512,40,80,160,320,640};
            unsigned port=(c->bus.address&255)-0x63;
            unsigned step=steps[machine->vera.address_high[port]>>4];
            unsigned address=(machine->vera.address[port]+((machine->vera.address_high[port]&8)?step:0x20000-step))&0x1ffff;
            CHECK(rows_next<rows_count && address==rows_addresses[rows_next] && c->bus.data==rows_values[rows_next]);
            ++rows_next;
        }
        ++native_writes;
    }
}
static int transfer_probe(char** argv) {
    FILE* file;unsigned done,i;long size;uint32_t at;uint8_t expected;
    unsigned sweep=!strcmp(argv[1],"sweep");
    unsigned half=!strcmp(argv[1],"half-columns") || !strcmp(argv[1],"half-rows");
    unsigned columns=!strcmp(argv[1],"columns") || half || !strcmp(argv[1],"rows");
    rows_probe=!strcmp(argv[1],"rows") || !strcmp(argv[1],"half-rows");
    if(rows_probe) {
        memset(rows_vram,0xA5,sizeof rows_vram);
        for(i=0;i<=144;++i) expect_row_span(i%80,0,i,half);
        for(i=0;i<256;++i) {
            expect_row_span(i%80,(i*37)%160,i,half);
            if(!(i&15)) expect_row_span(i%80,0,144,half);
        }
    }
    machine=malloc(sizeof *machine);CHECK(machine);emu_machine_init(machine,emu_board_find(argv[2]));
    machine->mmu.rom_disabled=true;memset(machine->vera.vram,0xA5,sizeof machine->vera.vram);
    if(!strcmp(argv[1],"irq")) {
        /* Latched flags with readonly collision/FIFO status. Put LINE IRQ far
         * beyond this bounded transport fixture; normal game tests keep the
         * real raster and sampler running. No device implementation changes. */
        machine->vera.regs[7]=7;machine->vera.collisions=10;
        machine->vera.regs[6]=128;machine->vera.regs[8]=255;
        machine->vera.ctrl=1;
        machine->vera.address[0]=0x12345;machine->vera.address_high[0]=0x71;
        machine->vera.address[1]=0x1abcd;machine->vera.address_high[1]=0xd1;
    }
    file=fopen(argv[3],"rb");CHECK(file);CHECK(fseek(file,0,SEEK_END)==0);size=ftell(file);CHECK(size>0 && size<20000);
    rewind(file);CHECK(fread(machine->ram+0x2d00,1,(size_t)size,file)==(size_t)size);CHECK(!fclose(file));
    if(machine->board->id==EMU_6502) {machine->ram[0xfffc]=0;machine->ram[0xfffd]=0x2d;}
    else {static const uint8_t start[]={0x31,0xff,0x83,0xc3,0,0x2d};memcpy(machine->ram,start,sizeof start);}
    CHECK(emu_runner_init(&runner,machine,10000000)==EMU_OK);runner.trace=native_trace;
    done=symbol(argv[4],"_native_finished");
    while(!(peek(done)&255) && runner.cycles<200000000) cycles(1000);
    CHECK(peek(done)&255);
    if(!strcmp(argv[1],"irq")) {
        static const uint8_t expected_irq[6]={0xaf,0xaf,0xad,0xac,0xa8,0xa8};
        unsigned readings=symbol(argv[4],"_native_irq_readings");
        CHECK(!native_writes && runner.cycles<10000);
        CHECK(!memcmp(machine->ram+readings,expected_irq,sizeof expected_irq));
        CHECK(machine->vera.ctrl==1 && machine->vera.address[0]==0x12345 && machine->vera.address_high[0]==0x71);
        CHECK(machine->vera.address[1]==0x1abcd && machine->vera.address_high[1]==0xd1);
        CHECK(machine->vera.regs[6]==128 && machine->vera.regs[8]==255 && !(machine->vera.regs[7]&7));
        printf("PASS: %s raw IRQ reads/ack masks, readonly status, CTRL/addresses preserved cycles=%llu\n",argv[2],(unsigned long long)runner.cycles);
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    if(!strcmp(argv[1],"kernel")) {
        CHECK(!native_writes);
        printf("PASS: %s kernel checksum=%u cycles=%llu\n",argv[2],peek(symbol(argv[4],"_native_checksum")),(unsigned long long)runner.cycles);
        emu_runner_destroy(&runner);emu_machine_destroy(machine);free(machine);return 0;
    }
    CHECK(native_writes==(rows_probe?rows_count:columns?(half?11520u:23040u):sweep?32640u:912u));
    if(rows_probe) CHECK(rows_next==rows_count);
    for(at=0;at<0x20000;++at) {
        expected=0xA5;
        if(rows_probe) expected=rows_vram[at];
        else if(columns) {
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
