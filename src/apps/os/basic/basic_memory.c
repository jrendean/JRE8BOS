#include "basic_string.h"
#include "basic_value.h"
#include <string.h>
/* Select an ELSE without evaluating the skipped arm. Nested ELSE binds to the
 * nearest unmatched IF; strings, REM and prepared numeric atoms are opaque.
 * Keep this overlay's small literal destination scan local: linking the full
 * line-number helper grew this image on both CPUs. See
 * docs/basic/PARSER_CODE_AUDIT.md. */
static void branch(basic* b,unsigned char skip) {
    const char* p=b->cursor; unsigned char nesting=0,selected=0; unsigned int n=0,d;
    if(skip) {
        if(b->running) {
            const char* q=b->text; unsigned char found=0;
            while(q<p-4) {
                if((unsigned char)*q==BASIC_INLINE_NUMBER || (unsigned char)*q==BASIC_INLINE_SINGLE) { q+=BASIC_INLINE_SIZE(q); continue; }
                if(*q=='"') { ++q; while(*q && *q!='"') ++q; if(*q) ++q; continue; }
                if(basic_letter(*q)) {
                    if(basic_token(q,"IF")) found=1;
                    do { ++q; } while(basic_letter(*q) || (*q>='0' && *q<='9') || *q=='$');
                } else ++q;
            }
            if(!found) { b->error=BASIC_SYNTAX; return; }
        }
        while(*p) ++p;
    } else {
        while(*p) {
            if((unsigned char)*p==BASIC_INLINE_NUMBER || (unsigned char)*p==BASIC_INLINE_SINGLE) { p+=BASIC_INLINE_SIZE(p); continue; }
            if(*p=='"') { ++p; while(*p && *p!='"') ++p; if(*p) ++p; continue; }
            if(basic_letter(*p)) {
                if(basic_token(p,"REM")) { while(*p) ++p; break; }
                if(basic_token(p,"IF")) ++nesting;
                else if(basic_token(p,"ELSE")) {
                    if(!nesting) { p+=4; selected=1; break; }
                    --nesting;
                }
                do { ++p; } while(basic_letter(*p) || (*p>='0' && *p<='9') || *p=='$');
            } else ++p;
        }
        b->cursor=p; basic_spaces(b); p=b->cursor;
        if(selected && basic_boundary(p)) { b->error=BASIC_SYNTAX; return; }
        if(*p>='0' && *p<='9') {
            do {
                d=(unsigned char)(*p++-'0');
                if(n>3276U || (n==3276U && d>7)) { b->error=BASIC_RANGE; return; }
                n=n*10+d;
            } while(*p>='0' && *p<='9');
            if(!n || !basic_boundary(p)) b->error=n?BASIC_SYNTAX:BASIC_RANGE;
            else b->jump=n;
        }
    }
    b->cursor=p;
}
#ifdef JRE8BOS_APP
#include "basic_runtime.h"
#include "basic_io.h"
#include "app_bitmap_text.h"
static basic* text_current;
static unsigned char text_cancel(void) {
    if(text_current->host.cancel && text_current->host.cancel()) {
        text_current->error=BASIC_BREAK; return 1;
    }
    return 0;
}
static unsigned char comma(basic* b) {
    basic_spaces(b); if(*b->cursor!=',') { b->error=BASIC_SYNTAX; return 0; }
    ++b->cursor; return 1;
}
static void text_statement(basic* b) {
    app_bitmap_text_cursor cursor;
    basic_string_target target;
    const char* literal=0;
    unsigned int length=0,at=0,n;
    unsigned char size=0;
    int x,y,foreground=15,background=0;
    x=basic_expression(b); if(b->error || !comma(b)) return;
    y=basic_expression(b); if(b->error || !comma(b)) return;
    basic_spaces(b);
    if(*b->cursor=='"') {
        literal=++b->cursor;
        while(*b->cursor && *b->cursor!='"') ++b->cursor;
        if(!*b->cursor) { b->error=BASIC_SYNTAX; return; }
        length=(unsigned int)(b->cursor-literal); ++b->cursor;
    } else {
        if(!basic_string_target_parse(b,&target) || !basic_string_record(b,&target,&at,&size)) return;
        length=size; ++at;
    }
    basic_spaces(b);
    if(*b->cursor==',') {
        ++b->cursor; foreground=basic_expression(b); basic_spaces(b);
        if(*b->cursor==',') { ++b->cursor; background=basic_expression(b); }
    }
    if(b->error) return;
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
    if((unsigned int)x>=40 || (unsigned int)y>=30 ||
       (unsigned int)foreground>15 || (unsigned int)background>15) {
        b->error=BASIC_RANGE; return;
    }
    if(!((basic_runtime*)b)->graphics) { b->error=BASIC_UNSUPPORTED; return; }
    cursor.x=(unsigned char)x; cursor.y=(unsigned char)y;
    cursor.foreground=(unsigned char)foreground; cursor.background=(unsigned char)background;
    text_current=b;
    if(literal) { (void)app_bitmap_text(&cursor,(const unsigned char*)literal,length,text_cancel); return; }
    while(length && cursor.y<30) {
        n=length>BASIC_IO_BYTES?BASIC_IO_BYTES:length;
        if(!b->host.read(b,b->string_store,at,b->io,n)) { b->error=BASIC_IO; return; }
        if(!app_bitmap_text(&cursor,(const unsigned char*)b->io,n,text_cancel)) return;
        at+=n; length-=n;
    }
}
#endif
void basic_string_dimension(basic*,unsigned char,unsigned int);

