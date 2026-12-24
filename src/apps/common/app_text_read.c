#include "app_text_read.h"
#include "app_common.h"

int app_text_peek(unsigned char handle,app_text_reader* r,unsigned char (*checkpoint)(void)) {
    unsigned int got;
    if(r->count>APP_TEXT_READ_BYTES || r->position>r->count || r->eof>1) return -APP_TEXT_IO;
    if(r->position==r->count) {
        if(r->eof) return -APP_TEXT_EOF;
        if(checkpoint && checkpoint()) return -APP_TEXT_BREAK;
        if(app_file_read(handle,r->bytes,APP_TEXT_READ_BYTES,&got)!=FAT_OK || got>APP_TEXT_READ_BYTES)
            return -APP_TEXT_IO;
        r->position=0; r->count=(unsigned char)got;
        if(!got) { r->eof=1; return -APP_TEXT_EOF; }
    }
    return r->bytes[r->position];
}
unsigned char app_text_read_line(unsigned char handle,app_text_reader* r,char* text,
                                unsigned int limit,unsigned int* length,unsigned char (*checkpoint)(void)) {
    unsigned int n=0; int c=app_text_peek(handle,r,checkpoint);
    *length=0;
    if(c<0) return (unsigned char)-c;
    for(;;) {
        c=app_text_peek(handle,r,checkpoint);
        if(c<0) { if(c!=-APP_TEXT_EOF) return (unsigned char)-c; break; }
        ++r->position;
        if(c=='\r' || c=='\n') {
            if(c=='\r') {
                c=app_text_peek(handle,r,checkpoint);
                if(c=='\n') ++r->position;
                else if(c<0 && c!=-APP_TEXT_EOF) return (unsigned char)-c;
            }
            break;
        }
        if(n==limit) return APP_TEXT_LONG;
        text[n++]=(char)c;
    }
    c=app_text_peek(handle,r,checkpoint);
    if(c<0 && c!=-APP_TEXT_EOF) return (unsigned char)-c;
    *length=n; return APP_TEXT_OK;
}
