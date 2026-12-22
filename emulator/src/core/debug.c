#include "jre8emu/debug.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <inttypes.h>
void emu_debug_init(emu_debug *d,emu_runner *r) { memset(d,0,sizeof *d); d->runner=r; }
emu_result emu_debug_peek(const emu_debug *d,emu_space space,uint16_t address,uint8_t *bytes,unsigned count)
{
    unsigned i;
    if(count>65536u-address) return EMU_INVALID;
    for(i=0;i<count;++i) {
        emu_result result=emu_machine_peek(d->runner->machine,space,(uint16_t)(address+i),bytes+i);
        if(result!=EMU_OK) return result;
    }
    return EMU_OK;
}
emu_result emu_debug_run(emu_debug *d,uint64_t max_cycles,bool step)
{
    uint64_t i; bool was=emu_cpu_inspect(d->runner->cpu).instruction_boundary;
    d->hit=false;
    for(i=0;i<max_cycles;++i) {
        unsigned j; bool boundary; emu_runner *r=d->runner;
        emu_result result=emu_runner_cycles(r,1); if(result!=EMU_OK) return result;
        boundary=emu_cpu_inspect(r->cpu).instruction_boundary;
        if(boundary && !was) {
            for(j=0;j<d->break_count;++j) if(r->last.bus.address==d->breaks[j]) d->hit=true;
            if(step) d->hit=true;
        }
        was=boundary;
        if(r->last.active) for(j=0;j<d->watch_count;++j) {
            const emu_watch *w=&d->watches[j];
            if(r->last.bus.space==w->space && r->last.bus.direction==w->direction &&
               r->last.bus.address>=w->first && r->last.bus.address<=w->last) d->hit=true;
        }
        if(d->hit) break;
    }
    return EMU_OK;
}
static bool number(const char *text,uint64_t *n)
{
    char *end;
    if(!text[0] || text[0]=='-' || text[0]=='+') return false;
    errno=0; *n=strtoull(text,&end,(text[0]=='0' && text[1]=='x')?16:10);
    return !*end && errno!=ERANGE;
}
static void registers(const emu_debug *d,FILE *out)
{
    const emu_runner *r=d->runner; emu_cpu_state c=emu_cpu_inspect(r->cpu);
    fprintf(out,"cycles=%" PRIu64 " ns=%" PRIu64 " PC=%04X SP=%04X A=%02X P/F=%02X BC=%04X DE=%04X HL=%04X IX=%04X IY=%04X\n",
        r->cycles,r->machine->now,c.pc,c.sp,c.a,c.p,c.bc,c.de,c.hl,c.ix,c.iy);
}
emu_result emu_debug_script(emu_debug *d,FILE *commands,FILE *out)
{
    char line[256],*words[6]; unsigned line_number=0;
    while(fgets(line,sizeof line,commands)) {
        unsigned n=0,i; char *word; uint64_t a=0,b=0; emu_result result=EMU_INVALID;
        ++line_number;
        if(!strchr(line,'\n') && !feof(commands)) return EMU_INVALID;
        word=strtok(line," \t\r\n");
        while(word && n<6) { if(word[0]=='#') break; words[n++]=word; word=strtok(NULL," \t\r\n"); }
        if(!n) continue;
        if(!strcmp(words[0],"regs") && n==1) { registers(d,out); result=EMU_OK; }
        else if(!strcmp(words[0],"clear") && n==1) { d->break_count=d->watch_count=0; result=EMU_OK; }
        else if(!strcmp(words[0],"break") && n==2 && number(words[1],&a) && a<=65535 && d->break_count<EMU_DEBUG_CAPACITY) {
            d->breaks[d->break_count++]=(uint16_t)a; result=EMU_OK;
        } else if(!strcmp(words[0],"watch") && n==5 && number(words[3],&a) && number(words[4],&b) && a<=b && b<=65535 &&
            (!strcmp(words[1],"memory") || !strcmp(words[1],"io")) && (!strcmp(words[2],"read") || !strcmp(words[2],"write")) &&
            d->watch_count<EMU_DEBUG_CAPACITY) {
            emu_watch *w=&d->watches[d->watch_count++];
            w->space=!strcmp(words[1],"io")?EMU_IO:EMU_MEMORY; w->direction=!strcmp(words[2],"write")?EMU_WRITE:EMU_READ;
            w->first=(uint16_t)a; w->last=(uint16_t)b; result=EMU_OK;
        } else if(!strcmp(words[0],"peek") && n==4 && number(words[2],&a) && number(words[3],&b) && a<=65535 && b<=256 &&
            (!strcmp(words[1],"memory") || !strcmp(words[1],"io"))) {
            uint8_t bytes[256]; result=emu_debug_peek(d,!strcmp(words[1],"io")?EMU_IO:EMU_MEMORY,(uint16_t)a,bytes,(unsigned)b);
            if(result==EMU_OK) { for(i=0;i<b;++i) fprintf(out,"%02X%s",bytes[i],i+1==b?"\n":" "); }
        } else if((!strcmp(words[0],"run") || !strcmp(words[0],"step")) && n==2 && number(words[1],&a) && a) {
            bool step=!strcmp(words[0],"step");
            if(!step) result=emu_debug_run(d,a,false);
            else { result=EMU_OK; for(b=0;b<a && result==EMU_OK;++b) {
                result=emu_debug_run(d,1000000,true); if(result==EMU_OK && !d->hit) result=EMU_BAD_TIME;
            } }
            registers(d,out);
        }
        if(result!=EMU_OK) { fprintf(out,"debug line %u: %s\n",line_number,emu_result_name(result)); return result; }
        if(ferror(out)) return EMU_IO_ERROR;
    }
    return ferror(commands)?EMU_IO_ERROR:EMU_OK;
}
