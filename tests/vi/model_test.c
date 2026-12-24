#include "../../src/apps/os/vi/vi.h"
#include <stdio.h>
#include <string.h>
static unsigned char history[APP_EDITOR_WORK_BYTES];
static unsigned char storage[VI_CAPACITY],reference[512],fail_read,fail_write,fail_history;
static vi_state state;
static unsigned int transfers;
volatile unsigned int vi_test_failure;
volatile unsigned char vi_test_finished;
#define CHECK(c) do { if(!(c)) { vi_test_failure=__LINE__; return; } } while(0)
static unsigned char transfer(void* context,unsigned int at,unsigned char* data,unsigned int n,unsigned char write) {
    (void)context;
    ++transfers;
    if(at>VI_CAPACITY || n>VI_CAPACITY-at || (write?fail_write:fail_read)) return 0;
    if(write) memcpy(storage+at,data,n); else memcpy(data,storage+at,n);
    return 1;
}
static unsigned char work_transfer(void* context,unsigned int at,unsigned char* data,unsigned int n,unsigned char write) {
    (void)context;if(fail_history) return 0;if(at>sizeof history || n>sizeof history-at) return 0;
    if(write) memcpy(history+at,data,n);else memcpy(data,history+at,n);return 1;
}
static void reset(void) {
    memset(&state,0,sizeof state); fail_read=fail_write=fail_history=0;
    state.other.object=255;state.work=work_transfer;
    app_text_init(&state.text,VI_CAPACITY,transfer,0);
}
static unsigned char keys(const char* text) {
    unsigned char result=0;
    while(*text) result=vi_key(&state,(unsigned char)*text++);
    return result;
}
static void test(void) {
    unsigned int i,n=0,at,seed=19,left_transfers,right_transfers;
    reset(); CHECK(keys("iONE\nTWO\nTHREE\033")==VI_EDIT);
    CHECK(state.dirty && !state.insert && app_text_length(&state.text)==13);
    keys("gll"); CHECK(state.cursor==2);
    vi_key(&state,259); CHECK(state.cursor==6);
    vi_key(&state,256); CHECK(state.cursor==5); /* Left must not also move up. */
    keys("k"); CHECK(state.cursor==1);
    CHECK(keys(":q\r")==VI_EDIT && state.message[0]);
    CHECK(keys(":w\r")==VI_SAVE && !state.quit_after_save);
    CHECK(keys(":wq\r")==VI_SAVE && state.quit_after_save);
    CHECK(keys(":q!\r")==VI_QUIT);
    keys("gdd"); CHECK(app_text_length(&state.text)==9 && app_text_get(&state.text,0)=='T');
    keys("OABC\033"); CHECK(app_text_get(&state.text,3)=='\n');
    keys("gxiZ\bQ\003"); CHECK(!state.insert && app_text_get(&state.text,0)=='Q');
    reset(); CHECK(keys(":q\r")==VI_QUIT);
    /* Independent expected bytes exercise the shared transactions, not their
     * implementation helpers. History slots are smaller in this fixture. */
    reset();keys("iABAB\nTAIL\033");keys("u");CHECK(app_text_length(&state.text)==0 && !state.dirty);
    keys("iABAB\nTAIL\033g/AB\r");CHECK(state.cursor==2);
    keys("n");CHECK(state.cursor==0);keys("N");CHECK(state.cursor==2);
    keys("?TAIL\r");CHECK(state.cursor==5);keys("/absent\r");CHECK(state.cursor==5);
    keys("G");CHECK(state.cursor==9);keys("1G");CHECK(state.cursor==0);
    keys("2x");CHECK(app_text_length(&state.text)==7 && app_text_get(&state.text,0)=='A');
    keys("u");CHECK(app_text_length(&state.text)==9 && app_text_get(&state.text,1)=='B');
    keys("\"ayyG\"ap");CHECK(app_text_length(&state.text)==15 && app_text_get(&state.text,9)=='\n');
    keys("u");CHECK(app_text_length(&state.text)==9);
    keys(":saveas OTHER.TXT\r");CHECK(!strcmp(state.requested,"OTHER.TXT") && !state.quit_after_save);
    keys(":e TWO.TXT\r");CHECK(!strcmp(state.requested,"TWO.TXT"));
    state.object=2;strcpy(state.path,"ONE.TXT");state.cursor=3;state.dirty=1;
    state.top=17;state.left=22;state.loaded=1;state.load_error=2;state.text.fault=1;
    app_editor_adopt(&state,3,"TWO.TXT");CHECK(state.slot==1 && state.other.cursor==3 && !state.dirty);
    CHECK(state.other.top==17 && state.other.left==22 && state.other.loaded==1 && state.other.load_error==2 && state.other.fault==1);
    CHECK(!state.top && !state.left && !state.loaded && !state.load_error && !state.text.fault);
    state.top=91;state.left=92;state.loaded=3;state.load_error=4;state.text.fault=1;
    state.cursor=2;state.dirty=1;CHECK(app_editor_switch(&state));
    CHECK(state.slot==0 && state.cursor==3 && state.dirty && state.other.cursor==2);
    CHECK(state.top==17 && state.left==22 && state.loaded==1 && state.load_error==2 && state.text.fault==1);
    CHECK(state.object==2 && !strcmp(state.path,"ONE.TXT") && state.other.object==3 && !strcmp(state.other.path,"TWO.TXT"));
    CHECK(state.other.top==91 && state.other.left==92 && state.other.loaded==3 && state.other.load_error==4 && state.other.fault==1);
    CHECK(keys(":q\r")==VI_EDIT);state.dirty=state.other.dirty=0;CHECK(keys(":q\r")==VI_QUIT);
    app_editor_close(&state);CHECK(state.object==3 && state.other.object==255);
    reset();for(i=0;i<APP_EDITOR_SLOT_BYTES+1;++i) CHECK(app_editor_insert(&state,'X'));
    keys("\033g999x");CHECK(app_text_length(&state.text)==APP_EDITOR_SLOT_BYTES+1);
    CHECK(!state.reg_length[0]); /* Rejected before any deletion. */
    reset();keys("iABCD\033g2x");state.dirty=0;state.undo.dirty=1;fail_history=1;
    CHECK(!app_editor_undo_change(&state) && state.dirty && app_text_length(&state.text)==2);
    /* Random edits and relocations exercise overlap at narrow gaps. */
    app_text_init(&state.text,256,transfer,0);
    for(i=0;i<1200;++i) {
        seed=(unsigned int)(seed*109U+89U); at=n?seed%(n+1):0;
        if((seed&3) && n<256) {
            memmove(reference+at+1,reference+at,n-at); reference[at]=(unsigned char)(32+seed%95);
            CHECK(app_text_insert(&state.text,at,reference[at])); ++n;
        } else if(at<n) {
            CHECK(app_text_delete(&state.text,at,1)); memmove(reference+at,reference+at+1,n-at-1); --n;
        } else CHECK(app_text_move_gap(&state.text,at));
        CHECK(app_text_length(&state.text)==n);
        for(at=0;at<n;++at) CHECK(app_text_get(&state.text,at)==reference[at]);
    }
    /* Near-full documents must move in scratch chunks, not gap-size chunks.
     * Verify all bytes against a separate flat representation in both directions. */
    reset(); app_text_init(&state.text,256,transfer,0);
    for(i=0;i<255;++i) {
        reference[i]=(unsigned char)(32+i%95);
        CHECK(app_text_insert(&state.text,i,reference[i]));
    }
    transfers=0; CHECK(app_text_move_gap(&state.text,0)); left_transfers=transfers;
    for(i=0;i<255;++i) CHECK(app_text_get(&state.text,i)==reference[i]);
    transfers=0; CHECK(app_text_move_gap(&state.text,255)); right_transfers=transfers;
    for(i=0;i<255;++i) CHECK(app_text_get(&state.text,i)==reference[i]);
#ifndef _Z80
    printf("VI one-byte gap: left %u, right %u storage calls (255 bytes each)\n",left_transfers,right_transfers);
#endif
    CHECK(left_transfers==8 && right_transfers==8);
    reset();
    for(i=0;i<VI_CAPACITY;++i) CHECK(app_text_insert(&state.text,i,(unsigned char)('A'+i%26)));
    CHECK(!app_text_insert(&state.text,0,'!') && app_text_length(&state.text)==VI_CAPACITY);
    CHECK(app_text_delete(&state.text,16383,1)); CHECK(app_text_insert(&state.text,16383,'!'));
    CHECK(app_text_get(&state.text,16383)=='!' && app_text_get(&state.text,16384)=='A'+16384%26);
    CHECK(app_text_move_gap(&state.text,VI_CAPACITY));
    CHECK(storage[16383]=='!' && storage[VI_CAPACITY-1]=='A'+(VI_CAPACITY-1)%26);
    reset(); CHECK(app_text_insert(&state.text,0,'X'));
    fail_write=1; CHECK(!app_text_insert(&state.text,0,'Y') && state.text.fault);
    fail_write=0; CHECK(app_text_length(&state.text)==1 && app_text_get(&state.text,0)=='X');
    fail_read=1; state.text.cache_size=0; CHECK(app_text_get(&state.text,0)==-1);
    vi_test_finished=1;
}
void vi_test_stop(void) {}
#ifdef _Z80
void system_main(void) { test(); vi_test_stop(); }
#else
int main(void) {
    test(); vi_test_stop();
    if(vi_test_failure) { printf("VI failure at %u\n",vi_test_failure); return 1; }
    puts("PASS: VI modes, commands, dirty protection, gap edits, bank boundary/capacity and I/O failures"); return 0;
}
#endif
