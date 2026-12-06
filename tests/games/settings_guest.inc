static void test_gamecfg(void) {
    unsigned int offset;
    const char* map=getenv("JRE8BOS_BRICKRUN_MAP");
    CHECK(map);br_address=prof_symbol(map,"_br_game");br_tick_pc=prof_symbol(map,"_br_tick");
    br_wait_pc=prof_symbol(map,"_app_frame_next");br_render_pc=prof_symbol(map,"_br_view_update");
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=2")); /* Legacy v1 save. */
    offset=command("GAMECFG UNKNOWN\r","A:\\>");CHECK(strstr(serial+offset,"missing/invalid"));
    offset=command("GAMECFG SFXDEMO\r","A:\\>");
    CHECK(strstr(serial+offset,"PASSES=4") && strstr(serial+offset,"EFFECT=0") && strstr(serial+offset,"3=PING"));
    offset=command("GAMECFG SFXDEMO PASSES 1 EFFECT PING\r","A:\\>");
    CHECK(strstr(serial+offset,"GAMECFG: saved") && strstr(serial+offset,"PASSES=1") && strstr(serial+offset,"EFFECT=3"));
    offset=command("GAMECFG SFXDEMO PASSES 2 EFFECT BAD\r","A:\\>");CHECK(!strstr(serial+offset,"GAMECFG: saved"));
    offset=command("GAMECFG SFXDEMO MOUSE 1\r","A:\\>");CHECK(!strstr(serial+offset,"GAMECFG: saved"));
    offset=command("GAMECFG SFXDEMO PASSES 0\r","A:\\>");CHECK(!strstr(serial+offset,"GAMECFG: saved"));
    offset=command("GAMECFG SFXDEMO\r","A:\\>");CHECK(strstr(serial+offset,"PASSES=1") && strstr(serial+offset,"EFFECT=3"));
    offset=command("GAMES/SFXDEMO\r","A:\\>");
    CHECK(strstr(serial+offset,"PASSES=1 EFFECT=3") && strstr(serial+offset,"Left then right ping") &&
        !strstr(serial+offset,"Rising pulse") && !strstr(serial+offset,"Noise hit") && strstr(serial+offset,"SFXDEMO complete"));
    offset=command("GAMECFG SFXDEMO RESET\r","A:\\>");CHECK(strstr(serial+offset,"PASSES=4") && strstr(serial+offset,"EFFECT=0"));
    offset=command("GAMECFG COMMON\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=1") && strstr(serial+offset,"KEYS=5"));
    offset=command("GAMECFG COMMON MOUSE 2 KEYS 7 SNES 3 INVERTY 0\r","A:\\>");CHECK(strstr(serial+offset,"GAMECFG: saved"));
    offset=command("GAMECFG BRICKRUN MOUSE 3 INVERTY 1\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=3") && strstr(serial+offset,"KEYS=7"));
    command("GAMECFG COMMON MOUSE 4 KEYS 9\r","A:\\>");
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=3") && strstr(serial+offset,"KEYS=9") && strstr(serial+offset,"SNES=3"));
    command("REN GAMES/BRICKRUN.CFG BRBACK.CFG\r","A:\\>");
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=4"));
    command("REN GAMES/BRBACK.CFG BRICKRUN.CFG\r","A:\\>");
    offset=command("GAMECFG BRICKRUN MOUSE 0\r","A:\\>");CHECK(!strstr(serial+offset,"GAMECFG: saved"));
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=3"));
    offset=command("GAMES/BRICKRUN\r","BRICKRUN:");br_label(33,29,'3',12);
    adapter(0x30,5,0,24);cycles(1000000);CHECK(machine->vera.vram[0x1FC04]==72);
    adapter(0x31,5,1,0);adapter(0x31,5,0,0);br_wait_board();br_label(33,29,'3',12);
    br_motion_record=1;br_motion_last=BR_VALUE(paddle);br_motion_max=br_motion_samples=0;runner.trace=br_trace;
    adapter(0x10,0,0x23,0);cycles(500000);adapter(0x11,0,0x23,0);cycles(500000);runner.trace=NULL;br_motion_record=0;
    CHECK(br_motion_samples && br_motion_max==9);
    br_motion_record=1;br_motion_last=BR_VALUE(paddle);br_motion_max=br_motion_samples=0;runner.trace=br_trace;
    adapter(0x20,1,0x40,0);cycles(500000);adapter(0x20,1,0,0);cycles(500000);runner.trace=NULL;br_motion_record=0;
    CHECK(br_motion_samples && br_motion_max==3);
    adapter(0x12,0,']',0);br_label(33,29,'4',12);send_byte(3);wait(offset,"A:\\>");
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=3")); /* Session gain was temporary. */
    command("REN OS/FWRITE.OVL FWBK.OVL\r","A:\\>");
    offset=command("GAMECFG BRICKRUN MOUSE 1\r","A:\\>");CHECK(strstr(serial+offset,"save error") && strstr(serial+offset,"MOUSE=3"));
    command("REN OS/FWBK.OVL FWRITE.OVL\r","A:\\>");
    offset=command("GAMECFG BRICKRUN RESET\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=4") && strstr(serial+offset,"INVERTY=0"));
    /* Retained bitmap memory can still show the previous session's 4. Force
     * this wait to observe the new menu, not stale pixels during setup. */
    machine->vera.vram[0x10000+29*8*160+33*4]=0xAB;
    offset=command("GAMES/BRICKRUN\r","BRICKRUN:");br_label(33,29,'4',12);
    adapter(0x30,5,0,24);cycles(1000000);CHECK(machine->vera.vram[0x1FC04]==120);
    send_byte(3);wait(offset,"A:\\>");
    command("GAMECFG COMMON RESET\r","A:\\>");
    offset=command("GAMECFG BRICKRUN\r","A:\\>");CHECK(strstr(serial+offset,"MOUSE=1") && strstr(serial+offset,"KEYS=5"));
    command("REN OS/GAMECFG.OVL GCBK.OVL\r","A:\\>");
    offset=command("GAMECFG SFXDEMO\r","A:\\>");CHECK(strstr(serial+offset,"cannot load OS/GAMECFG.OVL"));
    command("REN OS/GCBK.OVL GAMECFG.OVL\r","A:\\>");
    offset=command("GAMECFG SFXDEMO\r","A:\\>");CHECK(strstr(serial+offset,"PASSES=4"));
    puts("GAMECFG: two discovered profiles, choices, legacy migration, atomic edits, inheritance, reset, overlay/writer failure and native consumers PASS");
}
