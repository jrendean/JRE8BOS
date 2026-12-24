/* Independent on-disk checks. The resident reader uses separate FAT scratch
 * on hardware; this fixture reads disk bytes without reentering app-local FAT. */
static unsigned char cancel_calls, cancel_at;
static unsigned char cancel_copy(void) { return ++cancel_calls == cancel_at; }
static fat_status_t resident_read(unsigned char handle, unsigned char* out,
    unsigned int length, unsigned int* count) {
    unsigned int i, at;
    assert(handle == 1);
    if (mode == 67 && source_offset >= 512) return FAT_ERR_READ;
    *count = source_size - source_offset;
    if (*count > length) *count = length;
    for (i = 0; i < *count; ++i) {
        at = source_offset + i;
        out[i] = disk[data_lba(source_clusters[at / 512])][at & 511];
    }
    source_offset += *count;
    return FAT_OK;
}
static void run(void) {
    fat_status_t status;
    fat_dirent_t found;
    unsigned int i, at, n, offset = 500, length = 40, size = 1537;
    unsigned char patch[40], expected;
    const char* dst = mode == 59 ? "source.bin" : "DEST.BIN";
    fixture(); assert(fat_init() == FAT_OK);
    os->file_open_read = open_source; os->file_read = resident_read;
    os->file_close = close_source; os->path_resolve = resolve_path;
    os->fat_invalidate_media_cache = invalidate;
    if (mode < 61) {
        if (mode >= 55 && mode != 59) {
            entry(&disk[3][64], "DEST.BIN", mode == 60 ? FAT_ATTR_READ_ONLY : FAT_ATTR_ARCHIVE, 11, 3);
            set_cluster(11, 0xFFFF); memcpy(disk[data_lba(11)], "old", 3);
        }
        memcpy(initial_fat, disk[1], 512);
        cancel_at = mode == 51 ? 1 : mode == 52 || mode == 56 ? 2 : mode == 53 ? 4 : mode == 54 ? 6 : 0;
        if (mode == 57) fail_write_lba = data_lba(4);
        if (mode == 58) fail_write_lba = 3;
        status = app_fat_copy_file("SOURCE.BIN", dst, 1, cancel_copy);
        assert(opened == 1 && closed == 1 && invalidated);
        if (mode == 55) { assert(status == FAT_OK); verify_file(dst, source_size); assert(read_u16_le(disk[1]+22) == 0); }
        else {
            assert(status == (mode <= 54 || mode == 56 ? FAT_ERR_CANCELLED :
                mode == 59 ? FAT_ERR_EXISTS : mode == 60 ? FAT_ERR_DENIED : FAT_ERR_READ));
            assert(!memcmp(initial_fat, disk[1], 512));
            if (mode < 55) assert(fat_find_path(dst, &found) == FAT_ERR_NOTFOUND);
            else if (mode != 59) {
                assert(fat_find_path(dst, &found) == FAT_OK && found.start_cluster == 11 && found.file_size == 3);
                assert(!memcmp(disk[data_lba(11)], "old", 3));
            }
        }
    } else {
        for (i = 0; i < sizeof(patch); ++i) patch[i] = (unsigned char)(240-i);
        if (mode == 62) offset = 1530;
        if (mode == 63) offset = 1537;
        if (mode == 64) offset = 1538;
        if (mode == 65) length = 65535U;
        if (mode == 66) cancel_at = 2;
        if (mode == 68) fail_write_lba = data_lba(4);
        if (mode == 69) length = 0;
        if (mode == 70) disk[3][11] = FAT_ATTR_READ_ONLY;
        memcpy(initial_fat, disk[1], 512);
        status = app_fat_write_file_at("SOURCE.BIN", offset, patch, length, cancel_copy);
        if (mode <= 63 || mode == 69) {
            assert(status == FAT_OK);
            if (offset + length > size) size = offset + length;
            assert(fat_find_path("SOURCE.BIN", &found) == FAT_OK && found.file_size == size);
            for (at = 0; at < size; at += n) {
                assert(fat_read_file_bytes(&found, at, check_buffer, 512, &n) == FAT_OK && n);
                for (i = 0; i < n; ++i) {
                    expected = pattern(at+i);
                    if (at+i >= offset && at+i < offset+length) expected = patch[at+i-offset];
                    assert(check_buffer[i] == expected);
                }
            }
        } else {
            assert(status == (mode == 66 ? FAT_ERR_CANCELLED : mode == 67 || mode == 68 ? FAT_ERR_READ : FAT_ERR_DENIED));
            assert(!memcmp(initial_fat, disk[1], 512));
            verify_file("SOURCE.BIN", source_size);
        }
        if (mode == 64 || mode == 65 || mode == 69 || mode == 70) assert(!opened && !closed);
        else assert(opened == 1 && closed == 1 && invalidated);
    }
    assert(!memcmp(disk[1], disk[2], 512));
    if (mode < 61) verify_file("SOURCE.BIN", source_size);
}
