/* Corrupt images must fail before an out-of-volume access or unbounded walk.
 * The I/O ceiling also makes an old looping implementation fail deterministically. */
static void run_format(void) {
    fat_dirent_t file;
    unsigned int i, count;
    unsigned char found, name[11];
    if(mode == 39 || mode == 50) {
        unsigned char current=mode;
        mode = PARTITION; fixture(); mode = current;
    }
    else fixture();
    if(mode == 37) fat_write_u16_le(disk[0] + 14, 65530U);
    if(mode == 38) disk[0][13] = 3;
    if(mode == 47) {
        fat_write_u16_le(disk[0] + 19, 0);
        fat_write_u32_le(disk[0] + 32, 65560UL);
    }
    if(mode == 39) {
        fat_write_u32_le(disk[0] + 454, 23);
        disk[0][466] = 0x06;
        fat_write_u32_le(disk[0] + 470, 1);
    }
    if(mode == 50) disk[0][450] = 0x01;
    if(mode == 37 || mode == 38 || mode == 50) {
        assert(fat_init() == FAT_ERR_FORMAT && !fat_params.valid); return;
    }
    assert(fat_init() == FAT_OK);
    if(mode == 36) { assert(fat_params.cluster_count == SECTORS - 5); return; }
    if(mode == 39) { assert(fat_volume_lba == 1); return; }
    if(mode == 47) { assert(fat_params.cluster_count == 254); return; }
    if(mode == 48) {
        set_cluster(3, 0);
        assert(fat_next_cluster(3, &count) == FAT_ERR_FORMAT); return;
    }
    if(mode == 49) {
        fat_write_u16_le(disk[3] + 26, 0);
        assert(fat_append_file_path("SOURCE.BIN", check_buffer, 1) == FAT_ERR_FORMAT); return;
    }
    if(mode == 40) {
        fat_write_u16_le(disk[3] + 32 + 26, 256);
        assert(fat_find_path("DIR/MISSING.BIN", &file) == FAT_ERR_FORMAT); return;
    }
    if(mode == 45) {
        set_cluster(3, 0xFFF7);
        assert(fat_next_cluster(3, &count) == FAT_ERR_FORMAT); return;
    }
    if(mode == 46) {
        set_cluster(3, 0xFFFF);
        assert(fat_find_path("SOURCE.BIN", &file) == FAT_OK);
        assert(fat_read_file_bytes(&file, 512, check_buffer, 1, &count) == FAT_ERR_FORMAT);
        assert(count == 0); return;
    }
    set_cluster(2, 2);
    for(i = 0; i < 16; ++i) disk[data_lba(2)][i * 32] = 0xE5;
    if(mode == 41)
        assert(fat_find_path("DIR/MISSING.BIN", &file) == FAT_ERR_FORMAT);
    if(mode == 42) {
        assert(fat_dir_open("DIR") == FAT_OK);
        assert(fat_dir_read_next(&file, &found) == FAT_ERR_FORMAT && !found);
    }
    if(mode == 43) {
        for(i = 0; i < 16; ++i) entry(disk[data_lba(2)] + i * 32, "FULL.BIN", FAT_ATTR_ARCHIVE, 0, 0);
        assert(fat_format_8_3_name("NEW.BIN", name));
        assert(fat_add_entry_to_location(0, 2, name, FAT_ATTR_ARCHIVE, 0, 0) == FAT_ERR_FORMAT);
    }
    if(mode == 44) assert(fat_rmdir_path("DIR") == FAT_ERR_FORMAT);
}
