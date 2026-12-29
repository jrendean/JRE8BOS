#include "basic_channels.h"
#include "platform.h"
#include "app_lcd.h"
#include "basic_io.h"
#include "basic_string.h"
#include "basic_value.h"
#include "app_bitmap.h"
#include "app_sprite_load.h"
#include "app_vera_gfx.h"
#include <stddef.h>
#include <string.h>
static basic* current;
static app_text_reader reader;
static unsigned char checkpoint(void) {
    if(current->host.cancel && current->host.cancel()) { current->error=BASIC_BREAK; return 1; }
    return 0;
}
static void sprite_load(basic* b) {
    char *start,*last; unsigned char image=0,mask;
    basic_runtime* r=(basic_runtime*)b;
    basic_spaces(b); if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    start=(char*)++b->cursor;
    while(*b->cursor && *b->cursor!='"') ++b->cursor;
    last=(char*)b->cursor;
    if(*last!='"' || last==start) { b->error=BASIC_SYNTAX; return; }
    ++b->cursor; basic_spaces(b);
    if(*b->cursor==',') {
        ++b->cursor; basic_spaces(b);
        if(*b->cursor<'0' || *b->cursor>'9') { b->error=BASIC_SYNTAX; return; }
        image=(unsigned char)(*b->cursor++-'0'); basic_spaces(b);
        if(image>3) { b->error=BASIC_RANGE; return; }
    }
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    if(!r->graphics) { b->error=BASIC_UNSUPPORTED; return; }
    app_vera_hide_app_sprites(4);
    mask=BASIC_SPRITE_IMAGE_MASK(image); r->graphics&=(unsigned char)~mask;
    *last=0;
    if(app_sprite_load_16(start,BASIC_SPRITE_IMAGE_ADDRESS(image),(unsigned char*)b->io,checkpoint)) r->graphics|=mask;
    else if(!b->error) b->error=BASIC_IO;
    *last='"';
}

