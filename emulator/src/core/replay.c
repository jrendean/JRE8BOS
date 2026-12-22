#include "jre8emu/replay.h"
#include "jre8emu/state.h"
#include "jre8emu/file.h"
#include <string.h>
#include <stdlib.h>
enum { MAX_EVENTS=1000000 };
static bool valid(const emu_input_event *e)
{
    switch(e->kind) {
    case EMU_INPUT_KEY: return e->a>=0 && e->a<=255 && e->b>=0 && e->b<=3 && !e->c;
    case EMU_INPUT_MOUSE: return e->a>=-32768 && e->a<=32767 && e->b>=-32768 && e->b<=32767 && e->c>=0 && e->c<=7;
    case EMU_INPUT_PAD: return e->a>=0 && e->a<4 && e->b>=0 && e->b<=4095 && !e->c;
    case EMU_INPUT_SERIAL: return e->a>=0 && e->a<=255 && !e->b && !e->c;
    case EMU_INPUT_RELEASE: case EMU_INPUT_DRAIN: return !e->a && !e->b && !e->c;
    case EMU_INPUT_WHEEL: return e->a>=-32768 && e->a<=32767 && !e->b && !e->c;
    default: return false;
    }
}
void emu_replay_init(emu_replay *r) { memset(r,0,sizeof *r); }
void emu_replay_free(emu_replay *r) { free(r->events); emu_replay_init(r); }
emu_result emu_replay_begin(emu_replay *r,emu_runner *runner,emu_host_input *input)
{
    emu_result result; uint8_t digest[32];
    result=emu_snapshot_digest(runner,input,digest); if(result!=EMU_OK) return result;
    emu_replay_free(r); memcpy(r->initial_digest,digest,32); return EMU_OK;
}
emu_result emu_replay_append(emu_replay *r,emu_input_event event)
{
    if(!valid(&event) || (r->count && event.tick<r->events[r->count-1].tick) || r->count==MAX_EVENTS) return EMU_INVALID;
    if(r->count==r->capacity) {
        uint32_t capacity=r->capacity?r->capacity*2:1024; emu_input_event *events;
        if(capacity>MAX_EVENTS) capacity=MAX_EVENTS;
        events=realloc(r->events,capacity*sizeof *events); if(!events) return EMU_IO_ERROR;
        r->events=events; r->capacity=capacity;
    }
    r->events[r->count++]=event; return EMU_OK;
}
static void serialize(emu_replay *r,emu_state_stream *s)
{
    static const emu_state_field count[]={ {0,1,4} };
    static const emu_state_field fields[]={EMU_FIELD(emu_input_event,tick,8),EMU_FIELD(emu_input_event,kind,4),
        EMU_FIELD(emu_input_event,a,4),EMU_FIELD(emu_input_event,b,4),EMU_FIELD(emu_input_event,c,4)};
    uint32_t i,n=r->count;
    emu_state_bytes(s,r->initial_digest,32); EMU_FIELDS(s,&n,count);
    if(n>MAX_EVENTS) { s->failed=true; return; }
    for(i=0;i<n && !s->failed;++i) {
        emu_input_event event={0};
        if(!s->reading) event=r->events[i];
        EMU_FIELDS(s,&event,fields);
        if(s->reading && !s->failed && emu_replay_append(r,event)!=EMU_OK) s->failed=true;
    }
}
emu_result emu_replay_save(emu_replay *r,const char *path)
{
    uint8_t magic[8]={'J','8','I','N','P','U','T',1},digest[32];
    char *temporary; emu_state_stream s={0}; emu_result result;
    if(r->failed) return EMU_INVALID;
    result=emu_file_begin(path,&s.file,&temporary); if(result!=EMU_OK) return result;
    emu_sha256_init(&s.hash); emu_state_bytes(&s,magic,8); serialize(r,&s); emu_sha256_finish(&s.hash,digest);
    if(!s.failed && fwrite(digest,1,32,s.file)!=32) s.failed=true;
    return emu_file_finish(s.file,temporary,path,!s.failed);
}
emu_result emu_replay_load(emu_replay *r,const char *path)
{
    uint8_t magic[8],expected[32],actual[32]; emu_state_stream s={0}; emu_replay draft;
    emu_result result=EMU_INVALID;
    s.file=fopen(path,"rb"); if(!s.file) return EMU_IO_ERROR;
    emu_replay_init(&draft); s.reading=true; emu_sha256_init(&s.hash);
    emu_state_bytes(&s,magic,8);
    if(!s.failed && !memcmp(magic,"J8INPUT\1",8)) {
        serialize(&draft,&s); emu_sha256_finish(&s.hash,actual);
        if(!s.failed && fread(expected,1,32,s.file)==32 && !memcmp(expected,actual,32) && fgetc(s.file)==EOF && !ferror(s.file)) result=EMU_OK;
    }
    if(fclose(s.file)) result=EMU_IO_ERROR;
    if(result==EMU_OK) { emu_replay_free(r); *r=draft; } else emu_replay_free(&draft);
    return result;
}
static emu_result apply(emu_runner *r,emu_host_input *in,const emu_input_event *e)
{
    switch(e->kind) {
    case EMU_INPUT_KEY: return emu_host_key(in,(uint8_t)e->a,(e->b&1)!=0,(e->b&2)!=0);
    case EMU_INPUT_MOUSE: return emu_host_mouse(in,e->a,e->b,(uint8_t)e->c);
    case EMU_INPUT_PAD: return emu_host_snes(in,(unsigned)e->a,(uint16_t)e->b);
    case EMU_INPUT_SERIAL: { uint8_t byte=(uint8_t)e->a; return emu_uart_queue_input(&r->machine->uart,&byte,1,r->machine->now); }
    case EMU_INPUT_RELEASE: emu_host_release(in); return EMU_OK;
    case EMU_INPUT_DRAIN: emu_host_input_drain(in,&r->machine->gpio); return EMU_OK;
    case EMU_INPUT_WHEEL: return emu_host_wheel(in,e->a);
    default: return EMU_INVALID;
    }
}
emu_result emu_replay_run(emu_replay *log,emu_runner *r,emu_host_input *in,uint64_t cycles)
{
    uint64_t i;
    if(!log->started) {
        uint8_t digest[32]; emu_result result=emu_snapshot_digest(r,in,digest);
        if(result!=EMU_OK) return result;
        if(memcmp(digest,log->initial_digest,32)) return EMU_INVALID;
        log->started=true;
    }
    for(i=0;i<=cycles;++i) {
        while(log->index<log->count && log->events[log->index].tick<=r->machine->now) {
            emu_result result;
            if(log->events[log->index].tick!=r->machine->now) return EMU_BAD_TIME;
            result=apply(r,in,&log->events[log->index++]);
            /* Overflow and recovery are part of the recorded protocol; keep
             * the model's loss markers rather than silently dropping state. */
            if(result!=EMU_OK && result!=EMU_OVERFLOW) return result;
        }
        if(i==cycles) break;
        { emu_result result=emu_runner_cycles(r,1); if(result!=EMU_OK) return result; }
    }
    return EMU_OK;
}
