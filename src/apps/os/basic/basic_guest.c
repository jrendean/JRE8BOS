#include "basic.h"
#include "basic_io.h"
#include "basic_value.h"
#include "basic_channels.h"
#include "app_common.h"
#include "platform.h"
#include "app_overlay.h"
#include <string.h>

/* This adapter is part of BASIC.OVL, not resident frontend code. It always
 * bounces data through fixed RAM before entering the OS bank service. */
/* Read complete sectors to avoid repeating FAT traversal for every 64 bytes.
 * This overlay buffer is accessed only with flat mapping restored. */
#define file_buffer ((unsigned char*)APP_OVERLAY_SCRATCH)
static unsigned char load(basic* b,const char* name,unsigned char id,unsigned int* length) {
    unsigned char handle,c; unsigned int got,i,out,total=0;
    fat_status_t status=app_file_open_read(name,&handle);
    if(status!=FAT_OK) return 0;
    for(;;) {
        status=app_file_read(handle,file_buffer,APP_OVERLAY_SCRATCH_BYTES,&got);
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
        if(!basic_store_write(b,id,total,(const char*)file_buffer,out)) { status=FAT_ERR_READ; break; }
        total+=out;
    }
    app_file_close(handle);
    if(status!=FAT_OK) return 0;
    *length=total; return 1;
}
static void bind(basic_host* host) {
    host->create=basic_store_create; host->release=basic_store_release;
    host->read=basic_store_read; host->write=basic_store_write; host->load=load;
}
void basic_guest_init(basic* b,const basic_host* frontend) {
    static basic_host host;
    host=*frontend;
    bind(&host);
    basic_init(b,&host);
}

/* Numeric targets can recurse. Unwind the interpreter before evaluating them,
 * then resume in the same engine image instead of swapping BASICMEM twice. */
static unsigned char finish(basic* b) {
    while(b->request==BASIC_REQUEST_NUMASSIGN && !b->error) {
        b->request=0; basic_numeric_assign(b); basic_spaces(b);
        if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
        (void)basic_resume(b);
    }
    if(b->error || b->stopped) basic_channels_reset(b);
    return b->error;
}
unsigned char basic_guest_resume(basic* b) {
    bind(&b->host);
    (void)basic_resume(b); return finish(b);
}
unsigned char basic_guest_load(basic* b,const char* name) {
    bind(&b->host);
    (void)basic_load(b,name); return finish(b);
}
unsigned char basic_guest_submit(basic* b,const char* text) {
    bind(&b->host);
    (void)basic_submit(b,text); return finish(b);
}
