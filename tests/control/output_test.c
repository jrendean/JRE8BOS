#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_common.h"
#ifdef FOLLOWUP_Z80_TEST
volatile unsigned int followup_failure;
volatile unsigned char followup_finished;
void followup_stop(void) { for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { followup_failure=__LINE__; followup_finished=1; followup_stop(); } } while (0)
#endif

void transient_main(void);
static unsigned char mode, reads, closes, exit_code, exits, errors, aborted;
static unsigned int printed;
void bdos_console_putc(char c) { (void)c; ++printed; }
void bdos_console_puts(const char* s) {
    if (strstr(s, "aborted")) ++aborted;
}
void bdos_exit(unsigned char code) { exit_code = code; ++exits; }
void bdos_exit_success(void) { bdos_exit(0); }
void app_print_fat_error(const char* cmd, const char* path, fat_status_t status) {
    (void)cmd; (void)path; assert(status != FAT_OK); ++errors;
}
static int args(char* b, char** v, int n) {
    (void)b; (void)n; v[0] = (char*)"OUTPUT";
    v[1] = (char*)(mode >= 5 && mode <= 7 ? "@1" : "TEST.TXT");
    return 2;
}
static unsigned char poll(os_input_event_t* e) {
    if (mode != 1 && mode != 2 && mode != 6) return 0;
    if (mode != 2 && reads == 0) return 0;
    e->type = INPUT_ADAPTER_MSG_KEY_CHAR; e->device = 0;
    e->value_lo = 3; e->value_hi = 0; return 1;
}
static fat_status_t open_file(const char* path, unsigned char* h) {
    (void)path; *h = 2; return mode == 4 ? FAT_ERR_NOTFOUND : FAT_OK;
}
static void close_file(unsigned char h) { assert(h == 2); ++closes; }
static fat_status_t read_file(unsigned char h, unsigned char* b,
    unsigned int n, unsigned int* count) {
    assert(h == 2); ++reads;
    if (mode == 3 && reads == 2) return FAT_ERR_READ;
    *count = mode == 8 || reads > 2 ? 0 : n;
    memset(b, 'a', *count); return FAT_OK;
}
static unsigned char object_get(unsigned char id, memory_bank_object_info_t* o) {
    assert(id == 1); o->size = 192;
    return mode == 7 ? MEMORY_BANK_NOT_FOUND : MEMORY_BANK_OK;
}
static unsigned char object_read(unsigned char id, unsigned int offset,
    unsigned char* b, unsigned int n, unsigned int* count) {
    assert(id == 1 && offset == (unsigned int)reads * 64); ++reads;
    memset(b, 'b', n); *count = n; return MEMORY_BANK_OK;
}
static int parse(const char* s, unsigned char* v) {
    assert(strcmp(s,"1") == 0); *v = 1; return 1;
}
static void hex8(unsigned char v) { (void)v; }
static void hex16(unsigned int v) { (void)v; }
#ifdef FOLLOWUP_Z80_TEST
void system_main(void) {
    mode = *((volatile unsigned char*)0xF000);
#else
int main(int argc, char** argv) {
    assert(argc == 2); mode = (unsigned char)atoi(argv[1]);
#endif
    os->get_args = args; os->input_poll = poll;
    os->file_open_read = open_file; os->file_read = read_file; os->file_close = close_file;
    os->mem_bank_object_get = object_get; os->mem_bank_object_read = object_read;
    os->parse_number_u8_arg = parse; os->console_put_hex8 = hex8; os->console_put_hex16 = hex16;
    transient_main();
    assert(exits == 1);
    assert(exit_code == (mode == 1 || mode == 2 || mode == 3 || mode == 4 || mode == 6 || mode == 7));
    assert(closes == (mode == 4 || (mode >= 5 && mode <= 7) ? 0 : 1));
    if (mode == 1 || mode == 6) assert(reads == 1 && aborted == 1 && printed != 0);
    if (mode == 2) assert(reads == 0 && aborted == 1);
    if (mode == 3) assert(reads == 2 && errors == 1 && !aborted);
    if (mode == 4) assert(reads == 0 && errors == 1);
    if (mode == 5) assert(reads == 3 && !aborted);
    if (mode == 8) assert(reads == 1 && printed == 0);
#ifdef FOLLOWUP_Z80_TEST
    followup_finished=1; followup_stop();
#else
    puts("output cleanup test passed"); return 0;
#endif
}
