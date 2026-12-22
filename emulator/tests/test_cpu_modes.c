#include "cpu_fixture.h"
#include <string.h>

/* Independently authored programs/oracles; vendor specifications and bounded
 * coverage are recorded in docs/CPU_CONFORMANCE.md. No upstream helpers. */
static cpu_fixture fixture;
#define memory fixture.memory
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
static const unsigned indexes[]={0,1,2,0x7f,0x80,0xff};
static const unsigned bases[]={0,0x00ff,0x20ff,0xff00,0xffff};
static const unsigned pointers[]={0,0x7f,0xfe,0xff};

static void word(unsigned address,unsigned value)
{ memory[address&65535]=(uint8_t)value; memory[(address+1)&65535]=(uint8_t)(value>>8); }
static unsigned nz(unsigned value,unsigned zero)
{ return (value&128)|(value==0?zero:0); }
static bool even_parity(unsigned value)
{ unsigned bits=0; while(value) { bits+=value%2; value/=2; } return bits%2==0; }
static void result(const char *name,unsigned mode,unsigned address,unsigned value,unsigned carry,
                   unsigned actual,unsigned expected)
{
    if(actual!=expected) {
        fprintf(stderr,"%s mode=%u address=%04X value=%04X carry=%u: got %04X expected %04X\n",
            name,mode,address,value,carry,actual,expected); exit(1);
    }
}
static void writes(unsigned count,unsigned address)
{ CHECK(fixture.writes==count && (!count || fixture.last_write==address)); }
static void reset_6502(void)
{ memset(memory,0,sizeof memory); word(0xfffc,0x4000); memory[0x30]=0xc0; }

enum { ZP,ZPX,ABS,ABSX,ABSY,INDX,INDY,IND };
static unsigned test_6502_addresses(emu_cpu *cpu)
{
    static const uint8_t loads[]={0xa5,0xb5,0xad,0xbd,0xb9,0xa1,0xb1,0xb2};
    static const uint8_t stores[]={0x85,0x95,0x8d,0x9d,0x99,0x81,0x91,0x92};
    unsigned mode,store,pi,bi,xi,value,count=0;
    reset_6502();
    for(mode=ZP;mode<=IND;++mode) for(store=0;store<2;++store)
    for(pi=0;pi<(mode==ZP || mode==ZPX || mode>=INDX?4u:1u);++pi)
    for(bi=0;bi<(mode==ZP || mode==ZPX?1u:5u);++bi)
    for(xi=0;xi<(mode==ZPX || mode==ABSX || mode==ABSY || mode==INDX || mode==INDY?6u:1u);++xi) {
        unsigned index=indexes[xi],operand=mode<=ZPX || mode>=INDX?pointers[pi]:bases[bi];
        unsigned x=mode==ABSY || mode==INDY?(index^0x55):index;
        unsigned y=mode==ABSY || mode==INDY?index:(index^0x55);
        unsigned pointer=(operand+(mode==INDX?index:0))&255;
        unsigned address=mode==ZP?operand:mode==ZPX?((operand+index)&255):
            ((bases[bi]+(mode==ABSX || mode==ABSY || mode==INDY?index:0))&65535);
        /* Keep the data distinct from the indirect pointer bytes and BIT seed.
         * Other pointer placements still exercise the excluded data addresses. */
        if(address==0x30 || (mode>=INDX && (address==pointer || address==((pointer+1)&255)))) continue;
        for(value=0;value<256;++value) {
            uint8_t program[]={0xa2,(uint8_t)x,0xa0,(uint8_t)y,0x38,0xf8,
                0xa9,(uint8_t)(store?value:0),0x24,0x30,store?stores[mode]:loads[mode],
                (uint8_t)operand,(uint8_t)(operand>>8),0xdb};
            emu_cpu_state state;
            if(mode<ABS || mode>ABSY) program[12]=0xdb;
            memory[address]=(uint8_t)(store?(value^255):value);
            if(mode>=INDX) { memory[pointer]=(uint8_t)bases[bi]; memory[(pointer+1)&255]=(uint8_t)(bases[bi]>>8); }
            memcpy(memory+0x4000,program,sizeof program);
            state=cpu_fixture_execute(cpu,&fixture,store!=0);
            result("65C02 load/store A",mode,address,value,1,state.a,value);
            result("65C02 load/store flags",mode,address,value,1,state.p&0xcb,
                store?(0xc9|((value&0xc0)==0?2:0)):(0x49|nz(value,2)));
            CHECK(state.x==x && state.y==y);
            if(store) CHECK(memory[address]==value);
            writes(store,address); ++count;
        }
    }
    printf("PASS: 65C02 load/store addressing: %u boundary/data vectors\n",count);
    return count;
}
static unsigned test_6502_jumps(emu_cpu *cpu)
{
    static const unsigned locations[]={0x20ff,0xff00,0xffff};
    unsigned indexed,bi,xi,count=0;
    for(indexed=0;indexed<2;++indexed) for(bi=0;bi<3;++bi) for(xi=0;xi<(indexed?6u:1u);++xi) {
        unsigned index=indexes[xi],pointer=(locations[bi]+(indexed?index:0))&65535;
        unsigned wrong_high=(pointer&0xff00)|((pointer+1)&255);
        uint8_t program[]={0xa2,(uint8_t)index,indexed?0x7c:0x6c,
            (uint8_t)locations[bi],(uint8_t)(locations[bi]>>8)};
        emu_cpu_state state;
        reset_6502();
        if(wrong_high!=((pointer+1)&65535)) memory[wrong_high]=0x66;
        word(pointer,0x6500);
        memory[0x6500]=memory[0x6600]=0xa9; memory[0x6501]=0x5a; memory[0x6601]=0xa5;
        memory[0x6502]=memory[0x6602]=0xdb;
        memcpy(memory+0x4000,program,sizeof program);
        state=cpu_fixture_execute(cpu,&fixture,false);
        result("65C02 indirect JMP",indexed,pointer,index,0,state.a,0x5a);
        CHECK(state.x==index); writes(0,0); ++count;
    }
    printf("PASS: 65C02 indirect/indexed jumps: %u page/wrap vectors\n",count);
    return count;
}

