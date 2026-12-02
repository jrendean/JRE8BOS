#include "basic_string.h"
#include <string.h>
unsigned char basic_string_record(basic* b,const basic_string_target* t,unsigned int* at,unsigned char* size) {
    unsigned char selector=0; *size=0; *at=0;
    if(b->string_store==BASIC_NO_STORE) return 1;
    if(!b->host.read(b,b->string_store,t->selector,(char*)&selector,1)) goto io;
    if(selector>2) goto io;
    if(!selector) return 1;
    *at=t->records+(unsigned int)(selector-1)*256;
    if(!b->host.read(b,b->string_store,*at,(char*)size,1)) goto io;
    return 1;
io: b->error=BASIC_IO; return 0;
}

#if !defined(JRE8BOS_APP) || defined(BASIC_MEMORY_MODULE) || defined(BASIC_CONTROL_MODULE)
char basic_string_buffer[256];
#endif
#if !defined(BASIC_STRING_MODULE) && !defined(BASIC_IO_MODULE)
static unsigned char initialize(basic* b,unsigned char* id) {
    unsigned int at,n;
    if(!b->host.create("BASIC-ST",BASIC_STRING_BYTES,id)) { b->error=BASIC_MEMORY; return 0; }
    memset(b->io,0,sizeof b->io);
    if(!b->host.write(b,*id,0,b->io,26)) goto fail;
    for(at=BASIC_STRING_DIRECTORY;at<BASIC_STRING_DATA;at+=n) {
        n=BASIC_STRING_DATA-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
        if(!b->host.write(b,*id,at,b->io,n)) goto fail;
    }
    return 1;
fail: b->host.release(*id); b->error=BASIC_IO; return 0;
}
#if !defined(JRE8BOS_APP) || defined(BASIC_CONTROL_MODULE)
void basic_string_commit(basic* b,const basic_string_target* t,unsigned int length) {
    unsigned int at; unsigned char selector=0,id,fresh,size=(unsigned char)length;
    id=b->string_store; fresh=(unsigned char)(id==BASIC_NO_STORE);
    if(fresh && !length) return;
    if(fresh) { if(!initialize(b,&id)) return; }
    else if(!b->host.read(b,id,t->selector,(char*)&selector,1)) { b->error=BASIC_IO; return; }
    if(selector>2) { b->error=BASIC_IO; return; }
    selector=(unsigned char)(selector==1?2:1);
    at=t->records+(unsigned int)(selector-1)*256;
    if(!b->host.write(b,id,at+1,basic_string_buffer,length) ||
       !b->host.write(b,id,at,(const char*)&size,1) ||
       !b->host.write(b,id,t->selector,(const char*)&selector,1)) b->error=BASIC_IO;
    if(b->error) { if(fresh) b->host.release(id); return; }
    b->string_store=id;
}
#endif
#ifndef BASIC_CONTROL_MODULE
void basic_string_dimension(basic* b,unsigned char variable,unsigned int bound) {
    unsigned char d[5],id,fresh,v,valid=1; unsigned int base=BASIC_STRING_DATA,at,n,bytes,end;
    fresh=(unsigned char)(b->string_store==BASIC_NO_STORE); id=b->string_store;
    if(fresh) { if(!initialize(b,&id)) return; }
    /* Derive the allocation end from committed descriptors; failed DIM never
     * consumes pool space. The descriptor's valid byte is written last. */
    for(v=0;v<26;++v) {
        if(!b->host.read(b,id,BASIC_STRING_DIRECTORY+(unsigned int)v*5,(char*)d,5)) goto io;
        if(d[0]) {
            if(v==variable) { b->error=BASIC_REDIM; goto fail; }
            at=(unsigned int)d[1]|((unsigned int)d[2]<<8);
            n=(unsigned int)d[3]|((unsigned int)d[4]<<8);
            if(d[0]!=1 || at<BASIC_STRING_DATA || n>(BASIC_STRING_BYTES-BASIC_STRING_DATA)/513-1 ||
               n+1>(BASIC_STRING_BYTES-at)/513) goto io;
            end=at+(n+1)*513; if(end>base) base=end;
        }
    }
    if(bound>(BASIC_STRING_BYTES-BASIC_STRING_DATA)/513-1 || bound+1>(BASIC_STRING_BYTES-base)/513) {
        b->error=BASIC_MEMORY; goto fail;
    }
    bytes=bound+1; memset(b->io,0,sizeof b->io);
    for(at=0;at<bytes;at+=n) {
        n=bytes-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
        if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; goto fail; }
        if(!b->host.write(b,id,base+at,b->io,n)) goto io;
    }
    d[1]=(unsigned char)base; d[2]=(unsigned char)(base>>8);
    d[3]=(unsigned char)bound; d[4]=(unsigned char)(bound>>8);
    at=BASIC_STRING_DIRECTORY+(unsigned int)variable*5;
    if(!b->host.write(b,id,at+1,(const char*)d+1,4) ||
       !b->host.write(b,id,at,(const char*)&valid,1)) goto io;
    b->string_store=id; return;
io: b->error=BASIC_IO;
fail: if(fresh) b->host.release(id);
}
#endif
#endif
