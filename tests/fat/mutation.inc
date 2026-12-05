/* Reuse the memory_test disk/failure harness. The target lives in the final
 * slot of a sector, beyond deleted/LFN entries, so slot arithmetic matters. */
static fat_status_t mutate_entry(const char* path) {
    if(mode==27) return fat_delete_file_zero_path(path);
    if(mode==28) return fat_rename_path(path,"RENAMED.BIN");
    return fat_rmdir_path(path);
}
static void run_mutation(void) {
    unsigned int i,lba,offset=480;
    unsigned char flags[3]={FAT_ATTR_READ_ONLY,FAT_ATTR_HIDDEN,FAT_ATTR_SYSTEM};
    unsigned char raw[11];
    const char* name=mode==29?"DIR":"SOURCE.BIN";
    fixture();
    lba=volume+3;
    memcpy(&disk[lba][offset],&disk[lba][mode==29?32:0],32);
    disk[lba][mode==29?32:0]=0xE5;
    for(i=64;i<offset;i+=32) disk[lba][i]=0xE5;
    entry(&disk[lba][64],name,0x0F,0,0); /* Same bytes, LFN: never the target. */
    assert(fat_init()==FAT_OK);
    if(mode==29) {
        assert(mutate_entry(name)==FAT_ERR_NOTEMPTY);
        disk[data_lba(2)][0]=0xE5; /* Remove the fixture's duplicate name only;
                                   * SOURCE.BIN still owns its data chain. */
    }
    for(i=0;i<3;++i) {
        disk[lba][offset+11]|=flags[i];
        assert(mutate_entry(name)==FAT_ERR_DENIED);
        disk[lba][offset+11]&=(unsigned char)~flags[i];
    }
    memcpy(check_buffer,disk[lba],512);
    /* Re-read after resolution must fail without publishing or freeing data. */
    fail_read_lba=lba; skip_fail_reads=mode==28?2:1;
    assert(mutate_entry(name)==FAT_ERR_READ && fail_read_lba==0xFFFF);
    assert(!memcmp(check_buffer,disk[lba],512));
    assert(!memcmp(initial_fat,disk[volume+1],512));
    if(mode==29) {
        /* The emptiness traversal uses fat_buffer: test the parent reload too. */
        fail_read_lba=lba; skip_fail_reads=2;
        assert(mutate_entry(name)==FAT_ERR_READ);
        assert(!memcmp(check_buffer,disk[lba],512));
    }
    fail_write_lba=lba;
    assert(mutate_entry(name)==FAT_ERR_READ && fail_write_lba==0xFFFF);
    assert(!memcmp(check_buffer,disk[lba],512));
    assert(!memcmp(initial_fat,disk[volume+1],512));
    assert(mutate_entry(name)==FAT_OK);
    assert(!memcmp(check_buffer,disk[lba],offset)); /* Neighbor entries intact. */
    if(mode==28) {
        assert(fat_format_8_3_name("RENAMED.BIN",raw));
        assert(!memcmp(&disk[lba][offset],raw,11));
        assert(!memcmp(check_buffer+offset+11,&disk[lba][offset+11],21));
        assert(!memcmp(initial_fat,disk[volume+1],512));
        assert(fat_rename_path("RENAMED.BIN","DIR")==FAT_ERR_EXISTS);
    } else {
        assert(disk[lba][offset]==0xE5);
        assert(!memcmp(check_buffer+offset+1,&disk[lba][offset+1],31));
        if(mode==27) for(i=0;i<4;++i)
            assert(read_u16_le(&disk[volume+1][source_clusters[i]*2])==0);
        else assert(read_u16_le(&disk[volume+1][4])==0);
        assert(!memcmp(disk[volume+1],disk[volume+2],512));
    }
}
