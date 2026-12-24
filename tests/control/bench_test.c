#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static os_vector_table_t services;
#undef os
#define os (&services)
#include "../../src/apps/diag/bench.c"
#ifdef BENCH_Z80_TEST
volatile unsigned int bench_test_failure;
volatile unsigned char bench_test_finished;
void bench_test_stop(void) {for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){bench_test_failure=__LINE__;bench_test_stop();}} while(0)
#endif
static char text[128];static unsigned int used,closes,starts,stops,abort_at,polls,sector;
static unsigned long position,size;
static unsigned char exit_code,failed_read;
void bdos_console_putc(char c) {assert(used<127);text[used++]=c;text[used]=0;}
void bdos_console_puts(const char* s) {while(*s) bdos_console_putc(*s++);}
void bdos_exit(unsigned char code) {exit_code=code;}
void bdos_exit_success(void) {exit_code=0;}
static void decimal(unsigned int n) {app_print_dec32(n);}
void app_print_fat_error(const char* a,const char* b,fat_status_t status) {(void)a;(void)b;assert(status==FAT_ERR_READ);bdos_console_puts("read error");}
void app_bench_marker_init(void) {}
void app_bench_marker_start(void) {++starts;}
void app_bench_marker_stop(void) {++stops;}
unsigned char app_control_poll_abort(void) {++polls;return abort_at && polls>=abort_at;}
unsigned char app_control_aborted(void) {return abort_at && polls>=abort_at;}
unsigned char block_device_set_backend(block_device_backend_t n) {(void)n;return 1;}
block_device_status_t block_device_init(void) {return BD_OK;}
block_device_status_t block_device_read(unsigned int lba,unsigned char* p) {(void)p;sector=lba;return BD_OK;}
static int number(const char* p,unsigned int* n) {*n=0;while(*p) *n=*n*10+(*p++-'0');return 1;}
static fat_status_t open_file(const char* path,unsigned char* h) {(void)path;position=0;*h=0;return FAT_OK;}
static fat_status_t read_file(unsigned char h,unsigned char* p,unsigned int n,unsigned int* got) {
    (void)h;(void)p;if(failed_read)return FAT_ERR_READ;
    if(size-position<n)n=(unsigned int)(size-position);position+=n;*got=n;return FAT_OK;
}
static void close_file(unsigned char h) {(void)h;++closes;}
static fat_status_t open_dir(const char* p) {(void)p;position=0;return FAT_OK;}
static fat_status_t read_dir(os_file_info_t* p,unsigned char* found) {(void)p;*found=position<size;if(*found)++position;return FAT_OK;}
static void close_dir(void) {++closes;}
static void reset(void) {used=closes=starts=stops=abort_at=polls=0;text[0]=exit_code=failed_read=0;}
static void run(void) {
    char one[2];
    unsigned long count;char* file[]={"bench","file","TEST.BIN","2"};char* dir[]={"bench","dir",".","2"};char* block[]={"bench","block","65535","2"};
    services.console_put_dec16=decimal;services.parse_number_arg=number;
    services.file_open_read=open_file;services.file_read=read_file;services.file_close=close_file;
    services.dir_open=open_dir;services.dir_read=read_dir;services.dir_close=close_dir;
    count=0xFFFFFFFEUL;assert(bench_add(&count,1) && count==0xFFFFFFFFUL);assert(!bench_add(&count,1) && count==0xFFFFFFFFUL);
    reset();size=40000UL;bench_cmd_file(4,file);assert(!exit_code && closes==2 && starts==1 && stops==1);assert(strstr(text,"2 reps 158 reads 80000 bytes"));
    reset();size=35000UL;bench_cmd_dir(4,dir);assert(!exit_code && closes==2 && starts==1 && stops==1);assert(strstr(text,"2 reps 70000 entries"));
    reset();size=40000UL;abort_at=2;bench_cmd_file(4,file);assert(exit_code && closes==1 && stops==1 && strstr(text,"aborted"));
    reset();failed_read=1;bench_cmd_file(4,file);assert(exit_code && closes==1 && stops==1 && strstr(text,"read error"));
    reset();bench_cmd_block(4,block);assert(exit_code && !starts && strstr(text,"Usage"));
    one[0]='1';one[1]=0;block[3]=one;reset();bench_cmd_block(4,block);assert(!exit_code && sector==65535U && stops==1);
    reset();size=0;bench_cmd_file(4,file);assert(!exit_code && closes==2 && strstr(text,"2 reps 0 reads 0 bytes"));
}
#ifdef BENCH_Z80_TEST
void system_main(void) {run();bench_test_finished=1;bench_test_stop();}
#else
int main(void) {run();puts("PASS: BENCH wide totals, overflow, LBA boundary, errors and cancellation cleanup");return 0;}
#endif
