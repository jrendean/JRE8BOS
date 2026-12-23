#include "jre8emu/avr.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while(0)
static emu_avr avr;
static void opcode(unsigned at,unsigned value)
{ avr.flash[at*2]=(uint8_t)value; avr.flash[at*2+1]=(uint8_t)(value>>8); }
static int signed_byte(unsigned x) { return x<128?(int)x:(int)x-256; }
static void arithmetic(void)
{
    static const unsigned ops[]={0x0c00,0x1c00,0x1800,0x0800,0x1400,0x0400};
    unsigned op,x,y,c,z,count=0;
    emu_avr_init(&avr);
    for(op=0;op<6;++op) {
        opcode(0,ops[op]|0x301); /* r16,r17 */
        for(x=0;x<256;++x) for(y=0;y<256;++y) for(c=0;c<2;++c) for(z=0;z<2;++z) {
            bool sub=op>=2,chain=op==3 || op==5;
            unsigned carry=op==1 || chain?c:0;
            int raw=sub?(int)x-(int)y-(int)carry:(int)(x+y+carry);
            int low=sub?(int)(x%16)-(int)(y%16)-(int)carry:(int)(x%16+y%16+carry);
            int signed_result=sub?signed_byte(x)-signed_byte(y)-(int)carry:signed_byte(x)+signed_byte(y)+(int)carry;
            unsigned result=(unsigned)raw&255;
            bool overflow=signed_result< -128 || signed_result>127,negative=(result&128)!=0;
            unsigned flags=0xc0|(overflow?8:0)|(negative?4:0)|(overflow!=negative?16:0)|
                (sub?raw<0:raw>255)|(sub?(low<0?32:0):(low>15?32:0))|
                (!result && (!chain || z)?2:0);
            avr.pc=0; avr.cycle=0; avr.data[16]=(uint8_t)x; avr.data[17]=(uint8_t)y;
            avr.data[0x5f]=(uint8_t)(0xc0|c|(z*2));
            CHECK(emu_avr_step(&avr)==EMU_OK);
            if(avr.data[16]!=(op>=4?x:result) || avr.data[0x5f]!=flags) {
                fprintf(stderr,"AVR op=%u x=%u y=%u c=%u z=%u result=%u/%u flags=%02x/%02x\n",
                    op,x,y,c,z,avr.data[16],op>=4?x:result,avr.data[0x5f],flags); exit(1);
            }
            CHECK(avr.pc==1 && avr.cycle==1 && avr.data[17]==y); ++count;
        }
    }
    printf("PASS: %u independent AVR arithmetic/register/flag cases\n",count);
}
static void control(void)
{
    emu_avr_init(&avr);
    opcode(0,0x1000); /* CPSE r0,r0 skips two-word STS. */
    opcode(1,0x9200); opcode(2,0x0060);
    opcode(3,0xd001); /* RCALL word 5, return word 4. */
    opcode(4,0x0000); opcode(5,0x9508);
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==3 && avr.cycle==3);
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==5 && avr.cycle==6);
    CHECK(avr.data[0x25f]==4 && avr.data[0x25e]==0 && avr.data[0x5d]==0x5d);
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==4 && avr.cycle==10 && avr.data[0x5d]==0x5f);
    /* Enabling interrupts defers dispatch until the next instruction finishes. */
    emu_avr_init(&avr); opcode(0,0x9478); opcode(1,0x0000);
    avr.data[0x5a]=32; avr.data[0x5b]=16;
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==1);
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==2);
    CHECK(emu_avr_step(&avr)==EMU_OK && avr.pc==2 && avr.cycle==6 && !(avr.data[0x5f]&128));
    CHECK(!(avr.data[0x5a]&32));
    emu_avr_init(&avr); avr.data[0x42]=1; emu_avr_drive(&avr,1,0,false);
    CHECK(avr.data[0x5a]&32); emu_avr_write(&avr,0x5a,32); CHECK(!avr.data[0x5a]);
    emu_avr_write(&avr,0x37,4); emu_avr_write(&avr,0x38,0); CHECK(!(avr.data[0x36]&4));
    emu_avr_write(&avr,0x36,4); CHECK(avr.data[0x36]&4);
    emu_avr_init(&avr); opcode(0,0xffff);
    CHECK(emu_avr_step(&avr)==EMU_UNIMPLEMENTED && !avr.pc && !avr.cycle);
    emu_avr_init(&avr); emu_avr_write(&avr,608,0); CHECK(avr.fault==EMU_UNMAPPED);
}
int main(void) { arithmetic(); control(); puts("PASS: AVR skip/call/stack/PCINT/SEI/GPIO/fault boundaries"); return 0; }
