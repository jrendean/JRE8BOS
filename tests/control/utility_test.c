#include "sys_util.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef UTILITY_Z80_TEST
volatile unsigned int utility_test_failure;
volatile unsigned char utility_test_finished;
void utility_test_stop(void){for(;;){}}
#undef assert
#define assert(e) do {if(!(e)){utility_test_failure=__LINE__;utility_test_stop();}} while(0)
#endif
static void run(void) {
    char empty[1]={0},one[2]={'A',0},pair[3]={'A','B',0},text[]="abca";
    unsigned char byte=0x55;unsigned int word=0x1234;
    char tokens[]=" \thelp\tsector  ignored",blank[]=" \t ";char* args[2];
    assert(sys_tokenize(tokens,args,2)==2);
    assert(!strcmp(args[0],"help") && !strcmp(args[1],"sector"));
    assert(sys_tokenize(blank,args,2)==0);
    assert(sys_tokenize(empty,args,0)==0);
    assert(!sys_parse_hex_byte(empty,&byte) && byte==0x55);
    assert(!sys_parse_hex_byte(one,&byte) && byte==0x55);
    assert(!sys_parse_hex_word(pair,&word) && word==0x1234);
    assert(sys_parse_hex_word("aBcD",&word) && word==0xABCD);
    assert(sys_parse_number_arg("65535",&word) && word==65535U);
    assert(!sys_parse_number_arg("65536",&word) && word==65535U);
    assert(!sys_parse_number_arg("$10000",&word));
    assert(sys_strchr(text,'a')==text && sys_strchr(text,'c')==text+2);
    assert(sys_strchr(text,0)==text+strlen(text));
    assert(sys_strchr(empty,0)==empty && !sys_strchr(text,'x'));
}
#ifdef UTILITY_Z80_TEST
void system_main(void){run();utility_test_finished=1;utility_test_stop();}
#else
int main(void){run();puts("PASS: short hex strings, overflow guards and string terminators");return 0;}
#endif
