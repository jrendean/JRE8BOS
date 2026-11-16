#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_common.h"
#include "app_control.h"
#include "app_status.h"

#ifdef TEST_MOVE
#define COMMAND "MOVE"
#else
#define COMMAND "COPY"
#endif
/* Keep both fake-operation branches live under SDCC without constant-condition
 * warnings; the production command is still compiled separately for each test. */
static volatile unsigned char is_move;
#define IS_MOVE is_move
#ifdef FILE_Z80_TEST
volatile unsigned int file_test_failure;
volatile unsigned char file_test_finished;
void file_test_stop(void) { file_test_finished = 1; for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { file_test_failure = __LINE__; file_test_finished = 1; file_test_stop(); } } while (0)
#endif

void transient_main(void);
static unsigned char mode, pending, wrong_sent, ctrl_reads, messages, exit_calls, exit_code;
static unsigned char source[3], destination[3], contents[3], copies, committed, deleted;
static unsigned char deleted_dest, directory, dir_index, dir_closes, phase, errors;
static fat_status_t last_error;
static unsigned char batch(void) { return mode == 3 || mode == 4 || mode == 5 || mode == 9 || mode == 10; }
static unsigned char overwrite(void) { return mode == 6 || mode == 11; }
void bdos_console_putc(char c) { (void)c; }
void bdos_console_puts(const char* text) {
    if (strcmp(text, COMMAND ": aborted\n") == 0) messages++;
}
void bdos_exit(unsigned char code) { exit_calls++; exit_code = code; }
void bdos_exit_success(void) { bdos_exit(0); }
void app_print_fat_error(const char* command, const char* path, fat_status_t status) {
    (void)path;
    assert(strcmp(command, COMMAND) == 0);
    errors++; last_error = status;
}
static unsigned char poll(os_input_event_t* event) {
    /* In particular, never poll between overwrite deletion and retry or between
     * MOVE's successful copy and its source deletion. */
    assert(phase == 0);
    if (mode == 9 && !wrong_sent) {
        wrong_sent = 1;
        event->type = INPUT_ADAPTER_MSG_KEY_CHAR; event->device = 1;
        event->value_lo = 3; event->value_hi = 0;
        return 1;
    }
    if (!pending) return 0;
    pending = 0; ctrl_reads++;
    event->type = INPUT_ADAPTER_MSG_KEY_CHAR; event->device = 0;
    event->value_lo = 3; event->value_hi = 0;
    return 1;
}
static int args(char* buffer, char* argv[], int capacity) {
    unsigned char i = 1;
    (void)buffer; assert(capacity == 4);
    argv[0] = (char*)COMMAND;
    if (overwrite()) argv[i++] = (char*)"/y";
    argv[i++] = (char*)(batch() ? "src/*.BIN" : "src/A.BIN");
    argv[i++] = (char*)(batch() ? "dst" : "dst/A.BIN");
    return i;
}
static void strcopy(char* out, const char* in, unsigned int max) {
    assert(strlen(in) < max); strcpy(out, in);
}
static unsigned char drive(const char* path) { (void)path; return 1; }
static const char* strip_drive(const char* path) { return path; }
static unsigned char normalize(const char* path, char* out, unsigned int max) {
    strcopy(out, path, max); return 1;
}
static unsigned char split(const char* path, char* dir, unsigned int dir_max,
                            char* pattern, unsigned int pattern_max) {
    assert(strcmp(path, "src/*.BIN") == 0);
    strcopy(dir, "src", dir_max); strcopy(pattern, "*.BIN", pattern_max); return 1;
}
static unsigned char join(char* out, unsigned int max, const char* dir, const char* leaf) {
    assert(strlen(dir) + strlen(leaf) + 1 < max);
    strcpy(out, dir); strcat(out, "/"); strcat(out, leaf); return 1;
}
static unsigned char wildcard(const char* path) { return strchr(path, '*') != 0; }
static unsigned char matches(const char* pattern, const char* leaf) {
    (void)leaf; assert(strcmp(pattern, "*.BIN") == 0); return 1;
}
static fat_status_t dir_open(const char* path) {
    /* Match the OS: even an unsuccessful open invalidates the current cursor. */
    directory = 0;
    if (strcmp(path, "dst") == 0) { directory = 1; return FAT_OK; }
    if (strcmp(path, "src") == 0) { directory = 2; dir_index = 0; return FAT_OK; }
    return FAT_ERR_NOTFOUND;
}
static fat_status_t dir_read(os_file_info_t* info, unsigned char* found) {
    assert(directory == 2);
    *found = dir_index < 3;
    if (!*found) return FAT_OK;
    memset(info, 0, sizeof(*info));
    strcpy(info->filename, "A.BIN"); info->filename[0] += dir_index++;
    if (mode == 5 || mode == 10) pending = 1;
    if (mode == 10) info->is_dir = 1;
    return FAT_OK;
}
static void dir_close(void) { assert(directory != 0); directory = 0; dir_closes++; }
static unsigned char file_index(const char* path) {
    unsigned char index;
    assert(strlen(path) == 9 && path[3] == '/');
    index = (unsigned char)(path[4] - 'A'); assert(index < 3);
    return index;
}
fat_status_t app_fat_copy_file_new(const char* src, const char* dst) {
    unsigned char i = file_index(src);
    assert(file_index(dst) == i && source[i]);
    if (batch()) assert(directory == 2);
    copies++;
    if (overwrite() && destination[i]) { assert(phase == 0); phase = 1; return FAT_ERR_EXISTS; }
    assert(!destination[i] && (phase == 0 || phase == 2));
    if (mode == 7 || mode == 12 || (mode == 8 && !IS_MOVE)) {
        if (mode == 7) pending = 1;
        phase = 0;
        return mode == 12 ? FAT_ERR_DENIED : FAT_ERR_READ;
    }
    destination[i] = 1; contents[i] = (unsigned char)(10 + i); committed++;
    if (mode == 2 || mode == 4 || mode == 9) pending = 1;
    phase = IS_MOVE ? 3 : 0;
    return FAT_OK;
}
fat_status_t app_fat_delete_file_zero(const char* path) {
    unsigned char i = file_index(path);
    if (strncmp(path, "dst/", 4) == 0) {
        assert(phase == 1 && destination[i]);
        destination[i] = 0; deleted_dest++; phase = 2;
        if (mode == 6) pending = 1;
    } else {
        assert(IS_MOVE && phase == 3 && source[i] && destination[i]);
        phase = 0;
        if (mode == 8) return FAT_ERR_READ;
        source[i] = 0; deleted++;
    }
    return FAT_OK;
}
static void run(void) {
    unsigned char i, expected, cancelled;
#ifdef TEST_MOVE
    is_move = 1;
#endif
    for (i = 0; i < 3; i++) source[i] = 1;
    if (overwrite()) { destination[0] = 1; contents[0] = 99; }
    if (mode == 0) pending = 1;
    os->get_args = args; os->input_poll = poll;
    os->strcopy = strcopy; os->has_wildcard = wildcard; os->wildcard_match = matches;
    os->path_is_current_drive = drive; os->path_strip_current_drive = strip_drive;
    os->path_normalize = normalize; os->path_split_dir_pattern = split; os->path_join = join;
    os->dir_open = dir_open; os->dir_read = dir_read; os->dir_close = dir_close;
    transient_main();
    cancelled = mode == 0 || mode == 2 || mode == 4 || mode == 5 || mode == 6 || mode == 7 || mode == 9 || mode == 10;
    assert(exit_calls == 1 && exit_code == (cancelled || mode == 8 || mode == 12 ? 1 : 0));
    assert(ctrl_reads == cancelled && messages == cancelled && app_control_aborted() == cancelled);
    assert(directory == 0 && phase == 0);
    assert(dir_closes == (batch() ? 2 : 0));
    expected = mode == 0 || mode == 5 || mode == 7 || mode == 10 || mode == 12 || (mode == 8 && !IS_MOVE) ? 0 : mode == 3 ? 3 : 1;
    assert(committed == expected);
    assert(deleted == (IS_MOVE && mode != 8 ? expected : 0));
    if (overwrite()) assert(copies == 2 && deleted_dest == 1 && contents[0] == 10);
    assert(errors == (mode == 7 || mode == 8 || mode == 12 ? 1 : 0));
    if (errors) assert(last_error == (mode == 12 ? FAT_ERR_DENIED : FAT_ERR_READ));
    for (i = 0; i < 3; i++) {
        assert(destination[i] == (i < expected));
        if (i < expected) assert(contents[i] == 10 + i);
        assert(source[i] == !(IS_MOVE && mode != 8 && i < expected));
    }
}
#ifdef FILE_Z80_TEST
void system_main(void) {
    mode = *((volatile unsigned char*)0xF000);
    run(); file_test_finished = 1; file_test_stop();
}
#else
int main(int argc, char** argv) {
    assert(argc == 2);
    mode = (unsigned char)(argv[1][0] - '0');
    if (argv[1][1]) mode = 10 + (unsigned char)(argv[1][1] - '0');
    assert(mode <= 12); run(); puts(COMMAND " boundary checks passed"); return 0;
}
#endif
