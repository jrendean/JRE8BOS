#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fat_internal.h"
#include "app_fat_write.h"
#include "os.h"

#ifdef FAT_Z80_TEST
volatile unsigned int fat_test_failure;
volatile unsigned char fat_test_finished;
void fat_test_stop(void) { fat_test_finished = 1; for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { fat_test_failure = __LINE__; fat_test_finished = 1; fat_test_stop(); } } while (0)
#endif

#define SECTORS 24
enum { NORMAL, EMPTY, PARTIAL, NESTED, PARTITION, OVERWRITE, FULL,
       READ_FAILURE, WRITE_FAILURE, REMOUNT_FAILURE, DIRECTORY_FULL, LOOKUP };
static unsigned char disk[SECTORS][512], initial_fat[512], check_buffer[512];
static unsigned char mode, volume, read_failed, write_failed;
static unsigned char opened, closed, invalidated, mount_reads;
static unsigned int source_offset, source_size;
static unsigned int fail_read_lba=0xFFFF,fail_write_lba=0xFFFF;
static unsigned char skip_fail_reads;
static unsigned int fat_sector_reads;
static unsigned char wide_mode;
static unsigned char wide_pattern(unsigned long offset) {
    return (unsigned char)(17+(unsigned int)offset*13+(offset>>8)+(offset>>16)*7);
}
static fat_dirent_t source_entry;
static const unsigned int source_clusters[] = { 3, 5, 7, 9 };

static unsigned char pattern(unsigned int offset) {
    return (unsigned char)(17 + offset * 13 + (offset >> 8));
}
static unsigned int data_lba(unsigned int cluster) { return volume + 5 + cluster - 2; }
static void set_cluster(unsigned int cluster, unsigned int value) {
    fat_write_u16_le(&disk[volume + 1][cluster * 2], value);
    fat_write_u16_le(&disk[volume + 2][cluster * 2], value);
}
static void entry(unsigned char* out, const char* name, unsigned char attr,
                  unsigned int cluster, unsigned int size) {
    memset(out, 0, 32);
    assert(fat_format_8_3_name(name, out));
    out[11] = attr;
    fat_write_u16_le(out + 26, cluster);
    fat_write_u32_le(out + 28, size);
}
static void fixture(void) {
    unsigned int i, j, cluster, count;
    unsigned char* boot;
    volume = mode == PARTITION ? 1 : 0;
    source_size = mode == EMPTY ? 0 : mode == PARTIAL ? 700 : 1537;
    boot = disk[volume];
    boot[510] = 0x55; boot[511] = 0xAA;
    fat_write_u16_le(boot + 11, 512);
    boot[13] = 1;
    fat_write_u16_le(boot + 14, 1);
    boot[16] = 2;
    fat_write_u16_le(boot + 17, 32);
    fat_write_u16_le(boot + 19, SECTORS - volume);
    fat_write_u16_le(boot + 22, 1);
    if (volume) {
        disk[0][510] = 0x55; disk[0][511] = 0xAA;
        disk[0][450] = 0x06;
        fat_write_u32_le(&disk[0][454], volume);
    }
    set_cluster(0, 0xFFF8); set_cluster(1, 0xFFFF); set_cluster(2, 0xFFFF);
    for (cluster = SECTORS - volume - 3; cluster < 256; cluster++) set_cluster(cluster, 0xFFFF);
    count = (source_size + 511) / 512;
    for (i = 0; i < count; i++) {
        cluster = source_clusters[i];
        set_cluster(cluster, i + 1 == count ? 0xFFFF : source_clusters[i + 1]);
        for (j = 0; j < 512; j++) disk[data_lba(cluster)][j] = pattern(i * 512 + j);
    }
    entry(disk[volume + 3], "SOURCE.BIN", FAT_ATTR_ARCHIVE,
          source_size ? 3 : 0, source_size);
    entry(&disk[volume + 3][32], "DIR", FAT_ATTR_DIRECTORY, 2, 0);
    entry(disk[data_lba(2)], "NEST.BIN", FAT_ATTR_ARCHIVE,
          source_size ? 3 : 0, source_size);
    if (mode == OVERWRITE) {
        entry(&disk[volume + 3][64], "DEST.BIN", FAT_ATTR_ARCHIVE, 11, 3);
        set_cluster(11, 0xFFFF);
        memcpy(disk[data_lba(11)], "old", 3);
    }
    if (mode == FULL) {
        for (i = 2; i < 256; i++) set_cluster(i, 0xFFFF);
        for (i = 0; i < count; i++) set_cluster(source_clusters[i], i + 1 == count ? 0xFFFF : source_clusters[i + 1]);
    }
    if (mode == DIRECTORY_FULL) {
        for (i = 2; i < 32; i++) {
            unsigned char* out = &disk[volume + 3 + i / 16][(i % 16) * 32];
            entry(out, "FULL.BIN", FAT_ATTR_ARCHIVE, 0, 0);
        }
    }
    memcpy(initial_fat, disk[volume + 1], 512);
}