/* Mathematical byte movement, independently of opcode dispatch. */
enum { RLC,RRC,RL,RR,SLA,SRA,SRL };
static unsigned shifted(unsigned op,unsigned value,unsigned carry,unsigned *out)
{
    *out=(op==RRC || op==RR || op==SRA || op==SRL)?value%2:value/128;
    switch(op) {
    case RLC: return (value*2+value/128)%256;
    case RRC: return value/2+(value%2)*128;
    case RL: return (value*2+carry)%256;
    case RR: return value/2+carry*128;
    case SLA: return (value*2)%256;
    case SRA: return value/2+(value&128);
    default: return value/2;
    }
}
static unsigned test_6502_shifts(emu_cpu *cpu)
{
    static const uint8_t opcodes[5][4]={{0x0a,0x4a,0x2a,0x6a},{0x06,0x46,0x26,0x66},
        {0x16,0x56,0x36,0x76},{0x0e,0x4e,0x2e,0x6e},{0x1e,0x5e,0x3e,0x7e}};
    static const unsigned operations[]={SLA,SRL,RL,RR};
    unsigned mode,op,xi,value,carry,count=0;
    reset_6502();
    for(mode=0;mode<5;++mode) for(op=0;op<4;++op)
    for(xi=0;xi<(mode==2 || mode==4?6u:1u);++xi) for(value=0;value<256;++value) for(carry=0;carry<2;++carry) {
        unsigned index=indexes[xi],base=mode<3?0xff:0x20ff;
        unsigned address=(base+(mode==2 || mode==4?index:0))&(mode<3?255u:65535u),out;
        unsigned expected=shifted(operations[op],value,carry,&out);
        uint8_t program[]={0xa2,(uint8_t)index,0xa9,(uint8_t)(mode?0x37:value),
            0xf8,carry?0x38:0x18,0x24,0x30,opcodes[mode][op],(uint8_t)base,(uint8_t)(base>>8),0xdb};
        emu_cpu_state state;
        if(!mode) program[9]=0xdb;
        else if(mode<3) program[10]=0xdb;
        memory[address]=(uint8_t)value; memcpy(memory+0x4000,program,sizeof program);
        state=cpu_fixture_execute(cpu,&fixture,mode!=0);
        result("65C02 shift value",mode,address,value,carry,mode?memory[address]:state.a,expected);
        result("65C02 shift flags",mode,address,value,carry,state.p&0xcb,0x48|nz(expected,2)|out);
        CHECK(state.x==index && (!mode || state.a==0x37)); writes(mode?1:0,address); ++count;
    }
    printf("PASS: 65C02 ASL/LSR/ROL/ROR: %u accumulator/memory vectors\n",count);
    return count;
}