#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma register-vars (on)
/* Statements here can evaluate expressions, but none can recursively
 * invoke a statement from this module. Keep their frames off the C stack. */
#pragma static-locals (on)
#endif
static void dimension(register basic* b) {
    unsigned char variable,id,header[2],string; unsigned int base,bytes,at,end_offset,n;
    int bound,second;
#ifndef JRE8BOS_APP
    unsigned char fresh;
#endif
    for(;;) {
        basic_spaces(b);
        if(!basic_letter(*b->cursor)) { b->error=BASIC_SYNTAX; return; }
        variable=(unsigned char)(basic_upper(*b->cursor++)-'A'); string=(unsigned char)(*b->cursor=='$'); if(string) ++b->cursor; basic_spaces(b);
        if(*b->cursor!='(') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; bound=basic_expression(b); basic_spaces(b); if(b->error) return;
        if(!string && *b->cursor==',') {
            ++b->cursor; second=basic_expression(b); basic_spaces(b);
            if(b->error) return;
            if((unsigned int)bound>127 || (unsigned int)second>255) { b->error=BASIC_SUBSCRIPT; return; }
            header[0]=(unsigned char)second; header[1]=(unsigned char)(128+bound);
            bound=(int)((bound+1U)*(second+1U)-1U);
        } else {
            header[0]=(unsigned char)bound; header[1]=(unsigned char)((unsigned int)bound>>8);
        }
        if(*b->cursor!=')') { b->error=BASIC_SYNTAX; return; }
        ++b->cursor; basic_spaces(b);
        if(!basic_boundary(b->cursor) && *b->cursor!=',') { b->error=BASIC_SYNTAX; return; }
        if(string) {
            if(bound<0) { b->error=BASIC_SUBSCRIPT; return; }
            basic_string_dimension(b,variable,(unsigned int)bound); if(b->error) return;
            if(*b->cursor!=',') return; ++b->cursor; continue;
        }
        if(b->arrays[variable]) { b->error=BASIC_REDIM; return; }
        if(bound<0) { b->error=BASIC_SUBSCRIPT; return; }
        if((unsigned int)bound>=((BASIC_ARRAY_BYTES-2)>>BASIC_CELL_SHIFT(b,variable))) { b->error=BASIC_MEMORY; return; }
        bytes=2+(((unsigned int)bound+1)<<BASIC_CELL_SHIFT(b,variable)); base=b->array_used;
        id=b->array_store;
#ifdef JRE8BOS_APP
        {
            basic_runtime* r=(basic_runtime*)b;
            if(id==BASIC_NO_STORE) {
                id=r->gw_swapped?b->active:r->gw_store;
                base=BASIC_GW_ARRAY_START;
            }
            if(id==BASIC_NO_STORE || bytes>(r->output.channel?BASIC_OUTPUT_BASE:BASIC_GW_BYTES)-base) { b->error=BASIC_MEMORY; return; }
        }
#else
        if(bytes>BASIC_ARRAY_BYTES-base) { b->error=BASIC_MEMORY; return; }
#endif
#ifndef JRE8BOS_APP
        fresh=(unsigned char)(id==BASIC_NO_STORE);
        if(fresh && !b->host.create("BASIC-AR",BASIC_ARRAY_BYTES,&id)) { b->error=BASIC_MEMORY; return; }
#endif
        end_offset=base+bytes; memset(b->io,0,sizeof b->io);
        for(at=base+2;at<end_offset;at+=n) {
            n=end_offset-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; break; }
            if(!b->host.write(b,id,at,b->io,n)) { b->error=BASIC_IO; break; }
        }
        if(!b->error && !b->host.write(b,id,base,(const char*)header,2)) b->error=BASIC_IO;
        if(b->error) {
#ifndef JRE8BOS_APP
            if(fresh) b->host.release(id);
#endif
            return;
        }
        b->array_store=id; b->array_used=end_offset; b->arrays[variable]=base+1;
        if(*b->cursor!=',') return; ++b->cursor;
    }
}
static void file(register basic* b,unsigned char operation) {
    const char* start; char name[BASIC_LINE_BYTES]; unsigned int length=0;
    basic_spaces(b);
#ifdef JRE8BOS_APP
    if(operation==BASIC_REQUEST_OUTPUT_OPEN) { memcpy(name,basic_string_buffer,OS_PATH_MAX); goto ready; }
#endif
    if(operation==BASIC_REQUEST_FILES && basic_boundary(b->cursor)) { name[0]=0; goto ready; }
    if(*b->cursor!='"') { b->error=BASIC_SYNTAX; return; }
    start=++b->cursor; while(*b->cursor && *b->cursor!='"') ++b->cursor;
    length=(unsigned int)(b->cursor-start);
    if(*b->cursor!='"' || !length || length>=BASIC_LINE_BYTES) { b->error=BASIC_SYNTAX; return; }
    memcpy(name,start,length); name[length]=0;
    ++b->cursor; basic_spaces(b);
    if(operation==BASIC_REQUEST_FILES?!basic_boundary(b->cursor):*b->cursor!=0) { b->error=BASIC_SYNTAX; return; }
ready:
    if(operation==BASIC_REQUEST_FILES) {
#ifdef JRE8BOS_APP
        basic_files(b,name);
#else
        b->error=BASIC_UNSUPPORTED;
#endif
        return;
    }
    if(operation==BASIC_REQUEST_SAVE || operation==BASIC_REQUEST_OUTPUT_OPEN) {
        static const char protected_names[]=
            "BASIC.COM\0BASIC.OVL\0BASICIO.OVL\0BASICSTR.OVL\0BASICMEM.OVL\0"
            "BASICCTL.OVL\0BASICDEV.OVL\0BASICFIL.OVL\0BASICEXT.OVL\0BASICRTC.OVL\0BASICNUM.OVL\0FWRITE.OVL\0";
        const char *leaf=name,*q=name,*blocked=protected_names;
        while(*q) { if(*q=='/' || *q=='\\' || *q==':') leaf=q+1; ++q; }
        while(*blocked) {
            q=basic_token(leaf,blocked);
            if(q && !*q) { b->error=BASIC_IO; return; }
            while(*blocked++) {}
        }
#ifdef JRE8BOS_APP
        if(operation==BASIC_REQUEST_OUTPUT_OPEN) {
            basic_output* out=&((basic_runtime*)b)->output;
            basic_runtime* r=(basic_runtime*)b;
            out->store=r->gw_swapped?b->active:r->gw_store;
            if(b->array_used>BASIC_OUTPUT_BASE) { b->error=BASIC_MEMORY; return; }
            if(!basic_store_write(b,out->store,BASIC_GW_BYTES-OS_PATH_MAX,name,OS_PATH_MAX)) {
                b->error=BASIC_IO; return;
            }
            out->channel=(unsigned char)basic_string_message.start;
            out->column=out->printing=0; out->used=0;
            return;
        }
        BASIC_WRITE_JOB.store=b->active;
        BASIC_WRITE_JOB.length=b->used;
        strcpy(BASIC_WRITE_JOB.name,name);
        strcpy(b->text,name); ((basic_runtime*)b)->save_pending=1;
        b->cursor=b->text+length;
#else
        if(!b->host.save) b->error=BASIC_UNSUPPORTED;
        else if(!b->host.save(name,b->active,b->used)) b->error=BASIC_IO;
        b->text[0]=0; b->cursor=b->text;
#endif
    } else { strcpy(b->text,name); b->pending=BASIC_PENDING_LOAD; }
}
void basic_memory_execute(register basic* b) {
    unsigned char request=b->request; b->request=0;
    if(request==BASIC_REQUEST_RANDOMIZE) {
        int seed=basic_expression(b); basic_spaces(b);
        if(b->error) return;
        if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
        b->random_seed=(unsigned int)seed&65535U;
        if(!b->random_seed) b->random_seed=1;
        return;
    }
#ifdef JRE8BOS_APP
    if(request==BASIC_REQUEST_OUTPUT_CLOSE) {
        /* Keep the fourth object slot available for strings. The spare
         * source prefix is idle until the next edit or engine reload. */
        basic_runtime* r=(basic_runtime*)b;
        basic_output* out=&r->output;
        basic_write_job* job=&BASIC_WRITE_JOB;
        unsigned int at=0,n;
        if(!basic_store_read(b,out->store,BASIC_GW_BYTES-OS_PATH_MAX,job->name,OS_PATH_MAX)) {
            b->error=BASIC_IO; return;
        }
        while(at<out->used) {
            if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
            n=out->used-at; if(n>BASIC_IO_BYTES) n=BASIC_IO_BYTES;
            if(!basic_store_read(b,out->store,BASIC_OUTPUT_BASE+at,b->io,n) ||
               !basic_store_write(b,b->spare,at,b->io,n)) { b->error=BASIC_IO; return; }
            at+=n;
        }
        job->store=b->spare; job->length=out->used;
        r->save_pending=2; b->request=BASIC_REQUEST_COMMIT;
        return;
    }
    if(request==BASIC_REQUEST_SPRITE) { basic_sprite_execute((basic_runtime*)b); return; }
    if(request==BASIC_REQUEST_LOCATE) {
        int x,y;
        x=basic_expression(b); if(b->error || !comma(b)) return;
        y=basic_expression(b); basic_spaces(b);
        if(b->error) return;
        if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
        if((unsigned int)x>=40 || (unsigned int)y>=30) { b->error=BASIC_RANGE; return; }
        if(!((basic_runtime*)b)->graphics) { b->error=BASIC_UNSUPPORTED; return; }
        ((basic_runtime*)b)->text_cursor.x=(unsigned char)x;
        ((basic_runtime*)b)->text_cursor.y=(unsigned char)y;
        ((basic_runtime*)b)->graphics&=251; return;
    }
    if(request==BASIC_REQUEST_TEXT) { text_statement(b); return; }
#endif
    if(request==BASIC_REQUEST_FALSE || request==BASIC_REQUEST_ELSE) {
        branch(b,(unsigned char)(request==BASIC_REQUEST_ELSE)); return;
    }
#ifndef JRE8BOS_APP
    if(request==BASIC_REQUEST_COMMIT) {
        unsigned char reading=(unsigned char)(basic_string_message.mid==BASIC_STRING_READ);
        basic_string_apply(b);
        if(reading && !b->error) b->request=BASIC_REQUEST_READ_MORE;
    }
    else
#endif
    if(request==BASIC_REQUEST_DIMENSION) dimension(b);
#ifndef JRE8BOS_APP
    else if(request==BASIC_REQUEST_NUMASSIGN) basic_numeric_assign(b);
#endif
    else if(request==BASIC_REQUEST_LOAD || request==BASIC_REQUEST_SAVE || request==BASIC_REQUEST_OUTPUT_OPEN || request==BASIC_REQUEST_FILES) {
        file(b,request); return;
    }
    else b->error=BASIC_UNSUPPORTED;
    basic_spaces(b); if(!b->error && !basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
}
