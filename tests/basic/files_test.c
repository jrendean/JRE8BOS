#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../src/apps/os/basic/basic_runtime.h"
#undef putc

/* Exercise the production body against an ordinary OS vector table, without
 * mapping its physical address into the native host process. */
static os_vector_table_t files_os;
#undef os
#define os (&files_os)
#include "../../src/apps/os/basic/basic_files.c"

static basic_runtime runtime;
static char output[80];
static unsigned char used,opened,opens,closes,reads,position,count,open_error,read_error,cancel_at,checks;
static void put(char c) { assert(used+1<sizeof output); output[used++]=c; output[used]=0; }
static void puts_mock(const char* p) { while(*p) put(*p++); }
static unsigned char cancel(void) { return (unsigned char)(++checks==cancel_at); }
static fat_status_t open_mock(const char* path) {
    assert(!opened && !strcmp(path,".")); ++opens;
    if(open_error) return FAT_ERR_NOTFOUND;
    opened=1; return FAT_OK;
}
static fat_status_t read_mock(os_file_info_t* entry,unsigned char* found) {
    assert(opened); ++reads;
    if(reads==read_error) return FAT_ERR_READ;
    *found=(unsigned char)(position<count);
    if(*found) {
        strcpy(entry->filename,position?"SUB":"FIRST.BAS"); entry->is_dir=position;
        ++position;
    }
    return FAT_OK;
}
static void close_mock(void) { assert(opened); opened=0; ++closes; }
static void reset(void) {
    assert(!opened); memset(&runtime,0,sizeof runtime); output[0]=0;
    used=opens=closes=reads=position=open_error=read_error=checks=0; count=2; cancel_at=255;
    runtime.interpreter.host.putc=put; runtime.interpreter.host.cancel=cancel;
}
int main(void) {
    files_os.dir_open=open_mock; files_os.dir_read=read_mock;
    files_os.dir_close=close_mock; files_os.console_puts=puts_mock;
    reset(); basic_files(&runtime.interpreter,".");
    assert(!runtime.interpreter.error && closes==1 && reads==3 && !strcmp(output,"FIRST.BAS\nSUB/\n"));
    reset(); count=0; basic_files(&runtime.interpreter,".");
    assert(!runtime.interpreter.error && closes==1 && reads==1 && !used);
    reset(); open_error=1; basic_files(&runtime.interpreter,".");
    assert(runtime.interpreter.error==BASIC_IO && opens==1 && !reads && !closes);
    reset(); read_error=2; basic_files(&runtime.interpreter,".");
    assert(runtime.interpreter.error==BASIC_IO && closes==1 && !strcmp(output,"FIRST.BAS\n"));
    reset(); cancel_at=1; basic_files(&runtime.interpreter,".");
    assert(runtime.interpreter.error==BASIC_BREAK && closes==1 && !reads);
    reset(); cancel_at=2; basic_files(&runtime.interpreter,".");
    assert(runtime.interpreter.error==BASIC_BREAK && closes==1 && reads==1);
    reset(); runtime.graphics=1; basic_files(&runtime.interpreter,".");
    assert(runtime.interpreter.error==BASIC_UNSUPPORTED && !opens && !closes);
    reset(); basic_files(&runtime.interpreter,"."); assert(!runtime.interpreter.error && closes==1);
    puts("PASS: BASIC FILES directory listing, errors, cancellation and cursor cleanup"); return 0;
}
