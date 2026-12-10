#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint8_t* pixels;uint8_t count,ink,row;} fill_work;
static uint8_t storage[1024];
static fill_work w;
#ifdef _Z80
uint8_t* fill_dense_probe(fill_work*) __z88dk_fastcall;
uint8_t* fill_even_probe(fill_work*) __z88dk_fastcall;
#else
static uint8_t* fill_dense_probe(fill_work* p) {memset(p->pixels,p->ink,p->count);return p->pixels+p->count;}
static uint8_t* fill_even_probe(fill_work* p) {uint8_t i;for(i=0;i<p->count;++i)if(!((i+p->row)&1))p->pixels[i]=p->ink;return p->pixels+p->count;}
#endif
#ifdef FILL_Z80_TEST
volatile unsigned int fill_test_failure;
volatile unsigned char fill_test_finished;
void fill_test_stop(void) {for(;;) {}}
#undef assert
#define assert(e) do {if(!(e)){fill_test_failure=__LINE__;fill_test_stop();}}while(0)
#endif
static void run(void) {
    static const uint8_t offsets[]={0,1,2,110,111,112,127,128,254,255};
    uint8_t n,count,kind;uint16_t j;uint8_t* base;uint8_t* end;
    /* One full guard page on either side; exercise page ends and every length. */
    base=(uint8_t*)(((uint16_t)storage+255)&0xFF00);
    for(n=0;n<sizeof offsets;++n) for(count=1;count<=144;++count) for(kind=0;kind<3;++kind) {
        memset(storage,0xA5,sizeof storage);
        w.pixels=base+offsets[n];w.count=count;w.ink=0x3C;w.row=kind==2;
        end=kind?fill_even_probe(&w):fill_dense_probe(&w);
        assert(end==w.pixels+count);
        for(j=0;j<sizeof storage;++j) {
            uint8_t* p=storage+j;
            uint8_t painted=p>=w.pixels && p<end && (!kind || !(((uint16_t)(p-w.pixels)+w.row)&1));
            assert(*p==(painted?0x3C:0xA5));
        }
    }
}
#ifdef FILL_Z80_TEST
void system_main(void) {run();fill_test_finished=1;fill_test_stop();}
#else
int main(void) {run();puts("PASS: dense/even leaves, every length, page boundaries, endpoints and guards");return 0;}
#endif
