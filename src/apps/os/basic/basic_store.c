/* Bank transfers never re-enter the interpreter. Keep the counters out of
 * the recursive expression stack on 6502. Each call initializes them. */
#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma static-locals (on)
#endif
#include "basic_io.h"
#include "app_common.h"
#include <string.h>
/* Linked into each module that reads source. Its code may be in the bank
 * window; only the resident service maps it, restoring flat RAM before return. */
unsigned char basic_store_read(basic* b,unsigned char id,unsigned int offset,char* data,unsigned int length) {
    unsigned int n,done;
    while(length) {
        n=length>BASIC_IO_BYTES?BASIC_IO_BYTES:length;
        if(app_mem_bank_object_read(id,offset,(unsigned char*)b->io,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        if(data!=b->io) memmove(data,b->io,n);
        data+=n; offset+=n; length-=n;
    }
    return 1;
}

#if !defined(BASIC_STRING_MODULE) && !defined(BASIC_IO_MODULE)
unsigned char basic_store_create(const char* name,unsigned int capacity,unsigned char* id) {
    unsigned char banks[MEMORY_BANK_OBJECT_MAX_BANKS],count=0,object,status;
    unsigned int remaining=capacity;
    while(remaining) {
        status=app_mem_bank_alloc(&banks[count]);
        if(status!=MEMORY_BANK_OK) break;
        ++count;
        remaining=remaining>MEMORY_BANK_WINDOW_SIZE?remaining-MEMORY_BANK_WINDOW_SIZE:0;
    }
    if(!remaining) {
        status=app_mem_bank_object_register(name,capacity,banks,count,&object);
        if(status==MEMORY_BANK_OK) { *id=object; return 1; }
    }
    while(count) app_mem_bank_free(banks[--count]);
    return 0;
}
void basic_store_release(unsigned char id) { (void)app_mem_bank_object_release(id); }
#endif
#ifndef BASIC_STRING_MODULE
unsigned char basic_store_write(basic* b,unsigned char id,unsigned int offset,const char* data,unsigned int length) {
    unsigned int n,done;
    while(length) {
        n=length>BASIC_IO_BYTES?BASIC_IO_BYTES:length;
        if(data!=b->io) memmove(b->io,data,n);
        if(app_mem_bank_object_write(id,offset,(const unsigned char*)b->io,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        data+=n; offset+=n; length-=n;
    }
    return 1;
}
#endif
