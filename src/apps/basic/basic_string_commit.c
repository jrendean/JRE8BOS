#include "basic_string.h"
#include <string.h>
void basic_string_apply(basic* b) {
    unsigned int at,n,count,i; unsigned char size;
    basic_string_mail* m=&basic_string_message;
    if(m->mid==BASIC_STRING_READ) m->mid=0;
    if(!m->mid) {
        memcpy(basic_string_buffer,m->value,m->length);
        basic_string_commit(b,&m->target,m->length); return;
    }
    if(!basic_string_record(b,&m->target,&at,&size)) return;
    if(m->start>size || !m->count || !m->length) return;
    n=size;
    if(!b->host.read(b,b->string_store,at+1,basic_string_buffer,n)) { b->error=BASIC_IO; return; }
    count=n-(m->start-1); if(count>m->count) count=m->count;
    if(count>m->length) count=m->length;
    for(i=0;i<count;++i) basic_string_buffer[m->start-1+i]=m->value[i];
    basic_string_commit(b,&m->target,n);
}
