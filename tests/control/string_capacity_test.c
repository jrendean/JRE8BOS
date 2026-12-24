#include "sys_util.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef STRINGS_Z80_TEST
volatile unsigned int strings_test_failure;
volatile unsigned char strings_test_finished;
void strings_test_stop(void) { for (;;) {} }
#undef assert
#define assert(e) do { if (!(e)) { strings_test_failure=__LINE__;strings_test_stop(); } } while(0)
#endif

static char a[1030], b[1030];
static void run(void) {
    unsigned int i,j;int expected;char out[8];
    /* Exact result across all unsigned-byte pairs, including high-bit chars. */
    a[1]=b[1]=0;
    for(i=0;i<256;++i) for(j=0;j<256;++j) {
        a[0]=(char)i;b[0]=(char)j;expected=(int)i-(int)j;
        assert(sys_strcmp(a,b)==expected);
    }
    for(i=0;i<1029;++i) a[i]=b[i]='A';
    a[1029]=b[1029]=0;
    assert(sys_strlen(a)==1029 && sys_strlen(a+7)==1022);
    assert(sys_strcmp(a,b)==0);
    b[1028]=(char)255;assert(sys_strcmp(a,b)==65-255);
    a[1028]='X';assert(sys_strchr(a,'X')==a+1028);
    assert(sys_strchr(a,0)==a+1029 && !sys_strchr(a,'?'));
    for(i=0;i<256;++i) {
        a[0]=(char)i;a[1]=0;
        assert(sys_strchr(a,(char)i)==a);
        assert(sys_strchr(a,0)==a+(i!=0));
        assert(sys_strlen(a)==(i!=0));
    }
    memset(out,'!',sizeof out);assert(sys_strncpy(out,"ab",5)==out);
    assert(!memcmp(out,"ab\0\0\0!!",7));
    sys_strcopy(out,"longer",4);assert(!strcmp(out,"lon"));
    sys_strcopy(out,"x",0);assert(!strcmp(out,"lon"));
    assert(sys_wildcard_match("A*?Z","a123z"));
    assert(!sys_wildcard_match("A?Z","a123z"));
}
#ifdef STRINGS_Z80_TEST
void system_main(void) {run();strings_test_finished=1;strings_test_stop();}
#else
int main(void) {run();puts("PASS: exact byte differences, page-spanning strings and C ABI");return 0;}
#endif