/* POP AF supplies contrasting documented flags through guest instructions. */
static unsigned z80_seed(uint8_t *program,unsigned flags,unsigned origin)
{
    const uint8_t prefix[]={0x31,0x00,0x30,0xf1};
    memory[0]=0xc3; word(1,origin);
    memory[0x3000]=(uint8_t)flags; memory[0x3001]=0x55;
    memcpy(program,prefix,sizeof prefix); return sizeof prefix;
}
static void emit_word(uint8_t *program,unsigned *n,uint8_t opcode,unsigned value)
{ program[(*n)++]=opcode; program[(*n)++]=(uint8_t)value; program[(*n)++]=(uint8_t)(value>>8); }
static int signed_word(unsigned value) { return value<32768?(int)value:(int)value-65536; }
static unsigned documented_flags(unsigned index)
{
    static const unsigned bits[]={1,2,4,16,64,128}; unsigned bit,flags=0;
    for(bit=0;bit<6;++bit) if(index&(1u<<bit)) flags|=bits[bit];
    return flags;
}
static unsigned test_z80_words(emu_cpu *cpu)
{
    static const unsigned values[]={0,1,0x000f,0x0010,0x00ff,0x0100,0x07ff,0x0800,
        0x0fff,0x1000,0x7fff,0x8000,0xfffe,0xffff};
    unsigned kind,reg,ai,bi,fi,count=0;
    memset(memory,0,sizeof memory);
    for(kind=0;kind<5;++kind) for(reg=0;reg<4;++reg) for(ai=0;ai<14;++ai)
    for(bi=0;bi<(reg==2?1u:14u);++bi) for(fi=0;fi<64;++fi) {
        unsigned left=values[ai],right=values[bi],operand=reg==2?left:right,seed=documented_flags(fi),carry=seed&1;
        unsigned input=kind==1 || kind==2?carry:0,expected,flags;
        bool subtract=kind==2;
        int raw=subtract?(int)left-(int)operand-(int)input:(int)(left+operand+input);
        int low=subtract?(int)(left%4096)-(int)(operand%4096)-(int)input:(int)(left%4096+operand%4096+input);
        uint8_t program[48]; unsigned n=z80_seed(program,seed,0x4000); emu_cpu_state state;
        emit_word(program,&n,0x01,right); emit_word(program,&n,0x11,right);
        emit_word(program,&n,0x21,kind<3?left:0x1337);
        program[n++]=0xdd; emit_word(program,&n,0x21,kind==3?left:0x4567);
        program[n++]=0xfd; emit_word(program,&n,0x21,kind==4?left:0x89ab);
        emit_word(program,&n,0x31,right);
        if(kind) program[n++]=kind<3?0xed:kind==3?0xdd:0xfd;
        program[n++]=(uint8_t)((kind==1?0x4a:kind==2?0x42:0x09)+reg*16); program[n++]=0x76;
        memcpy(memory+0x4000,program,n);
        expected=(unsigned)raw&65535;
        flags=(subtract?2u:0u)|(unsigned)(subtract?raw<0:raw>65535)|((subtract?low<0:low>4095)?16u:0u);
        if(kind==1 || kind==2) {
            int sum=subtract?signed_word(left)-signed_word(operand)-(int)input:
                signed_word(left)+signed_word(operand)+(int)input;
            flags|=(expected&0x8000?128u:0u)|(expected==0?64u:0u)|((sum < -32768 || sum > 32767)?4u:0u);
        } else flags|=seed&0xc4;
        state=cpu_fixture_execute(cpu,&fixture,false);
        result("Z80 word result",kind,reg,left,carry,kind<3?state.hl:kind==3?state.ix:state.iy,expected);
        result("Z80 word flags",kind,reg,left,carry,state.p&0xd7,flags);
        CHECK(state.bc==right && state.de==right && state.sp==right && state.a==0x55);
        CHECK(kind<3 || state.hl==0x1337);
        CHECK(kind==3 || state.ix==0x4567); CHECK(kind==4 || state.iy==0x89ab);
        writes(0,0); ++count;
    }
    printf("PASS: Z80 ADD/ADC/SBC words and IX/IY ADD: %u boundary/flag vectors\n",count);
    return count;
}
static unsigned z80_shift_flags(unsigned value,unsigned carry)
{ return nz(value,64)|(even_parity(value)?4u:0u)|carry; }
static unsigned test_z80_accumulator_rotates(emu_cpu *cpu)
{
    static const uint8_t opcodes[]={0x07,0x0f,0x17,0x1f};
    unsigned op,value,fi,count=0;
    memset(memory,0,sizeof memory);
    for(op=0;op<4;++op) for(value=0;value<256;++value) for(fi=0;fi<64;++fi) {
        uint8_t program[12]; unsigned seed=documented_flags(fi),carry=seed&1,n=z80_seed(program,seed,0x4000),out;
        unsigned expected=shifted(op,value,carry,&out); emu_cpu_state state;
        program[n++]=0x3e; program[n++]=(uint8_t)value; program[n++]=opcodes[op]; program[n++]=0x76;
        memcpy(memory+0x4000,program,n); state=cpu_fixture_execute(cpu,&fixture,false);
        result("Z80 accumulator rotate",op,0,value,carry,state.a,expected);
        result("Z80 accumulator flags",op,0,value,carry,state.p&0xd7,(seed&0xc4)|out);
        CHECK(state.sp==0x3002); writes(0,0); ++count;
    }
    printf("PASS: Z80 accumulator rotates: %u result/preserved-flag vectors\n",count);
    return count;
}
static unsigned test_z80_register_shifts(emu_cpu *cpu)
{
    static const unsigned codes[]={0,1,2,3,4,5,7};
    unsigned op,reg,value,carry,count=0;
    memset(memory,0,sizeof memory);
    for(op=0;op<7;++op) for(reg=0;reg<8;++reg) for(value=0;value<256;++value) for(carry=0;carry<2;++carry) {
        uint8_t program[32]; unsigned n=z80_seed(program,carry?0xd7:0,0x4000),out,expected;
        unsigned registers[]={0x11,0x22,0x33,0x44,0x50,0x60,value,0x77}; emu_cpu_state state;
        emit_word(program,&n,0x01,0x1122); emit_word(program,&n,0x11,0x3344); emit_word(program,&n,0x21,0x5060);
        program[n++]=0x3e; program[n++]=0x77;
        if(reg!=6) { program[n++]=(uint8_t)(0x06+reg*8); program[n++]=(uint8_t)value; }
        program[n++]=0xcb; program[n++]=(uint8_t)(codes[op]*8+reg); program[n++]=0x76;
        memory[0x5060]=(uint8_t)value; memcpy(memory+0x4000,program,n);
        expected=shifted(op,value,carry,&out); registers[reg]=expected;
        state=cpu_fixture_execute(cpu,&fixture,reg==6);
        result("Z80 CB flags",op,reg,value,carry,state.p&0xd7,z80_shift_flags(expected,out));
        result("Z80 CB BC",op,reg,value,carry,state.bc,registers[0]*256+registers[1]);
        CHECK(state.de==registers[2]*256+registers[3] && state.hl==registers[4]*256+registers[5]);
        CHECK(state.a==registers[7] && memory[0x5060]==registers[6] && state.sp==0x3002);
        writes(reg==6?1:0,0x5060); ++count;
    }
    printf("PASS: Z80 CB rotates/shifts: %u register/(HL)/flag vectors\n",count);
    return count;
}
static unsigned test_z80_indexed(emu_cpu *cpu)
{
    static const unsigned locations[]={0x207f,0,0xffff},values[]={0,1,0x7f,0x80,0xff},codes[]={0,1,2,3,4,5,7};
    unsigned prefix,bi,displacement,vi,carry,op,count=0;
    memset(memory,0,sizeof memory);
    for(prefix=0;prefix<2;++prefix) for(bi=0;bi<3;++bi) for(displacement=0;displacement<256;++displacement) {
        int offset=displacement<128?(int)displacement:(int)displacement-256;
        unsigned address=(unsigned)((int)locations[bi]+offset)&65535;
        if(address<3) continue; /* Avoid the reset jump; every displacement is also tested at 207F. */
        for(vi=0;vi<5;++vi) for(carry=0;carry<2;++carry) for(op=0;op<8;++op) {
            uint8_t program[48]; unsigned n=z80_seed(program,carry?0xd7:0,0x4000),out=0,expected=values[vi];
            unsigned ix=prefix?0x4567:locations[bi],iy=prefix?locations[bi]:0x89ab; emu_cpu_state state;
            emit_word(program,&n,0x01,0x1122); emit_word(program,&n,0x11,0x3344);
            emit_word(program,&n,0x21,0x1337);
            program[n++]=0xdd; emit_word(program,&n,0x21,ix);
            program[n++]=0xfd; emit_word(program,&n,0x21,iy);
            if(op==7) {
                program[n++]=0x3e; program[n++]=(uint8_t)values[vi];
                program[n++]=prefix?0xfd:0xdd; program[n++]=0x77; program[n++]=(uint8_t)displacement;
                program[n++]=0x3e; program[n++]=0;
                program[n++]=prefix?0xfd:0xdd; program[n++]=0x7e; program[n++]=(uint8_t)displacement;
            } else {
                program[n++]=prefix?0xfd:0xdd; program[n++]=0xcb; program[n++]=(uint8_t)displacement;
                program[n++]=(uint8_t)(codes[op]*8+6); expected=shifted(op,values[vi],carry,&out);
            }
            program[n++]=0x76; memcpy(memory+0x4000,program,n);
            memory[address]=(uint8_t)(op==7?(values[vi]^255):values[vi]);
            state=cpu_fixture_execute(cpu,&fixture,true);
            result("Z80 indexed value",op,address,values[vi],carry,memory[address],expected);
            result("Z80 indexed flags",op,address,values[vi],carry,state.p&0xd7,
                op==7?(carry?0xd7u:0u):z80_shift_flags(expected,out));
            CHECK(state.ix==ix && state.iy==iy && state.hl==0x1337 && state.sp==0x3002);
            CHECK(state.bc==0x1122 && state.de==0x3344);
            CHECK(state.a==(op==7?values[vi]:0x55)); writes(1,address); ++count;
        }
    }
    printf("PASS: Z80 DD/FD indexed loads/stores/CB: %u displacement/wrap vectors\n",count);
    return count;
}
int main(void)
{
    unsigned count; emu_cpu *cpu=emu_cpu_create(EMU_6502); CHECK(cpu);
    count=test_6502_addresses(cpu); count+=test_6502_jumps(cpu); count+=test_6502_shifts(cpu);
    emu_cpu_destroy(cpu); cpu=emu_cpu_create(EMU_Z80); CHECK(cpu);
    count+=test_z80_words(cpu); count+=test_z80_accumulator_rotates(cpu);
    count+=test_z80_register_shifts(cpu); count+=test_z80_indexed(cpu);
    emu_cpu_destroy(cpu);
    printf("PASS: %u independent addressing/word/prefix/rotate vectors\n",count); return 0;
}
