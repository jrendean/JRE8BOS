#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
#ifdef JRE8BOS_APP
#include "basic_runtime.h"
#endif
void basic_string_dimension(basic*,unsigned char,unsigned int);
static unsigned char end(const char* p) {
    while(*p==' ' || *p=='\t') ++p; return (unsigned char)(!*p || *p==':');
}
static void dimension(basic* b) {
    unsigned char variable,id,fresh,header[2],string; unsigned int base,bytes,at,end_offset,n;
    int bound;
    for(;;) {
        basic_spaces(b);
        if(!basic_letter(*b->cursor)) { b->error=BASIC_SYNTAX; return; }
        variable=(unsigned char)(basic_upper(*b->cursor++)-'A'); string=(unsigned char)(*b->cursor=='$'); if(string) ++b->cursor; basic_spaces(b);
        if(*b->cursor!='(') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; bound=basic_expression(b); basic_spaces(b); if(b->error) return;
        if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; basic_spaces(b);
        if(!end(b->cursor) && *b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        if(string) {
            if(bound<0) { b->error=BASIC_SUBSCRIPT; return; }
            basic_string_dimension(b,variable,(unsigned int)bound); if(b->error) return;
            if(*b->cursor!=',') return; ++b->cursor; continue;
        }
        if(b->arrays[variable]) { b->error=BASIC_REDIM; return; }
        if(bound<0) { b->error=BASIC_SUBSCRIPT; return; }
        if((unsigned int)bound>BASIC_ARRAY_BYTES/2-2) { b->error=BASIC_MEMORY; return; }
        bytes=((unsigned int)bound+2)*2; base=b->array_used;
        if(bytes>BASIC_ARRAY_BYTES-base) { b->error=BASIC_MEMORY; return; }
        fresh=(unsigned char)(b->array_store==BASIC_NO_STORE); id=b->array_store;
        if(fresh && !b->host.create("BASIC-AR",BASIC_ARRAY_BYTES,&id)) { b->error=BASIC_MEMORY; return; }
        end_offset=base+bytes; memset(b->io,0,sizeof b->io);
        for(at=base+2;at<end_offset;at+=n) {
            n=end_offset-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            if(!b->host.write(b,id,at,b->io,n)) { b->error=BASIC_IO; break; }
        }
        header[0]=(unsigned char)bound; header[1]=(unsigned char)((unsigned int)bound>>8);
        if(!b->error && !b->host.write(b,id,base,(const char*)header,2)) b->error=BASIC_IO;
        if(b->error) { if(fresh) b->host.release(id); return; }
        b->array_store=id; b->array_used=end_offset; b->arrays[variable]=base+1;
        if(*b->cursor!=',') return; ++b->cursor;
    }
}
static void file(basic* b,unsigned char saving) {
    const char* start; char name[BASIC_LINE_BYTES]; unsigned int length;
    basic_spaces(b); if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    start=++b->cursor; while(*b->cursor && *b->cursor!='"') ++b->cursor;
    length=(unsigned int)(b->cursor-start);
    if(*b->cursor!='"' || !length || length>=BASIC_LINE_BYTES) { b->error=BASIC_SYNTAX; return; }
    memcpy(name,start,length); name[length]=0;
    ++b->cursor; basic_spaces(b); if(*b->cursor) { b->error=BASIC_SYNTAX; return; }
    if(saving) {
        const char* leaf=name; const char* q=name; char base[BASIC_LINE_BYTES]; unsigned int i=0;
        while(*q) { if(*q=='/' || *q=='\\' || *q==':') leaf=q+1; ++q; }
        while(*leaf) base[i++]=basic_upper(*leaf++); base[i]=0;
        if(!strcmp(base,"BASIC.COM") || !strcmp(base,"BASIC.OVL") || !strcmp(base,"BASICIO.OVL") ||
           !strcmp(base,"BASICSTR.OVL") || !strcmp(base,"BASICMEM.OVL") ||
           !strcmp(base,"BASICCTL.OVL") || !strcmp(base,"BASICDEV.OVL") || !strcmp(base,"FWRITE.OVL")) {
            b->error=BASIC_IO; return;
        }
#ifdef JRE8BOS_APP
        strcpy(((basic_runtime*)b)->text,name); ((basic_runtime*)b)->save_pending=1;
#else
        if(!b->host.save) b->error=BASIC_UNSUPPORTED;
        else if(!b->host.save(name,b->active,b->used)) b->error=BASIC_IO;
#endif
        b->text[0]=0; b->cursor=b->text;
    } else { strcpy(b->text,name); b->pending=BASIC_PENDING_LOAD; }
}
static void commit(basic* b) {
    unsigned int at,n,count,i; unsigned char size;
    basic_string_mail* m=&basic_string_message;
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
void basic_memory_execute(basic* b) {
    unsigned char request=b->request; b->request=0;
    if(request==BASIC_REQUEST_COMMIT) commit(b);
    else if(request==BASIC_REQUEST_DIMENSION) dimension(b);
    else if(request==BASIC_REQUEST_NUMASSIGN) basic_numeric_assign(b);
    else if(request==BASIC_REQUEST_LOAD || request==BASIC_REQUEST_SAVE) { file(b,(unsigned char)(request==BASIC_REQUEST_SAVE)); return; }
    else b->error=BASIC_UNSUPPORTED;
    basic_spaces(b); if(!b->error && !end(b->cursor)) b->error=BASIC_SYNTAX;
}
