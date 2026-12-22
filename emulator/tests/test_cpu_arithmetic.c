#include "jre8emu/cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Independent integer/decimal oracles. Do not include upstream CPU headers or
 * reuse their flag helpers here. Specifications, scope and exclusions are in
 * docs/CPU_CONFORMANCE.md. Programs execute through the public bus adapter;
 * registers are established by instructions, never private state injection. */
static uint8_t memory[65536];

static emu_cpu_state execute(emu_cpu *cpu)
{
    emu_cpu_inputs inputs={0};
    unsigned tick;
    emu_cpu_restart(cpu);
    for(tick=1;tick<=128;++tick) {
        emu_cpu_cycle cycle=emu_cpu_tick(cpu,tick,inputs);
        emu_cpu_state state;
        if(cycle.active) {
            if(cycle.bus.space!=EMU_MEMORY || cycle.bus.direction!=EMU_READ || cycle.bus.address>65535) {
                fprintf(stderr,"Unexpected arithmetic-fixture bus transaction\n"); exit(1);
            }
            emu_cpu_read_response(cpu,memory[cycle.bus.address]);
        }
        state=emu_cpu_inspect(cpu);
        if(state.stopped || state.waiting) return state;
    }
    fprintf(stderr,"Arithmetic program did not reach STP/HALT\n"); exit(1);
}

static int signed_byte(unsigned value) { return value<128?(int)value:(int)value-256; }
static unsigned bcd(unsigned value) { return (value/10)*16+value%10; }
static unsigned zero_sign(unsigned value,unsigned zero)
{ return (value&128)|(value==0?zero:0); }
static bool overflow(int value) { return value < -128 || value > 127; }
static bool parity(unsigned value)
{
    unsigned bits=0;
    while(value) { bits+=value%2; value/=2; }
    return bits%2==0;
}
static void verify(const char *cpu,unsigned operation,unsigned decimal,unsigned a,unsigned b,unsigned carry,
                   emu_cpu_state actual,unsigned result,unsigned flags,unsigned mask)
{
    if(actual.a!=result || (actual.p&mask)!=flags) {
        fprintf(stderr,"%s op=%u decimal=%u A=%02X B=%02X C=%u: A=%02X flags=%02X; expected A=%02X flags=%02X mask=%02X\n",
            cpu,operation,decimal,a,b,carry,(unsigned)actual.a,(unsigned)(actual.p&mask),result,flags,mask);
        exit(1);
    }
}
static unsigned test_6502(void)
{
    unsigned decimal,subtract,a,b,carry,count=0;
    emu_cpu *cpu=emu_cpu_create(EMU_6502);
    if(!cpu) exit(1);
    memset(memory,0,sizeof memory); memory[0xfffd]=0x80;
    for(decimal=0;decimal<2;++decimal) for(subtract=0;subtract<2;++subtract)
    for(a=0;a<(decimal?100u:256u);++a) for(b=0;b<(decimal?100u:256u);++b) for(carry=0;carry<2;++carry) {
        unsigned left=decimal?bcd(a):a, right=decimal?bcd(b):b;
        int raw=subtract?(int)a-(int)b-(1-(int)carry):(int)(a+b+carry);
        unsigned result=decimal?bcd((unsigned)(raw+100)%100):((unsigned)raw&255);
        unsigned flags=zero_sign(result,2)|(subtract?(raw>=0):(raw>=(decimal?100:256)));
        uint8_t program[]={decimal?0xf8:0xd8,carry?0x38:0x18,0xa9,(uint8_t)left,
            subtract?0xe9:0x69,(uint8_t)right,0xdb};
        if(decimal) flags|=8;
        else {
            int signed_result=subtract?signed_byte(a)-signed_byte(b)-(1-(int)carry):
                signed_byte(a)+signed_byte(b)+(int)carry;
            if(overflow(signed_result)) flags|=64;
        }
        memcpy(memory+0x8000,program,sizeof program);
        verify("65C02",subtract,decimal,left,right,carry,execute(cpu),result,flags,decimal?0x8b:0xcb);
        ++count;
    }
    emu_cpu_destroy(cpu);
    printf("PASS: 65C02 ADC/SBC: %u binary and valid-BCD vectors (both carries)\n",count);
    return count;
}

enum { ADD,ADC,SUB,SBC,CP,AND,XOR,OR };
static unsigned test_z80(void)
{
    static const uint8_t opcodes[]={0xc6,0xce,0xd6,0xde,0xfe,0xe6,0xee,0xf6};
    unsigned op,a,b,carry,count=0;
    emu_cpu *cpu=emu_cpu_create(EMU_Z80);
    if(!cpu) exit(1);
    memset(memory,0,sizeof memory);
    for(op=0;op<sizeof opcodes;++op) for(a=0;a<256;++a) for(b=0;b<256;++b) for(carry=0;carry<2;++carry) {
        unsigned result,flags=0;
        uint8_t program[]={0xaf,carry?0x37:0x00,0x3e,(uint8_t)a,opcodes[op],(uint8_t)b,0x76};
        if(op<=CP) {
            bool subtract=op>=SUB;
            unsigned input=(op==ADC || op==SBC)?carry:0;
            int raw=subtract?(int)a-(int)b-(int)input:(int)(a+b+input);
            int low=subtract?(int)(a%16)-(int)(b%16)-(int)input:(int)(a%16+b%16+input);
            int signed_result=subtract?signed_byte(a)-signed_byte(b)-(int)input:
                signed_byte(a)+signed_byte(b)+(int)input;
            result=(unsigned)raw&255;
            if(subtract) flags|=2;
            if(subtract?raw<0:raw>255) flags|=1;
            if(subtract?low<0:low>15) flags|=16;
            if(overflow(signed_result)) flags|=4;
        } else {
            result=op==AND?(a&b):op==XOR?(a^b):(a|b);
            if(op==AND) flags|=16;
            if(parity(result)) flags|=4;
        }
        flags|=zero_sign(result,64);
        memcpy(memory,program,sizeof program);
        verify("Z80",op,0,a,b,carry,execute(cpu),op==CP?a:result,flags,0xd7);
        ++count;
    }
    emu_cpu_destroy(cpu);
    printf("PASS: Z80 ADD/ADC/SUB/SBC/CP/AND/XOR/OR: %u byte/flag vectors (both carries)\n",count);
    return count;
}
int main(void)
{
    unsigned count=test_6502(); count+=test_z80();
    printf("PASS: %u independent CPU arithmetic vectors; no physical timing claim\n",count);
    return 0;
}
