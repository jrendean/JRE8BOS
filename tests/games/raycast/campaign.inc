/* Actual frontend/overlay campaign flow. Controlled combat setup happens only
 * while paused; advancing/retrying/help and controller use go through input. */
static void campaign_flow(unsigned frames,unsigned camera,unsigned world,unsigned map_at,unsigned active_at) {
    unsigned level,i,old,ticks;
    uint8_t map_copy[256];char path[1024];
    if(menu_enabled) label(2,27,"CLEAR  X/R: NEXT ",14);else label(2,28,"ZONE CLEAR R:NEXT",14);
    for(level=1;level<3;++level) {
        if(menu_enabled) adapter(0x20,1,0,2);else send("r");
        wait_value(world+41,(unsigned char)level);
        if(menu_enabled) adapter(0x20,1,0,0);
        label(2,3,level==1?"ZONE 2/3         ":"ZONE 3/3         ",14);
        old=peek(frames);next_frame(frames,old);
        CHECK((peek(world+27)&255)==100 && !(peek(world+33)&255) && !(peek(world+34)&255));
        snprintf(path,sizeof path,"%s-%s-zone%u.bmp",capture_prefix,capture_cpu,level+1);guest_frame(&machine->vera,path);
        send("p");paused_label();machine->ram[world+27]=99;
        send("r");wait_value(world+27,100);wait_value(world+41,(unsigned char)level);
        old=peek(frames);next_frame(frames,old);
        send("p");paused_label();
        for(i=0;i<5;++i) machine->ram[world+i*5+4]=0;
        put_word(camera,1664);put_word(camera+2,3200);
        send("p");wait_value(world+33,1);old=peek(frames);next_frame(frames,old);
        send("p");paused_label();memcpy(map_copy,machine->ram+map_at,sizeof map_copy);
        ticks=peek(world+25);send("h");manual_label();
        cycles(2000000);CHECK(peek(world+25)==ticks);
        send(" ");old=peek(frames);next_frame(frames,old);paused_label();
        CHECK((peek(world+41)&255)==level && !memcmp(map_copy,machine->ram+map_at,sizeof map_copy));
        put_word(camera,1920);put_word(camera+2,2688);
        send("p");wait_value(active_at,1);adapter(0x20,1,0,2);wait_value(world+34,1);
        adapter(0x20,1,0,0);old=peek(frames);next_frame(frames,old);
        CHECK(!machine->ram[map_at+151]);
        send("p");paused_label();machine->ram[world+28]=5;
        put_word(camera,3456);put_word(camera+2,3456);
        /* Holding Use through arrival must not dismiss the clear screen. */
        if(menu_enabled) {adapter(0x20,1,0,2);cycles(300000);}
        send("p");wait_value(world+29,1);old=peek(frames);next_frame(frames,old);
        cycles(500000);CHECK((peek(world+29)&255)==1);
        adapter(0x20,1,0,0);cycles(300000);
        if(!menu_enabled) label(2,28,level==2?"ALL CLEAR R:NEW  ":"ZONE CLEAR R:NEXT",14);
        else label(2,27,level==2?"WON    X/R: NEW  ":"CLEAR  X/R: NEXT ",14);
    }
    if(menu_enabled) adapter(0x20,1,0,2);else send("r");
    wait_value(world+41,0);adapter(0x20,1,0,0);label(2,3,"ZONE 1/3         ",14);
    old=peek(frames);next_frame(frames,old);
    CHECK(!(peek(world+29)&255) && !(peek(world+33)&255) && !(peek(world+34)&255));
    printf("PASS cpu=%s campaign three zones, retry, help restore, pad-X door and final wrap\n",capture_cpu);
}
