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
