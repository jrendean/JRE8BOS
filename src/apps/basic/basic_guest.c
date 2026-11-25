#include "basic.h"
#include "basic_io.h"
#include "app_common.h"
#include "platform.h"
#include <string.h>

/* This adapter is part of BASIC.OVL, not resident frontend code. It always
 * bounces data through fixed RAM before entering the OS bank service. */
/* Read complete sectors to avoid repeating FAT traversal for every 64 bytes.
 * This overlay buffer is accessed only with flat mapping restored. */
static unsigned char file_buffer[512];
static unsigned char create(const char* name,unsigned int capacity,unsigned char* id) {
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
static void release(unsigned char id) { (void)app_mem_bank_object_release(id); }
static unsigned char write_store(basic* b,unsigned char id,unsigned int offset,const char* data,unsigned int length) {
    unsigned int n,done;
    while(length) {
        n=length>BASIC_IO_BYTES?BASIC_IO_BYTES:length;
        if(data!=b->io) memmove(b->io,data,n);
        if(app_mem_bank_object_write(id,offset,(const unsigned char*)b->io,n,&done)!=MEMORY_BANK_OK || done!=n) return 0;
        data+=n; offset+=n; length-=n;
    }
    return 1;
}
static unsigned char load(basic* b,const char* name,unsigned char id,unsigned int* length) {
    unsigned char handle,c; unsigned int got,i,out,total=0;
    fat_status_t status=app_file_open_read(name,&handle);
    if(status!=FAT_OK) return 0;
    for(;;) {
        status=app_file_read(handle,file_buffer,sizeof file_buffer,&got);
        if(status!=FAT_OK || !got) break;
        out=0;
        for(i=0;i<got;++i) {
            c=file_buffer[i];
            if(c=='\r') continue;
            if(!c || c>126 || (c<32 && c!='\n' && c!='\t')) { status=FAT_ERR_FORMAT; break; }
            file_buffer[out++]=c;
        }
        if(status!=FAT_OK) break;
        if(out>=BASIC_PROGRAM_BYTES-total) { status=FAT_ERR_FORMAT; break; }
        if(!write_store(b,id,total,(const char*)file_buffer,out)) { status=FAT_ERR_READ; break; }
        total+=out;
    }
    app_file_close(handle);
    if(status!=FAT_OK) return 0;
    *length=total; return 1;
}
void basic_guest_init(basic* b,const basic_host* frontend) {
    basic_host host;
    host=*frontend;
    host.create=create; host.release=release; host.read=basic_store_read; host.write=write_store; host.load=load;
    basic_init(b,&host);
}
