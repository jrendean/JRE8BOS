#include "basic_channels.h"
#include "basic_io.h"
#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
static basic* current;
static app_text_reader reader;
static unsigned char checkpoint(void) {
    if(current->host.cancel && current->host.cancel()) { current->error=BASIC_BREAK; return 1; }
    return 0;
}
static unsigned char channel(basic* b) {
    unsigned char n;
    basic_spaces(b);
    if(*b->cursor!='#') { b->error=BASIC_SYNTAX; return 0; }
    ++b->cursor; basic_spaces(b);
    if(*b->cursor<'0' || *b->cursor>'9') { b->error=BASIC_SYNTAX; return 0; }
    n=(unsigned char)(*b->cursor-'0');
    if(n<1 || n>BASIC_CHANNELS) { b->error=BASIC_RANGE; return 0; }
    ++b->cursor;
    if(*b->cursor>='0' && *b->cursor<='9') { b->error=BASIC_RANGE; return 0; }
    basic_spaces(b); return (unsigned char)(n-1);
}
static unsigned char boundary(basic* b) {
    basic_spaces(b); if(basic_boundary(b->cursor)) return 1;
    b->error=BASIC_SYNTAX; return 0;
}
static unsigned int offset(unsigned char n) {
    return BASIC_CHANNEL_OFFSET+(unsigned int)n*sizeof reader;
}
static void open_channel(basic* b) {
    basic_runtime* r=(basic_runtime*)b;
    char path[OS_PATH_MAX]; unsigned char n,length=0,handle;
    int first;
    basic_spaces(b);
    if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor;
    while(*b->cursor && *b->cursor!='"') {
        if(length==sizeof path-1) { b->error=BASIC_RANGE; return; }
        path[length++]=*b->cursor++;
    }
    if(!length || *b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    path[length]=0; ++b->cursor;
    if(!basic_word(b,"FOR") || !basic_word(b,"INPUT") || !basic_word(b,"AS")) { b->error=BASIC_SYNTAX; return; }
    n=channel(b); if(b->error || !boundary(b)) return;
    if(r->file_handles[n]!=OS_INVALID_HANDLE || app_file_open_read(path,&handle)!=FAT_OK) {
        b->error=BASIC_IO; return;
    }
    r->file_handles[n]=handle;
    memset(&reader,0,sizeof reader);
    first=app_text_peek(handle,&reader,checkpoint);
    if(first<-APP_TEXT_EOF) { if(!b->error) b->error=BASIC_IO; return; }
    r->values[BASIC_CHANNEL_EOF+n]=reader.eof?-1:0;
    if(!b->host.write(b,r->service_store,offset(n),(const char*)&reader,sizeof reader)) b->error=BASIC_IO;
}
static void close_channel(basic* b) {
    basic_runtime* r=(basic_runtime*)b; unsigned char n;
    if(basic_boundary(b->cursor)) { basic_spaces(b); basic_channels_reset(b); return; }
    n=channel(b); if(b->error || !boundary(b)) return;
    if(r->file_handles[n]!=OS_INVALID_HANDLE)
        app_file_close((unsigned char)r->file_handles[n]);
    r->file_handles[n]=OS_INVALID_HANDLE; r->values[BASIC_CHANNEL_EOF+n]=-1;
}
static void line_input(basic* b) {
    basic_runtime* r=(basic_runtime*)b;
    basic_string_target target;
    unsigned char n,status,handle; unsigned int length;
    n=channel(b); if(b->error) return;
    if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor;
    if(!basic_string_target_parse(b,&target) || !boundary(b)) return;
    if(r->file_handles[n]==OS_INVALID_HANDLE) { b->error=BASIC_IO; return; }
    handle=(unsigned char)r->file_handles[n];
    if(!b->host.read(b,r->service_store,offset(n),(char*)&reader,sizeof reader)) { b->error=BASIC_IO; return; }
    status=app_text_read_line(handle,&reader,basic_string_buffer,255,&length,checkpoint);
    if(status!=APP_TEXT_OK) {
        if(!b->error) b->error=status==APP_TEXT_LONG?BASIC_STRING_LONG:status==APP_TEXT_BREAK?BASIC_BREAK:BASIC_IO;
        return;
    }
    r->values[BASIC_CHANNEL_EOF+n]=reader.eof?-1:0;
    if(!b->host.write(b,r->service_store,offset(n),(const char*)&reader,sizeof reader)) { b->error=BASIC_IO; return; }
    basic_string_stage(b,&target,length,1,255,0);
}
static void execute(basic* b) {
    unsigned char request=b->request; b->request=0; current=b;
    b->host.read=basic_store_read; b->host.write=basic_store_write;
    if(!checkpoint()) {
        if(request==BASIC_REQUEST_OPEN) open_channel(b);
        else if(request==BASIC_REQUEST_CLOSE) close_channel(b);
        else if(request==BASIC_REQUEST_LINE_INPUT) line_input(b);
        else b->error=BASIC_SYNTAX;
    }
    if(b->error) basic_channels_reset(b);
}
const basic_io_api app_overlay_api={{app_overlay_store},execute};