static unsigned char channel(basic* b,unsigned char require_hash) {
    unsigned char n;
    basic_spaces(b);
    if(*b->cursor=='#') { ++b->cursor; basic_spaces(b); }
    else if(require_hash) { b->error=BASIC_SYNTAX; return 0; }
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
#ifdef __CC65__
#pragma static-locals (push, on)
#endif
static void open_channel(register basic* b) {
    basic_runtime* r=(basic_runtime*)b;
    unsigned char n,length=0,handle;
    int first; unsigned char output;
    basic_spaces(b);
    if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    ++b->cursor;
    while(*b->cursor && *b->cursor!='"') {
        if(length==OS_PATH_MAX-1) { b->error=BASIC_RANGE; return; }
        basic_string_buffer[length++]=*b->cursor++;
    }
    if(!length || *b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    memset(basic_string_buffer+length,0,OS_PATH_MAX-length); ++b->cursor;
    if(!basic_word(b,"FOR")) { b->error=BASIC_SYNTAX; return; }
    output=basic_word(b,"OUTPUT");
    if(!output && basic_word(b,"APPEND")) output=2;
    if((!output && !basic_word(b,"INPUT")) || !basic_word(b,"AS")) { b->error=BASIC_SYNTAX; return; }
    n=channel(b,0); if(b->error || !boundary(b)) return;
    if(r->file_handles[n]!=OS_INVALID_HANDLE || r->output.channel==n+1) { b->error=BASIC_IO; return; }
    if(output) {
        if(r->output.channel) { b->error=BASIC_IO; return; }
        basic_string_message.start=n+1;
        basic_string_message.count=output-1;
        b->request=BASIC_REQUEST_OUTPUT_OPEN; return;
    }
    if(app_file_open_read(basic_string_buffer,&handle)!=FAT_OK) {
        b->error=BASIC_IO; return;
    }
    r->file_handles[n]=handle;
    memset(&reader,0,sizeof reader);
    first=app_text_peek(handle,&reader,checkpoint);
    if(first<-APP_TEXT_EOF) { if(!b->error) b->error=BASIC_IO; return; }
    r->values[BASIC_CHANNEL_EOF+n]=reader.eof?-1:0;
    if(!b->host.write(b,r->service_store,offset(n),(const char*)&reader,sizeof reader)) b->error=BASIC_IO;
}
#ifdef __CC65__
#pragma static-locals (pop)
#endif
static void close_channel(basic* b) {
    basic_runtime* r=(basic_runtime*)b; unsigned char n;
    if(basic_boundary(b->cursor)) {
        basic_spaces(b);
        if(r->output.channel) b->request=BASIC_REQUEST_OUTPUT_CLOSE;
        basic_channels_reset(b);
        return;
    }
    n=channel(b,0); if(b->error || !boundary(b)) return;
    if(r->output.channel==n+1) { b->request=BASIC_REQUEST_OUTPUT_CLOSE; return; }
    if(r->file_handles[n]!=OS_INVALID_HANDLE)
        app_file_close((unsigned char)r->file_handles[n]);
    r->file_handles[n]=OS_INVALID_HANDLE; r->values[BASIC_CHANNEL_EOF+n]=-1;
}
static void line_input(basic* b) {
    basic_runtime* r=(basic_runtime*)b;
    basic_string_target target;
    unsigned char n,status,handle; unsigned int length;
    n=channel(b,1); if(b->error) return;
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
static void lcd_write(basic* b) {
    basic_runtime* r=(basic_runtime*)b;
    basic_string_mail* m=&basic_string_message;
    unsigned char i;
    /* Every restore resets driver callbacks. Only the first access resets
     * the LCD itself, so other statements preserve the cursor and text. */
    app_lcd_attach();
    if(!r->lcd_ready) lcd_init();
    else if(m->mid==BASIC_LCD_CLEAR) lcd_clear();
    if(m->mid==BASIC_LCD_LOCATE) lcd_goto((unsigned char)m->start,(unsigned char)m->count);
    if(m->mid==BASIC_LCD_PRINT) {
        for(i=0;i<m->length && app_lcd_ok();++i) {
            if(checkpoint()) break;
            lcd_putc(m->value[i]);
        }
    }
    r->lcd_ready=app_lcd_ok();
    if(!r->lcd_ready) b->error=BASIC_IO;
}
static void execute(basic* b) {
    unsigned char request=b->request; b->request=0; current=b;
    b->host.read=basic_store_read; b->host.write=basic_store_write;
    if(!checkpoint()) {
        if(request==BASIC_REQUEST_LCD_WRITE) lcd_write(b);
        else if(request==BASIC_REQUEST_OPEN) open_channel(b);
        else if(request==BASIC_REQUEST_CLOSE) close_channel(b);
        else if(request==BASIC_REQUEST_LINE_INPUT) line_input(b);
        else if(request==BASIC_REQUEST_SPRLOAD) sprite_load(b);
        else if(request==BASIC_REQUEST_CIRCLE) {
            basic_runtime* r=(basic_runtime*)b;
            int v[4]; unsigned char n=basic_arguments(b,v,4),color;
            if(!b->error && (n<3 || !boundary(b))) b->error=BASIC_SYNTAX;
            if(!b->error && ((unsigned int)v[0]>=320 || (unsigned int)v[1]>=240 ||
               (unsigned int)v[2]>319 || (n==4 && (unsigned int)v[3]>15))) b->error=BASIC_RANGE;
            if(!b->error && !(r->graphics&1)) b->error=BASIC_UNSUPPORTED;
            if(!b->error) {
                if(n==4) color=(unsigned char)v[3];
                else if(!basic_store_read(b,r->service_store,BASIC_STATE_OFFSET+offsetof(basic_device_state,color),(char*)&color,1)) b->error=BASIC_IO;
                if(!b->error) (void)app_bitmap_circle(v[0],v[1],v[2],color,checkpoint);
            }
        }
        else if(request==BASIC_REQUEST_SCROLL) {
            basic_runtime* r=(basic_runtime*)b;
            int v[2]; unsigned char n=basic_arguments(b,v,2),background;
            if(!b->error && (n<1 || !boundary(b))) b->error=BASIC_SYNTAX;
            if(!b->error && ((unsigned int)v[0]-1U>=30 || (n==2 && (unsigned int)v[1]>15))) b->error=BASIC_RANGE;
            if(!b->error && !(r->graphics&1)) b->error=BASIC_UNSUPPORTED;
            if(!b->error) {
                if(!basic_store_read(b,r->service_store,BASIC_STATE_OFFSET+offsetof(basic_device_state,background),(char*)&background,1)) b->error=BASIC_IO;
                else if(!app_bitmap_scroll_up((unsigned char)(v[0]*8),n==2?(unsigned char)v[1]:background,checkpoint)) {
                    if(!b->error) b->error=BASIC_IO;
                } else {
                    if(r->graphics&4) r->text_cursor.x=r->text_cursor.y=0;
                    r->graphics&=251;
                    r->text_cursor.y=r->text_cursor.y<v[0]?0:(unsigned char)(r->text_cursor.y-v[0]);
                }
            }
        }
        else b->error=BASIC_SYNTAX;
    }
    if(b->error) basic_channels_reset(b);
}
const basic_io_api app_overlay_api={{app_overlay_store},execute};
