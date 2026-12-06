#include "sys_util.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef PATH_Z80_TEST
volatile unsigned int path_test_failure;
volatile unsigned char path_test_finished;
void path_test_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { path_test_failure=__LINE__; path_test_stop(); } } while(0)
#endif
static const char* const cases[][3] = {
    {"", "", ""}, {"", "/", ""}, {"", "///foo\\\\Bar/", "foo/Bar"},
    {"", "./foo/../Bar", "Bar"}, {"", "../../foo", "foo"},
    {"a/b", "../C", "a/C"}, {"a/b", "../../..", ""},
    {"a/b", "./../c/./d", "a/c/d"}, {"a", "foo.../..x", "a/foo.../..x"},
    {"a/b/..", "C", "a/C"}, {"", "*.bas", "*.bas"},
    {"a", "b/../c", "a/c"}, {"", "a/../b/..", ""}
};
static void run(void) {
    char buffer[66]; unsigned int i, capacity, n;
    unsigned char ok;
    for(i=0; i<sizeof cases/sizeof cases[0]; ++i) {
        assert(sys_path_normalize(buffer, sizeof buffer, cases[i][0], cases[i][1]));
        assert(!strcmp(buffer, cases[i][2]));
        for(capacity=0; capacity<20; ++capacity) {
            memset(buffer, 0x5A, sizeof buffer);
            ok=sys_path_normalize(buffer+1, capacity, cases[i][0], cases[i][1]);
            assert(buffer[0]==0x5A);
            for(n=capacity+1; n<sizeof buffer; ++n) assert(buffer[n]==0x5A);
            if(!capacity) assert(!ok);
            else if(ok) assert(!strcmp(buffer+1, cases[i][2]));
            else assert(!buffer[1]);
        }
    }
    assert(sys_path_normalize(buffer, sizeof buffer, 0, "x") && !strcmp(buffer, "x"));
    assert(sys_path_normalize(buffer, sizeof buffer, "x", 0) && !strcmp(buffer, "x"));
}
#ifdef PATH_Z80_TEST
void system_main(void) { run(); path_test_finished=1; path_test_stop(); }
#else
int main(void) { run(); puts("PASS: shared lexical paths, case, dot segments and bounded output"); return 0; }
#endif
