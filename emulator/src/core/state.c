#include "jre8emu/state.h"
#include <string.h>
void emu_state_bytes(emu_state_stream *s,void *bytes,size_t count)
{
    if(s->failed) return;
    if(s->reading) s->failed=fread(bytes,1,count,s->file)!=count;
    else if(s->file) s->failed=fwrite(bytes,1,count,s->file)!=count;
    if(!s->failed) emu_sha256_update(&s->hash,bytes,count);
}
void emu_state_fields(emu_state_stream *s,void *object,const emu_state_field *fields,size_t count)
{
    size_t i,j;
    for(i=0;i<count && !s->failed;++i) {
        const emu_state_field *f=&fields[i]; uint8_t *p=(uint8_t *)object+f->offset;
        unsigned width=f->width==5?1:f->width;
        if(f->width==1) { emu_state_bytes(s,p,f->count); continue; }
        for(j=0;j<f->count && !s->failed;++j,p+=width) {
            uint8_t bytes[8]; uint64_t value=0; unsigned k;
            if(!s->reading) {
                if(width==1) value=*p;
                else if(width==2) { uint16_t n; memcpy(&n,p,2); value=n; }
                else if(width==4) { uint32_t n; memcpy(&n,p,4); value=n; }
                else memcpy(&value,p,8);
                for(k=0;k<width;++k) bytes[k]=(uint8_t)(value>>(k*8));
            }
            emu_state_bytes(s,bytes,width);
            if(s->reading && !s->failed) {
                for(k=0;k<width;++k) value|=(uint64_t)bytes[k]<<(k*8);
                if(f->width==5 && value>1) { s->failed=true; break; }
                if(width==1) *p=(uint8_t)value;
                else if(width==2) { uint16_t n=(uint16_t)value; memcpy(p,&n,2); }
                else if(width==4) { uint32_t n=(uint32_t)value; memcpy(p,&n,4); }
                else memcpy(p,&value,8);
            }
        }
    }
}