unsigned char block_device_set_backend(block_device_backend_t backend) {
    return backend == BLOCK_DEVICE_BACKEND_VERA_SD;
}
block_device_status_t block_device_init(void) { return BD_OK; }
block_device_status_t block_device_read(unsigned int lba, unsigned char* data) {
    if(wide_mode && lba>=data_lba(2)) {
        unsigned int i;unsigned long at=(unsigned long)(lba-data_lba(2))*512;
        assert(lba<data_lba(2)+137);
        for(i=0;i<512;++i) data[i]=wide_pattern(at+i);
        return BD_OK;
    }
    assert(lba < SECTORS);
    if(lba==volume+1 || lba==volume+2) ++fat_sector_reads;
    if(lba==fail_read_lba) {
        if(skip_fail_reads) --skip_fail_reads;
        else {fail_read_lba=0xFFFF; return BD_ERR_IO;}
    }
    if (lba == 0) {
        mount_reads++;
        if (mode == REMOUNT_FAILURE && mount_reads == 2) return BD_ERR_IO;
    }
    memcpy(data, disk[lba], 512);
    return BD_OK;
}
block_device_status_t block_device_write(unsigned int lba, const unsigned char* data) {
    assert(lba < SECTORS);
    if(lba==fail_write_lba) { fail_write_lba=0xFFFF; return BD_ERR_IO; }
    if (mode == WRITE_FAILURE && !write_failed && lba >= volume + 5 && lba != data_lba(2)) {
        write_failed = 1;
        return BD_ERR_IO;
    }
    memcpy(disk[lba], data, 512);
    return BD_OK;
}
void fat_timestamp_get(fat_timestamp_t* stamp) { stamp->date = 0x21; stamp->time = 0; }
static fat_status_t open_source(const char* path, unsigned char* handle) {
    fat_status_t status = fat_find_path(path, &source_entry);
    if (status == FAT_OK) { *handle = 1; source_offset = 0; opened++; }
    return status;
}
static fat_status_t read_source(unsigned char handle, unsigned char* data,
                                unsigned int length, unsigned int* count) {
    fat_status_t status;
    assert(handle == 1);
    if (mode == READ_FAILURE && source_offset >= 512 && !read_failed) {
        read_failed = 1;
        return FAT_ERR_READ;
    }
    status = fat_read_file_bytes(&source_entry, source_offset, data, length, count);
    if (status == FAT_OK) source_offset += *count;
    return status;
}
static void close_source(unsigned char handle) { assert(handle == 1); closed++; }
static unsigned char resolve_path(const char* path, char* out, unsigned int capacity,
                                  unsigned char current) {
    (void)current;
    assert(strlen(path) < capacity);
    strcpy(out, path);
    return 1;
}
static void invalidate(void) { invalidated++; }
static void verify_file(const char* path, unsigned int size) {
    fat_dirent_t found;
    unsigned int offset = 0, count, i;
    assert(fat_find_path(path, &found) == FAT_OK && found.file_size == size);
    while (offset < size) {
        assert(fat_read_file_bytes(&found, offset, check_buffer, 512, &count) == FAT_OK && count != 0);
        for (i = 0; i < count; i++) assert(check_buffer[i] == pattern(offset + i));
        offset += count;
    }
    assert(fat_read_file_bytes(&found, offset, check_buffer, 512, &count) == FAT_OK && count == 0);
}
#ifndef FAT_SERVICE_TEST
static unsigned int source_calls;
static fat_status_t stream_source(void* context,unsigned int offset,unsigned char* data,unsigned int length) {
    unsigned int i;
    assert(context==&source_calls && length && length<=512);
    ++source_calls;
    if(mode==24 && offset>=512) return FAT_ERR_DENIED;
    for(i=0;i<length;++i) data[i]=pattern(offset+i);
    return FAT_OK;
}
static void run_stream(void) {
    fat_dirent_t found; fat_status_t status;
    unsigned int length=mode==25?0:1000;
    fixture(); assert(fat_init()==FAT_OK);
    if(mode!=22) {
        entry(&disk[3][64],"STREAM.BAS",FAT_ATTR_ARCHIVE,11,3);
        set_cluster(11,0xFFFF); memcpy(disk[data_lba(11)],"old",3);
    }
    memcpy(initial_fat,disk[1],512);
    status=fat_write_file_replace_source_path("STREAM.BAS",stream_source,&source_calls,length);
    if(mode==24) {
        assert(status==FAT_ERR_DENIED && source_calls==2);
        assert(!memcmp(initial_fat,disk[1],512) && !memcmp(disk[1],disk[2],512));
        assert(fat_find_path("STREAM.BAS",&found)==FAT_OK && found.start_cluster==11 && found.file_size==3);
        assert(!memcmp(disk[data_lba(11)],"old",3));
    } else {
        assert(status==FAT_OK && source_calls==(length?2:0));
        verify_file("STREAM.BAS",length);
        if(!length) assert(fat_find_path("STREAM.BAS",&found)==FAT_OK && found.start_cluster==0);
    }
    /* Callback state must be cleared after either success or failure. */
    assert(fat_write_file_replace_path("PLAIN.BAS",(const unsigned char*)"abc",3)==FAT_OK);
    assert(fat_find_path("PLAIN.BAS",&found)==FAT_OK);
    assert(fat_read_file_bytes(&found,0,check_buffer,3,&length)==FAT_OK && length==3 && !memcmp(check_buffer,"abc",3));
}
static void run_write(void) {
    fat_dirent_t found; fat_status_t status; unsigned int i,count,free_cluster=4;
    const unsigned char* data=(const unsigned char*)"10 PRINT 42\n20 END\n";
    const char* path=mode==20?"DIR/SAVED.BAS":"SAVED.BAS";
    unsigned int length=(unsigned int)strlen((const char*)data);
    fixture(); assert(fat_init()==FAT_OK);
    if(mode==13 || mode==15 || mode==16 || mode==18 || mode==19) {
        entry(&disk[3][64],"SAVED.BAS",mode==18?FAT_ATTR_READ_ONLY:FAT_ATTR_ARCHIVE,11,3);
        set_cluster(11,0xFFFF); memcpy(disk[data_lba(11)],"old",3);
    }
    if(mode==14 || mode==15) length=0;
    if(mode==17) for(i=2;i<256;++i) set_cluster(i,0xFFFF);
    memcpy(initial_fat,disk[1],512);
    if(mode==16) {
        while(read_u16_le(disk[1]+free_cluster*2)) ++free_cluster;
        fail_write_lba=data_lba(free_cluster);
    }
    if(mode==19) fail_write_lba=3;
    if(mode==21) fail_read_lba=3;
    status=fat_write_file_replace_path(path,data,length);
    if(mode==16 || mode==17 || mode==18 || mode==19 || mode==21) {
        assert(status!=FAT_OK);
        if(mode==16 || mode==19 || mode==21) assert(status==FAT_ERR_READ);
        if(mode==18) assert(status==FAT_ERR_DENIED);
        assert(!memcmp(initial_fat,disk[1],512)); assert(!memcmp(disk[1],disk[2],512));
        if(mode==16 || mode==18 || mode==19) {
            assert(fat_find_path(path,&found)==FAT_OK && found.start_cluster==11 && found.file_size==3);
            assert(!memcmp(disk[data_lba(11)],"old",3));
        }
    } else {
        assert(status==FAT_OK); assert(fat_find_path(path,&found)==FAT_OK && found.file_size==length);
        if(!length) assert(found.start_cluster==0);
        else {
            assert(fat_read_file_bytes(&found,0,check_buffer,sizeof check_buffer,&count)==FAT_OK);
            assert(count==length && !memcmp(check_buffer,data,length));
        }
        if(mode==13 || mode==15) assert(read_u16_le(disk[1]+22)==0);
        assert(!memcmp(disk[1],disk[2],512));
    }
}
static void run_cursor(void) {
    fat_dirent_t file,other;
    fat_read_cursor_t cursor={0,0},second={0,0};
    unsigned int offset,n,i,uncached;
    fixture(); assert(fat_init()==FAT_OK);
    assert(fat_find_path("SOURCE.BIN",&file)==FAT_OK);
    fat_sector_reads=0;
    for(offset=0;offset<source_size;offset+=n) {
        assert(fat_read_file_bytes(&file,offset,check_buffer,64,&n)==FAT_OK && n);
        for(i=0;i<n;++i) assert(check_buffer[i]==pattern(offset+i));
    }
    uncached=fat_sector_reads; fat_sector_reads=0;
    for(offset=0;offset<source_size;offset+=n) {
        assert(fat_read_file_bytes_cursor(&file,offset,check_buffer,64,&n,&cursor)==FAT_OK && n);
        for(i=0;i<n;++i) assert(check_buffer[i]==pattern(offset+i));
    }
    assert(fat_sector_reads<uncached);
    assert(cursor.offset==1536 && cursor.cluster==source_clusters[3]);
    other=file; other.start_cluster=source_clusters[3]; other.file_size=1;
    assert(fat_read_file_bytes_cursor(&other,0,check_buffer,64,&n,&second)==FAT_OK && n==1);
    assert(check_buffer[0]==pattern(1536));
    assert(fat_read_file_bytes_cursor(&file,17,check_buffer,65,&n,&cursor)==FAT_OK && n==65);
    for(i=0;i<n;++i) assert(check_buffer[i]==pattern(17+i));
    assert(cursor.offset==0 && cursor.cluster==source_clusters[0]);
    assert(fat_read_file_bytes_cursor(&file,source_size,check_buffer,64,&n,&cursor)==FAT_OK && !n);
    assert(fat_read_file_bytes_cursor(&file,0,check_buffer,0,&n,&cursor)==FAT_OK && !n);
    fail_read_lba=data_lba(source_clusters[1]);
    assert(fat_read_file_bytes_cursor(&file,512,check_buffer,1,&n,&cursor)==FAT_ERR_READ && !n);
    assert(fat_read_file_bytes_cursor(&file,512,check_buffer,1,&n,&cursor)==FAT_OK && n==1);
    assert(check_buffer[0]==pattern(512));
    assert(!strcmp(file.filename,"SOURCE.BIN"));
    {
        unsigned long at;unsigned int cluster;
        for(cluster=2;cluster<139;++cluster) set_cluster(cluster,cluster==138?0xFFFF:cluster+1);
        file.start_cluster=2;file.file_size=70003UL;cursor.cluster=0;cursor.offset=0;
        /* This subcase replaces the tiny disk with a virtual 137-cluster
         * data extent in block_device_read; enlarge its mounted bounds too. */
        fat_params.cluster_count=137;
        wide_mode=1;
        for(at=0;at<file.file_size;at+=n) {
            assert(fat_read_file_bytes_cursor(&file,at,check_buffer,511,&n,&cursor)==FAT_OK && n);
            for(i=0;i<n;++i) assert(check_buffer[i]==wide_pattern(at+i));
        }
        assert(at==70003UL);
        assert(fat_read_file_bytes_cursor(&file,at,check_buffer,511,&n,&cursor)==FAT_OK && !n);
        assert(fat_read_file_bytes_cursor(&file,65530UL,check_buffer,32,&n,&cursor)==FAT_OK && n==32);
        for(i=0;i<n;++i) assert(check_buffer[i]==wide_pattern(65530UL+i));
        wide_mode=0;
    }
}
#include "mutation.inc"
#include "append.inc"
#include "format.inc"
#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_ROM)
/* These profiles never link the app-local copy/label consumers that retain
 * boot_sector as independent storage. Exercise their real read/mount lifetime. */
