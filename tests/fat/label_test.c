#include "../../src/drivers/fat_internal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef FAT_LABEL_Z80_TEST
volatile unsigned int label_test_failure;
volatile unsigned char label_test_finished;
void label_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { label_test_failure=__LINE__; label_test_stop(); } } while(0)
#endif
static unsigned char disk[6][512];
block_device_status_t block_device_read(unsigned int lba,unsigned char* out) {
    assert(lba<6); memcpy(out,disk[lba],512); return BD_OK;
}
block_device_status_t block_device_write(unsigned int lba,const unsigned char* in) {
    assert(lba<6); memcpy(disk[lba],in,512); return BD_OK;
}
unsigned char block_device_is_high_capacity(void) { return 1; }
void fat_timestamp_get(fat_timestamp_t* out) { out->date=0x21; out->time=0; }
static void run(void) {
    char label[12]; fat_dirent_t entry;
    fat_params.valid=1; fat_params.root_sector=3; fat_params.root_entries=32;
    fat_params.data_sector=5; fat_params.sectors_per_cluster=1;
    fat_params.num_fats=2; fat_params.reserved_sectors=1;
    fat_params.sectors_per_fat=1; fat_params.cluster_count=1;
    memcpy(boot_sector+43,"BOOT       ",11); memcpy(disk[0],boot_sector,512);
    /* A zero entry ends the entire directory. Stale later-sector entries must
     * neither be found nor overwritten by a label update. */
    memcpy(disk[4],"STALE      ",11); disk[4][11]=FAT_ATTR_VOLUME;
    memcpy(disk[4]+32,"GHOST   BIN",11); disk[4][43]=FAT_ATTR_ARCHIVE;
    assert(fat_find_file("GHOST.BIN",&entry)==FAT_ERR_NOTFOUND);
    assert(fat_get_volume_label(label,sizeof label)==FAT_OK && !strcmp(label,"BOOT"));
    assert(fat_get_volume_label(label,4)==FAT_OK && !strcmp(label,"BOO"));
    assert(fat_set_volume_label("NEW")==FAT_OK);
    assert(!memcmp(disk[3],"NEW        ",11) && disk[3][11]==FAT_ATTR_VOLUME);
    assert(!memcmp(disk[4],"STALE      ",11));
    assert(!memcmp(disk[0]+43,"NEW        ",11));
    assert(fat_get_volume_label(label,sizeof label)==FAT_OK && !strcmp(label,"NEW"));
    assert(fat_set_volume_label("BAD LABEL")==FAT_ERR_NOTFOUND);
}
#ifdef FAT_LABEL_Z80_TEST
void system_main(void) { run(); label_test_finished=1; label_test_stop(); }
#else
int main(void) { run(); puts("PASS: FAT root terminators, label fallback/update and name policy"); return 0; }
#endif
