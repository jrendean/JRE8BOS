/* A failed size publication can leave a valid, longer chain. Retrying append
 * must reuse its first unused byte, without skipping or orphaning that tail. */
static void run_append(void) {
    unsigned int i, start = mode == 31 ? 300 : mode == 35 ? 0 : 512;
    fat_status_t status;
    fixture();
    fat_write_u32_le(disk[3] + 28, start);
    set_cluster(3, mode == 33 || mode == 34 ? 0xFFFF : 5);
    set_cluster(5, 7); set_cluster(7, 0xFFFF);
    memset(disk[data_lba(5)], 0xCC, 512);
    memset(disk[data_lba(7)], 0xDD, 512);
    if(mode == 34) fat_write_u32_le(disk[3] + 28, 1025);
    assert(fat_init() == FAT_OK);
    for(i = 0; i < 512; ++i) check_buffer[i] = pattern(start + i);
    if(mode == 32) {
        fail_write_lba = 3;
        assert(fat_append_file_path("SOURCE.BIN", check_buffer, 512) == FAT_ERR_READ);
        assert(read_u32_le(disk[3] + 28) == start);
    }
    status = fat_append_file_path("SOURCE.BIN", check_buffer, 512);
    if(mode == 34) {
        assert(status == FAT_ERR_FORMAT);
        assert(read_u32_le(disk[3] + 28) == 1025);
        return;
    }
    assert(status == FAT_OK);
    verify_file("SOURCE.BIN", start + 512);
    assert(memcmp(disk[1], disk[2], 512) == 0);
    if(mode != 33) {
        assert(read_u16_le(disk[1] + 6) == 5);
        assert(read_u16_le(disk[1] + 10) == 7);
    }
    /* Cross another boundary as a separate append, including retained tails. */
    for(i = 0; i < 512; ++i) check_buffer[i] = pattern(start + 512 + i);
    assert(fat_append_file_path("SOURCE.BIN", check_buffer, 512) == FAT_OK);
    verify_file("SOURCE.BIN", start + 1024);
}