static void run_mount_profile(void) {
    fat_dirent_t file;unsigned char found;unsigned int count;
#ifdef JRE8BOS_ROM
    unsigned int sectors[4];
#endif
    fixture();assert(fat_init()==FAT_OK);verify_file("SOURCE.BIN",1537);
    assert(fat_find_path("DIR/NEST.BIN",&file)==FAT_OK && file.file_size==1537);
    assert(fat_dir_open("")==FAT_OK);
    assert(fat_dir_read_next(&file,&found)==FAT_OK && found);
    assert(fat_read_file_bytes(&file,0,check_buffer,63,&count)==FAT_OK && count==63);
    assert(fat_init()==FAT_OK);verify_file("SOURCE.BIN",1537);
#ifdef JRE8BOS_ROM
    assert(fat_find_file("SOURCE.BIN",&file)==FAT_OK);
    assert(fat_build_sector_list(&file,sectors,4,&count)==FAT_OK && count==4);
    assert(sectors[0]==data_lba(3) && sectors[3]==data_lba(9));
    assert(fat_build_sector_list(&file,sectors,3,&count)==FAT_ERR_DENIED && count==0);
#endif
    memset(disk,0,sizeof disk);mode=PARTITION;fixture();
    /* Invalid first candidate, valid second: mount must restore the MBR. */
    fat_write_u32_le(disk[0]+454,23);disk[0][466]=0x06;
    fat_write_u32_le(disk[0]+470,1);
    assert(fat_init()==FAT_OK && fat_volume_lba==1);
    verify_file("SOURCE.BIN",1537);
    disk[0][510]=0;assert(fat_init()==FAT_ERR_FORMAT && !fat_params.valid);
}
#endif
static void run(void) {
    fat_status_t status;
    fat_dirent_t found;
    unsigned int cluster, next, i;
    const char* src = mode == NESTED ? "DIR/NEST.BIN" : "SOURCE.BIN";
    const char* dst = mode == NESTED ? "DIR/DEST.BIN" : "DEST.BIN";
#if defined(JRE8BOS_SYSTEM) || defined(JRE8BOS_ROM)
    if(mode==71) {run_mount_profile();return;}
#endif
    if(mode>=36) { run_format(); return; }
    if(mode>=30) { run_append(); return; }
    if(mode>=27) { run_mutation(); return; }
    if(mode==26) { run_cursor(); return; }
    if(mode>=22) { run_stream(); return; }
    if(mode>=12) { run_write(); return; }
    fixture();
    assert(fat_init() == FAT_OK);
    mount_reads = 0;
    os->file_open_read = open_source;
    os->file_read = read_source;
    os->file_close = close_source;
    os->path_resolve = resolve_path;
    os->fat_invalidate_media_cache = invalidate;
    if (mode == LOOKUP) {
        assert(fat_find_file("source.bin", &found) == FAT_OK && found.file_size == source_size);
        assert(fat_find_file_in_dir("dir", "nest.bin", &found) == FAT_OK);
        assert(fat_find_file("MISSING.BIN", &found) == FAT_ERR_NOTFOUND);
        assert(fat_find_file_in_dir("SOURCE.BIN", "nest.bin", &found) == FAT_ERR_NOTFOUND);
        assert(fat_find_file_in_dir("DIR", "MISSING.BIN", &found) == FAT_ERR_NOTFOUND);
        /* ROM must still find a boot image beyond the first root sector. */
        for (i = 2; i < 16; i++) entry(&disk[volume + 3][i * 32], "FILL.BIN", FAT_ATTR_ARCHIVE, 0, 0);
        entry(disk[volume + 4], "STAGE0.BIN", FAT_ATTR_ARCHIVE, 3, source_size);
        assert(fat_find_file("stage0.bin", &found) == FAT_OK && found.start_cluster == 3);
        /* Preserve directory-chain traversal and deleted/LFN filtering too. */
        for (i = 1; i < 16; i++) disk[data_lba(2)][i * 32] = 0xE5;
        set_cluster(2, 11); set_cluster(11, 0xFFFF);
        entry(disk[data_lba(11)], "NEXT.BIN", FAT_ATTR_ARCHIVE, 3, source_size);
        assert(fat_find_file_in_dir("DIR", "next.bin", &found) == FAT_OK);
        disk[data_lba(11)][11] = 0x0F;
        assert(fat_find_file_in_dir("DIR", "next.bin", &found) == FAT_ERR_NOTFOUND);
        return;
    }
    status = app_fat_copy_file_new(src, dst);
    assert(opened == 1 && closed == 1);
    if (mode == FULL || mode == READ_FAILURE || mode == WRITE_FAILURE ||
        mode == REMOUNT_FAILURE || mode == DIRECTORY_FULL) {
        assert(status != FAT_OK && invalidated != 0);
        if (mode == READ_FAILURE || mode == WRITE_FAILURE || mode == REMOUNT_FAILURE) assert(status == FAT_ERR_READ);
        assert(memcmp(initial_fat, disk[volume + 1], 512) == 0);
        assert(memcmp(disk[volume + 1], disk[volume + 2], 512) == 0);
        assert(fat_init() == FAT_OK);
        assert(fat_find_path(dst, &found) == FAT_ERR_NOTFOUND);
    } else {
        if (mode == OVERWRITE) {
            assert(status == FAT_ERR_EXISTS && invalidated != 0);
            assert(memcmp(disk[data_lba(11)], "old", 3) == 0);
            assert(memcmp(initial_fat, disk[volume + 1], 512) == 0);
            assert(app_fat_delete_file_zero(dst) == FAT_OK);
            status = app_fat_copy_file_new(src, dst);
            assert(opened == 2 && closed == 2);
        }
        assert(status == FAT_OK && invalidated != 0);
        verify_file(dst, source_size);
        assert(memcmp(disk[volume + 1], disk[volume + 2], 512) == 0);
        assert(fat_find_path(dst, &found) == FAT_OK);
        if (source_size == 0) assert(found.start_cluster == 0);
        else {
            cluster = found.start_cluster;
            for (;;) {
                assert(fat_next_cluster(cluster, &next) == FAT_OK);
                if (fat_cluster_is_eof(next)) break;
                cluster = next;
            }
            for (i = source_size & 511; i != 0 && i < 512; i++) assert(disk[data_lba(cluster)][i] == 0);
        }
    }
    verify_file(src, source_size);
}
#else
#include "services.inc"
#endif
#ifdef FAT_Z80_TEST
void system_main(void) {
    mode = *((volatile unsigned char*)0xF000);
    run();
    fat_test_finished = 1;
    fat_test_stop();
}
#else
int main(int argc, char** argv) {
    assert(argc == 2);
    mode = (unsigned char)(argv[1][0] - '0');
    if (argv[1][1]) mode = (unsigned char)(mode*10+(argv[1][1]-'0'));
    assert(mode <= 71);
    run();
    puts("FAT mount/copy/lookup checks passed");
    return 0;
}
#endif
