#include "cpu_fixture.h"
#include <string.h>

/* Independent ISA result/flag/stack oracles. References and coverage are in
 * docs/CPU_CONFORMANCE.md; no upstream CPU headers or private state writes. */
static cpu_fixture f;
#define mem f.memory
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
static unsigned context[5];
static void equal(const char *what,unsigned actual,unsigned expected)
{
    if(actual!=expected) {
        fprintf(stderr,"%s: op=%u origin=%04X input=%04X flags=%02X offset=%02X: got %04X expected %04X\n",
            what,context[0],context[1],context[2],context[3],context[4],actual,expected); exit(1);
    }
}
static void word(unsigned at,unsigned value)
{ mem[at&65535]=(uint8_t)value; mem[(at+1)&65535]=(uint8_t)(value>>8); }
static unsigned flags(unsigned index,bool z80)
{
    static const unsigned a[]={1,2,4,8,64,128},z[]={1,2,4,16,64,128};
    unsigned i,out=0; for(i=0;i<6;++i) if(index&(1u<<i)) out|=z80?z[i]:a[i]; return out;
}
static unsigned seed_6502(uint8_t *p,unsigned sp,unsigned status,unsigned a)
{
    uint8_t code[]={0xa9,(uint8_t)a,0xa2,(uint8_t)sp,0x9a,0xa2,(uint8_t)status,0xda,0x28};
    word(0xfffc,0x4000); memcpy(p,code,sizeof code); return sizeof code;
}
static unsigned seed_z80(uint8_t *p,unsigned status)
{
    const uint8_t code[]={0x31,0x00,0x30,0xf1};
    mem[0]=0xc3; word(1,0x4000); word(0x3000,0x5500|status);
    memcpy(p,code,sizeof code); return sizeof code;
}
static void immediate_word(uint8_t *p,unsigned *n,uint8_t op,unsigned value)
{ p[(*n)++]=op; p[(*n)++]=(uint8_t)value; p[(*n)++]=(uint8_t)(value>>8); }
static bool safe_landing(unsigned target,unsigned source,unsigned length,bool z80)
{
    unsigned i;
    if((target>=0x4000 && target<0x4040) || (!z80 && target>=0xfffc && target<=0xfffd) || (z80 && target<3)) return false;
    for(i=0;i<length;++i) if(target==((source+i)&65535)) return false;
    return true;
}
static unsigned test_branches(emu_cpu *cpu,bool z80)
{
    static const unsigned origins[]={0x40fd,0x40fe,0xfffe,3};
    static const uint8_t ops65[]={0x10,0x30,0x50,0x70,0x90,0xb0,0xd0,0xf0,0x80};
    static const uint8_t ops80[]={0x18,0x20,0x28,0x30,0x38,0x10};
    static const unsigned counters[]={0,1,2,255};
    unsigned op,fi,bi,oi,d,count=0;
    memset(mem,z80?0x76:0xdb,sizeof mem);
    for(op=0;op<(z80?6u:9u);++op) for(fi=0;fi<64;++fi)
    for(bi=0;bi<(z80 && op==5?4u:1u);++bi) for(oi=0;oi<4;++oi) for(d=0;d<256;++d) {
        unsigned status=flags(fi,z80),origin=z80 && oi==2?0xfffd:origins[oi],next=(origin+2)&65535;
        int offset=d<128?(int)d:(int)d-256;
        unsigned target=(unsigned)((int)next+offset)&65535,expected;
        uint8_t p[32]; unsigned n; bool taken; emu_cpu_state s;
        if(!safe_landing(target,origin,2,z80)) continue;
        context[0]=op; context[1]=origin; context[2]=counters[bi]; context[3]=status; context[4]=d;
        if(z80) {
            n=seed_z80(p,status); immediate_word(p,&n,0x01,counters[bi]*256+0x22);
            taken=op==0?true:op==1?!(status&64):op==2?(status&64)!=0:op==3?!(status&1):op==4?(status&1)!=0:
                ((counters[bi]+255)&255)!=0;
        } else {
            n=seed_6502(p,255,status,0x33);
            taken=op==8?true:op<2?((status&128)!=0)==(op==1):op<4?((status&64)!=0)==(op==3):
                op<6?((status&1)!=0)==(op==5):((status&2)!=0)==(op==7);
        }
        immediate_word(p,&n,z80?0xc3:0x4c,origin); memcpy(mem+0x4000,p,n);
        mem[target]=mem[next]=z80?0x76:0xdb; mem[origin]=z80?ops80[op]:ops65[op]; mem[(origin+1)&65535]=(uint8_t)d;
        expected=taken?target:next; s=cpu_fixture_execute(cpu,&f,!z80);
        equal("relative destination",f.last_fetch,expected); equal("relative flags",s.p&(z80?0xd7:0xcf),status);
        equal("relative writes",f.writes,z80?0:1);
        if(z80) { equal("DJNZ/register preservation",s.bc,((op==5?(counters[bi]+255)&255:counters[bi])*256)+0x22); CHECK(s.sp==0x3002 && s.a==0x55); }
        else CHECK(s.sp==0x1ff && s.a==0x33 && s.x==status);
        ++count;
    }
    printf("PASS: %s relative conditions/displacements/wrap: %u vectors\n",z80?"Z80":"65C02",count); return count;
}
static unsigned test_6502_stack(emu_cpu *cpu)
{
    unsigned kind,sp,value,count=0;
    static const uint8_t push[]={0x48,0xda,0x5a},pull[]={0x68,0xfa,0x7a};
    memset(mem,0xdb,sizeof mem);
    for(kind=0;kind<3;++kind) for(sp=0;sp<256;++sp) for(value=0;value<256;++value) {
        uint8_t p[32]; unsigned n=seed_6502(p,sp,0x49,kind==0?value:0x37); emu_cpu_state s;
        if(kind) { p[n++]=kind==1?0xa2:0xa0; p[n++]=(uint8_t)value; }
        p[n++]=push[kind]; p[n++]=kind==0?0xa9:kind==1?0xa2:0xa0; p[n++]=(uint8_t)(value^255);
        p[n++]=pull[kind]; p[n++]=0xdb; memcpy(mem+0x4000,p,n);
        context[0]=kind; context[1]=sp; context[2]=value; context[3]=0x49; context[4]=0;
        s=cpu_fixture_execute(cpu,&f,true);
        equal("65C02 stack value",kind==0?s.a:kind==1?s.x:s.y,value);
        equal("65C02 pull flags",s.p&0xcb,0x49|(value&128)|(value==0?2u:0u));
        equal("65C02 stack SP",s.sp,0x100|sp); equal("65C02 pushes",f.writes,2);
        CHECK(mem[0x100|sp]==value); ++count;
    }
    for(kind=0;kind<3;++kind) for(sp=0;sp<256;++sp) for(value=0;value<(kind==2?1u:64u);++value) {
        unsigned status=flags(value,false),n; uint8_t p[40]; emu_cpu_state s;
        n=seed_6502(p,sp,status,0x33); context[0]=kind; context[1]=sp; context[2]=0; context[3]=status;
        if(kind==0) { p[n++]=0x08; p[n++]=0x18; p[n++]=0xd8; p[n++]=0xb8; p[n++]=0x28; }
        else if(kind==1) {
            p[n++]=0; p[n++]=0x42; word(0xfffe,0x6000); mem[0x6000]=0x40;
        } else {
            immediate_word(p,&n,0x20,0x6000);
            mem[0x6000]=0x20; word(0x6001,0x6100); mem[0x6003]=0x1a; mem[0x6004]=0x60;
            mem[0x6100]=0xa9; mem[0x6101]=0x5a; mem[0x6102]=0x60;
        }
        p[n++]=0xdb; memcpy(mem+0x4000,p,n); s=cpu_fixture_execute(cpu,&f,true);
        equal("65C02 returned SP",s.sp,0x100|sp);
        equal("65C02 return destination",f.last_fetch,0x4000+n-1);
        if(kind<2) {
            equal("65C02 restored status",s.p&0xcf,status); CHECK(s.a==0x33);
            if(kind==0) { CHECK(f.writes==2 && mem[0x100|sp]==(status|0x30)); }
            else {
                unsigned resume=0x4000+n-1;
                CHECK(f.writes==4); CHECK(mem[0x100|sp]==(resume>>8));
                CHECK(mem[0x100|((sp+255)&255)]==(resume&255));
                CHECK(mem[0x100|((sp+254)&255)]==(status|0x30));
            }
        } else { CHECK(s.a==0x5b && f.writes==5); }
        ++count;
    }
    printf("PASS: 65C02 push/pull/status/nested JSR/RTS/BRK/RTI: %u vectors\n",count); return count;
}
static unsigned test_6502_bits(emu_cpu *cpu)
{
    unsigned op,bit,value,fi,a,count=0;
    memset(mem,0xdb,sizeof mem);
    for(op=0;op<2;++op) for(bit=0;bit<8;++bit) for(value=0;value<256;++value) for(fi=0;fi<64;++fi) {
        uint8_t p[20]; unsigned status=flags(fi,false),n=seed_6502(p,255,status,0x33),expected;
        emu_cpu_state s;
        p[n++]=(uint8_t)((op?0x87:7)+bit*16); p[n++]=0x20; p[n++]=0xdb;
        memcpy(mem+0x4000,p,n); mem[0x20]=(uint8_t)value;
        context[0]=op; context[1]=bit; context[2]=value; context[3]=status;
        expected=op?value|(1u<<bit):value&(255-(1u<<bit)); s=cpu_fixture_execute(cpu,&f,true);
        equal("65C02 RMB/SMB result",mem[0x20],expected); equal("65C02 RMB/SMB flags",s.p&0xcf,status);
        CHECK(s.a==0x33 && s.sp==0x1ff && f.writes==2 && f.last_write==0x20); ++count;
    }
    for(op=0;op<4;++op) for(a=0;a<256;++a) for(value=0;value<256;++value) for(fi=0;fi<2;++fi) {
        static const uint8_t codes[]={0x04,0x14,0x0c,0x1c};
        unsigned status=fi?0xcf:0,address=op<2?0x20:0x20ff,expected,n;
        uint8_t p[20]; emu_cpu_state s;
        n=seed_6502(p,255,status,a); p[n++]=codes[op]; p[n++]=(uint8_t)address;
        if(op>=2) p[n++]=(uint8_t)(address>>8);
        p[n++]=0xdb;
        memcpy(mem+0x4000,p,n); mem[address]=(uint8_t)value;
        context[0]=op; context[1]=address; context[2]=a; context[3]=status; context[4]=value;
        expected=op%2?value&(255-a):value|a; s=cpu_fixture_execute(cpu,&f,true);
        equal("65C02 TSB/TRB result",mem[address],expected);
        equal("65C02 TSB/TRB flags",s.p&0xcf,(status&0xcd)|((a&value)==0?2u:0u));
        CHECK(s.a==a && s.sp==0x1ff && f.writes==2 && f.last_write==address); ++count;
    }
    printf("PASS: 65C02 RMB/SMB/TSB/TRB result/flags: %u vectors\n",count); return count;
}
static unsigned test_z80_stack(emu_cpu *cpu)
{
    static const unsigned stacks[]={0,1,0x3000,0xffff};
    unsigned pair,si,value,count=0;
    memset(mem,0x76,sizeof mem);
    for(pair=0;pair<6;++pair) for(si=0;si<4;++si) for(value=0;value<65536;++value) {
        uint8_t p[48]; unsigned sp=stacks[si],n=seed_z80(p,0x95); emu_cpu_state s; unsigned actual;
        if(pair==3) { word(0x3100,value); immediate_word(p,&n,0x31,0x3100); p[n++]=0xf1; }
        else { if(pair>=4) p[n++]=pair==4?0xdd:0xfd; immediate_word(p,&n,pair==0?0x01:pair==1?0x11:0x21,value); }
        immediate_word(p,&n,0x31,sp);
        if(pair>=4) p[n++]=pair==4?0xdd:0xfd;
        p[n++]=pair==0?0xc5:pair==1?0xd5:pair==3?0xf5:0xe5;
        if(pair==3) p[n++]=0xaf;
        else { if(pair>=4) p[n++]=pair==4?0xdd:0xfd; immediate_word(p,&n,pair==0?0x01:pair==1?0x11:0x21,value^65535); }
        if(pair>=4) p[n++]=pair==4?0xdd:0xfd;
        p[n++]=pair==0?0xc1:pair==1?0xd1:pair==3?0xf1:0xe1; p[n++]=0x76;
        memcpy(mem+0x4000,p,n); context[0]=pair; context[1]=sp; context[2]=value; context[3]=0x95;
        s=cpu_fixture_execute(cpu,&f,true);
        actual=pair==0?s.bc:pair==1?s.de:pair==2?s.hl:pair==3?((unsigned)s.a*256+s.p):pair==4?s.ix:s.iy;
        equal("Z80 PUSH/POP pair",actual,value); equal("Z80 PUSH/POP SP",s.sp,sp);
        if(pair!=3) equal("Z80 stack flags",s.p&0xd7,0x95);
        CHECK(f.writes==2 && f.last_write==((sp+65534)&65535));
        CHECK(mem[(sp+65535)&65535]==(value>>8) && mem[(sp+65534)&65535]==(value&255)); ++count;
    }
    printf("PASS: Z80 PUSH/POP six pairs, all words, SP boundaries: %u vectors\n",count); return count;
}
static unsigned test_z80_bits(emu_cpu *cpu)
{
    unsigned op,bit,reg,value,carry,count=0;
    memset(mem,0x76,sizeof mem);
    for(op=0;op<3;++op) for(bit=0;bit<8;++bit) for(reg=0;reg<8;++reg)
    for(value=0;value<256;++value) for(carry=0;carry<2;++carry) {
        uint8_t p[32]; unsigned status=(flags(value%64,true)&0xd6)|carry,n=seed_z80(p,status),expected,ef;
        unsigned r[]={0x11,0x22,0x33,0x44,0x50,0x60,value,0x77}; emu_cpu_state s;
        immediate_word(p,&n,0x01,0x1122); immediate_word(p,&n,0x11,0x3344); immediate_word(p,&n,0x21,0x5060);
        p[n++]=0x3e; p[n++]=0x77;
        if(reg!=6) { p[n++]=(uint8_t)(0x06+reg*8); p[n++]=(uint8_t)value; }
        p[n++]=0xcb; p[n++]=(uint8_t)(0x40+op*64+bit*8+reg); p[n++]=0x76;
        memcpy(mem+0x4000,p,n); mem[0x5060]=(uint8_t)value;
        expected=op==0?value:op==1?value&(255-(1u<<bit)):value|(1u<<bit); r[reg]=expected;
        ef=op?status:(carry|16|((value&(1u<<bit))?0:68)|((bit==7 && (value&128))?128u:0u));
        context[0]=op; context[1]=bit; context[2]=value; context[3]=status; context[4]=reg;
        s=cpu_fixture_execute(cpu,&f,op!=0 && reg==6);
        equal("Z80 BIT/RES/SET flags",s.p&0xd7,ef);
        CHECK(s.bc==r[0]*256+r[1] && s.de==r[2]*256+r[3] && s.hl==r[4]*256+r[5]);
        CHECK(s.a==r[7] && mem[0x5060]==r[6] && s.sp==0x3002);
        equal("Z80 bit writes",f.writes,op!=0 && reg==6?1:0); ++count;
    }
    printf("PASS: Z80 CB BIT/RES/SET registers/(HL): %u vectors\n",count); return count;
}
static bool condition(unsigned cc,unsigned status)
{
    static const unsigned masks[]={64,64,1,1,4,4,128,128};
    return cc==8 || ((status&masks[cc])!=0)==((cc%2)!=0);
}
static unsigned test_z80_calls(emu_cpu *cpu)
{
    static const unsigned stacks[]={0,1,0x3000,0xffff};
    unsigned kind,cc,fi,si,count=0;
    memset(mem,0x76,sizeof mem);
    for(kind=0;kind<3;++kind) for(cc=0;cc<(kind==2?8u:9u);++cc)
    for(fi=0;fi<64;++fi) for(si=0;si<4;++si) {
        unsigned status=flags(fi,true),sp=stacks[si],n,landing,resume=0;
        bool taken=condition(cc,status); uint8_t p[48]; emu_cpu_state s;
        if(kind==2 && ((cc*8)==((sp+65535)&65535) || (cc*8)==((sp+65534)&65535))) continue;
        n=seed_z80(p,status); context[0]=kind*16+cc; context[1]=sp; context[2]=0; context[3]=status;
        if(kind==1) {
            immediate_word(p,&n,0x31,(sp+2)&65535); immediate_word(p,&n,0x21,0x6000); p[n++]=0xe5;
            p[n++]=(uint8_t)(cc==8?0xc9:0xc0+cc*8); landing=taken?0x6000:0x4000+n; mem[0x6000]=0x76;
        } else {
            immediate_word(p,&n,0x31,sp);
            if(kind==0) {
                immediate_word(p,&n,(uint8_t)(cc==8?0xcd:0xc4+cc*8),0x6000);
                resume=landing=0x4000+n; mem[0x6000]=0x3e; mem[0x6001]=0x5a; mem[0x6002]=0xc9;
            } else {
                p[n++]=0x3e; p[n++]=0x76; immediate_word(p,&n,0x32,0);
                p[n++]=0x3e; p[n++]=0x55; p[n++]=(uint8_t)(0xc7+cc*8);
                resume=0x4000+n; landing=cc*8;
            }
        }
        p[n++]=0x76; memcpy(mem+0x4000,p,n); s=cpu_fixture_execute(cpu,&f,true);
        equal("Z80 call/return destination",f.last_fetch,landing); equal("Z80 call/return flags",s.p&0xd7,status);
        equal("Z80 call/return SP",s.sp,kind==0?sp:kind==1?(taken?(sp+2)&65535:sp):(sp+65534)&65535);
        equal("Z80 call/return writes",f.writes,kind==0?(taken?2:0):kind==1?2:3);
        equal("Z80 call/return A",s.a,kind==0 && taken?0x5a:0x55);
        if(kind==2 || (kind==0 && taken)) {
            CHECK(mem[(sp+65535)&65535]==(resume>>8) && mem[(sp+65534)&65535]==(resume&255));
        }
        ++count;
    }
    printf("PASS: Z80 CALL/RET conditions and RST stack boundaries: %u vectors\n",count); return count;
}
static unsigned test_bit_branches(emu_cpu *cpu)
{
    static const unsigned origins[]={0x40fc,0x40fd,0xfffe,3};
    unsigned op,bit,vi,fi,oi,d,count=0;
    memset(mem,0xdb,sizeof mem);
    for(op=0;op<2;++op) for(bit=0;bit<8;++bit) for(vi=0;vi<4;++vi) for(fi=0;fi<2;++fi)
    for(oi=0;oi<4;++oi) for(d=0;d<256;++d) {
        unsigned value=vi==0?0:vi==1?255:vi==2?(1u<<bit):255-(1u<<bit),status=fi?0xcf:0;
        unsigned source=origins[oi],next=(source+3)&65535,n,target;
        int offset=d<128?(int)d:(int)d-256;
        bool taken=((value&(1u<<bit))!=0)==(op!=0); uint8_t p[24]; emu_cpu_state s;
        target=(unsigned)((int)next+offset)&65535;
        if(target==0x20 || !safe_landing(target,source,3,false)) continue;
        n=seed_6502(p,255,status,0x33); immediate_word(p,&n,0x4c,source); memcpy(mem+0x4000,p,n);
        mem[target]=mem[next]=0xdb; mem[source]=(uint8_t)((op?0x8f:0x0f)+bit*16);
        mem[(source+1)&65535]=0x20; mem[(source+2)&65535]=(uint8_t)d; mem[0x20]=(uint8_t)value;
        context[0]=op*8+bit; context[1]=source; context[2]=value; context[3]=status; context[4]=d;
        s=cpu_fixture_execute(cpu,&f,true);
        equal("65C02 bit branch destination",f.last_fetch,taken?target:next);
        equal("65C02 bit branch flags",s.p&0xcf,status); CHECK(f.writes==1 && mem[0x20]==value && s.a==0x33);
        ++count;
    }
    printf("PASS: 65C02 BBR/BBS conditions/displacements: %u vectors\n",count); return count;
}
static unsigned test_indexed_bits(emu_cpu *cpu)
{
    static const unsigned bases[]={0x207f,0xffff};
    unsigned prefix,op,bit,bi,d,vi,carry,count=0;
    memset(mem,0x76,sizeof mem);
    for(prefix=0;prefix<2;++prefix) for(op=0;op<3;++op) for(bit=0;bit<8;++bit)
    for(bi=0;bi<2;++bi) for(d=0;d<256;++d) for(vi=0;vi<4;++vi) for(carry=0;carry<2;++carry) {
        unsigned value=vi==0?0:vi==1?255:vi==2?(1u<<bit):255-(1u<<bit);
        unsigned status=(flags(value%64,true)&0xd6)|carry,n,address,expected,ef;
        int offset=d<128?(int)d:(int)d-256; uint8_t p[48]; emu_cpu_state s;
        address=(unsigned)((int)bases[bi]+offset)&65535; if(address<3) continue;
        n=seed_z80(p,status); immediate_word(p,&n,0x01,0x1122); immediate_word(p,&n,0x11,0x3344); immediate_word(p,&n,0x21,0x5060);
        p[n++]=0xdd; immediate_word(p,&n,0x21,prefix?0x4567:bases[bi]);
        p[n++]=0xfd; immediate_word(p,&n,0x21,prefix?bases[bi]:0x89ab);
        p[n++]=prefix?0xfd:0xdd; p[n++]=0xcb; p[n++]=(uint8_t)d; p[n++]=(uint8_t)(0x46+op*64+bit*8); p[n++]=0x76;
        memcpy(mem+0x4000,p,n); mem[address]=(uint8_t)value;
        expected=op==0?value:op==1?value&(255-(1u<<bit)):value|(1u<<bit);
        ef=op?status:(carry|16|((value&(1u<<bit))?0:68)|((bit==7 && (value&128))?128u:0u));
        context[0]=op*8+bit; context[1]=address; context[2]=value; context[3]=status; context[4]=d;
        s=cpu_fixture_execute(cpu,&f,op!=0);
        equal("Z80 indexed bit flags",s.p&0xd7,ef); equal("Z80 indexed bit value",mem[address],expected);
        equal("Z80 indexed bit writes",f.writes,op?1:0);
        CHECK(s.bc==0x1122 && s.de==0x3344 && s.hl==0x5060 && s.a==0x55 && s.sp==0x3002);
        CHECK(s.ix==(prefix?0x4567:bases[bi]) && s.iy==(prefix?bases[bi]:0x89ab)); ++count;
    }
    printf("PASS: Z80 DD/FD indexed BIT/RES/SET: %u vectors\n",count); return count;
}
int main(void)
{
    emu_cpu *cpu=emu_cpu_create(EMU_6502); unsigned count; CHECK(cpu);
    count=test_branches(cpu,false); count+=test_6502_stack(cpu); count+=test_6502_bits(cpu);
    count+=test_bit_branches(cpu); emu_cpu_destroy(cpu);
    cpu=emu_cpu_create(EMU_Z80); CHECK(cpu); count+=test_branches(cpu,true);
    count+=test_z80_stack(cpu); count+=test_z80_calls(cpu); count+=test_z80_bits(cpu);
    count+=test_indexed_bits(cpu); emu_cpu_destroy(cpu);
    printf("PASS: %u independent branch/stack/control/bit vectors\n",count); return 0;
}
