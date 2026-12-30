/* Emulator-only pose injection into the actual staged RAYBNCH2. The
 * overlay decodes its own zone data; no map or engine state is cloned.
 * rc_game is byte packed on both boards. See reset_game for +29 and +41. */
static unsigned fixture_zone,fixture_start,fixture_prepare,fixture_stage;
static unsigned fixture_camera,fixture_world,fixture_map,fixture_index;
static unsigned fixture_frames;
static uint64_t fixture_start_cycle,fixture_cost[4][4];
/* Count mismatched displayed rows, using one bitmap pixel per ray per row.
 * Decode the actual glyph bytes, including VRAM bit order and both inks. */
static unsigned pattern_misses,split_misses,wall_rows;
static void check_wall_cell(unsigned row,unsigned x,const uint8_t* p,unsigned attr) {
    unsigned y,k,index=machine->vera.vram[0x4200+128*row+2*x];
    unsigned ink=p[0]&15,other=ink,mask=0;
    for(y=0;y<8;++y) {
        unsigned sample=p[160*y]&15;
        if(sample!=ink) other=sample;
        mask=(mask<<1)|(sample==ink);
    }
    for(y=0;y<8;++y) {
        unsigned bits=machine->vera.vram[0x5000+8*index+y];
        unsigned sample=p[160*y]&15;
        unsigned actual=bits?attr&15:attr>>4;
        unsigned coarse=p[160*(y<4?1:5)]&15;
        if(pattern_bench) {
            CHECK(index==mask && attr==(ink|(other<<4)));
            CHECK(bits==((mask&(128u>>y))?255u:0u));
        } else {
            CHECK(index==0 && attr==((p[160]&15u)|(p[800]&240u)));
            CHECK(actual==coarse);
        }
        for(k=0;k<4;++k) CHECK(p[y*160+k]==sample*17);
        pattern_misses+=actual!=sample;
        split_misses+=coarse!=sample;
        ++wall_rows;
    }
}
static unsigned fixture_overlay[4][4];
static uint8_t fixture_base[32][23040],fixture_plan[32][23040];
static void put_word(unsigned at,unsigned value);
static void fixture_pose(void) {
    /* Eight distinct angles per pose. Each boundary includes the cost
     * of entering the next view. The final group turns into the sentinels. */
    static const unsigned x[]={384,288,1830,1920},y[]={384,384,2864,3200};
    static const unsigned heading[]={0,64,96,96};
    unsigned i,camera=fixture_camera,world=fixture_world,n=fixture_index;
    unsigned view=n>>3;
    CHECK(n<32 && machine->ram[fixture_stage]==fixture_zone-1);
    CHECK(!machine->ram[fixture_map+(y[view]>>8)*16+(x[view]>>8)]);
    CHECK(machine->ram[fixture_map+151]==5);
    put_word(camera,x[view]);put_word(camera+2,y[view]);
    machine->ram[camera+4]=(uint8_t)((heading[view]+(n&7)+124)&127);
    machine->ram[world+35]=7; /* All loose items collected. */
    for(i=0;i<5;++i) {
        unsigned ex=1700+i*110,ey=2816;
        CHECK(!machine->ram[fixture_map+(ey>>8)*16+(ex>>8)]);
        put_word(world+5*i,ex);put_word(world+5*i+2,ey);
        machine->ram[world+5*i+4]=(uint8_t)(view==3?2:0);
    }
    fixture_start_cycle=runner.cycles;
}
static void fixture_end(unsigned id) {
    unsigned at=fixture_index,view=at/8,row,x,visible=0;
    const uint8_t* pixels=machine->vera.vram+0x11400;
    unsigned elapsed=(unsigned)(runner.cycles-fixture_start_cycle);
    CHECK(id<4 && at<32 && elapsed && elapsed<10000000);
    if(!id) memcpy(fixture_base[at],pixels,23040);
    if(id==3) CHECK(!memcmp(fixture_base[at],pixels,23040));
    if(plan_flag) {
        CHECK(machine->ram[plan_flag]==(id==1 || id==2));
        if(!id && !at) verify_wall_plans();
        if(view!=3 && at%8==5 && id<2) {
            unsigned saved=machine->vera.scanout.valid;
            char path[512];
            snprintf(path,sizeof path,"%s-%s-view%u-%s.bmp",capture_prefix,capture_cpu,view,id?"plan":"bitmap");
            machine->vera.scanout.valid=0;
            guest_frame(&machine->vera,path);
            machine->vera.scanout.valid=(uint8_t)saved;
        }
        if(id==1) memcpy(fixture_plan[at],pixels,23040);
        if(id==2) CHECK(!memcmp(fixture_plan[at],pixels,23040));
    } else if(id==1 || id==2) { /* Both tile passes use the first bitmap view as oracle. */
        for(x=0;x<40;++x) {
            unsigned covered=machine->vera.vram[0x4201+2*x];
            if(view!=3) CHECK(!!covered==(x<17 || x>22));
            if(view==3 && !covered) ++visible;
            for(row=0;row<18;++row) {
                unsigned attr=machine->vera.vram[0x4201+128*row+2*x];
                unsigned off=row*1280+4*x;
                const uint8_t* p=fixture_base[at]+off;
                if(attr) {
                    check_wall_cell(row,x,p,attr);
                    ++fixture_overlay[id][view];
                } else {
                    unsigned j;
                    for(j=0;j<8;++j) CHECK(!memcmp(pixels+off+160*j,p+160*j,4));
                }
            }
        }
        if(view==3) CHECK(visible>6);
    }
    fixture_cost[id][view]+=elapsed;
    ++fixture_index;
}
static void fixture_trace(const emu_cpu_cycle* c) {
    if(!c->active || c->bus.space!=EMU_MEMORY) return;
    if(c->sync && !bench_sync && c->bus.direction==EMU_READ) {
        if(c->bus.address==fixture_start) {
            machine->ram[fixture_world+41]=(uint8_t)(fixture_zone-1);
            machine->ram[fixture_world+29]=0;
        }
        if(c->bus.address==fixture_prepare && bench_running) fixture_pose();
    }
    if(c->bus.direction==EMU_WRITE && c->bus.address==fixture_frames && bench_running)
        fixture_end(machine->ram[bench_id_at]);
}
static void fixture_report(void) {
    const char* names[]={"hall","wall","door","actors"};
    unsigned id,s;
    if(!plan_flag) {
        printf("DETAIL cpu=%s zone=%u rows=%u split_errors=%u errors=%u\n",capture_cpu,fixture_zone,wall_rows,split_misses,pattern_misses);
        CHECK(wall_rows && (!pattern_bench || pattern_misses<split_misses));
    }
    CHECK(!bench_running && fixture_index==32 && bench_cycles[3]);
    for(s=0;s<4;++s) for(id=0;id<4;++id) {
        CHECK(fixture_cost[id][s]);
        printf("SCENETILE cpu=%s zone=%u scene=%s id=%u cycles=%llu cells=%u\n",
               capture_cpu,fixture_zone,names[s],id,(unsigned long long)fixture_cost[id][s],fixture_overlay[id][s]);
    }
}
