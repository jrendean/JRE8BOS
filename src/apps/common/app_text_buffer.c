#include "app_text_buffer.h"
#ifndef APP_EDITOR_DEFER
void app_text_init(app_text_buffer* b,unsigned int capacity,app_text_transfer transfer,void* context) {
    b->transfer=transfer; b->context=context; b->capacity=capacity;
    b->gap_start=0; b->gap_end=capacity; b->cache_size=b->fault=0;
}
#endif
unsigned int app_text_length(const app_text_buffer* b) { return b->capacity-(b->gap_end-b->gap_start); }
static unsigned char io(app_text_buffer* b,unsigned int at,unsigned int n,unsigned char write) {
    if(!b->transfer(b->context,at,b->scratch,n,write)) { b->fault=1; return 0; }
    return 1;
}
int app_text_get(app_text_buffer* b,unsigned int at) {
    unsigned int physical,n;
    if(at>=app_text_length(b)) return -1;
    physical=at<b->gap_start?at:at+b->gap_end-b->gap_start;
    if(!b->cache_size || physical<b->cache_at || physical-b->cache_at>=b->cache_size) {
        n=b->capacity-physical; if(n>APP_TEXT_CHUNK) n=APP_TEXT_CHUNK;
        if(!b->transfer(b->context,physical,b->cache,n,0)) { b->fault=1; return -1; }
        b->cache_at=physical; b->cache_size=(unsigned char)n;
    }
    return b->cache[physical-b->cache_at];
}
#ifndef APP_EDITOR_DEFER
unsigned char app_text_move_gap(app_text_buffer* b,unsigned int at) {
    unsigned int n,gap=b->gap_end-b->gap_start;
    if(at>app_text_length(b)) return 0;
    b->cache_size=0;
    if(!gap) { b->gap_start=b->gap_end=at; return 1; }
    while(b->gap_start!=at) {
        n=at>b->gap_start?at-b->gap_start:b->gap_start-at;
        if(n>APP_TEXT_CHUNK) n=APP_TEXT_CHUNK;
        /* Read the whole chunk before writing: scratch handles overlap even
         * when the gap is smaller than n. Moving toward the target ensures
         * the next unread chunk is outside this write's destination. */
        if(at<b->gap_start) {
            if(!io(b,b->gap_start-n,n,0) || !io(b,b->gap_end-n,n,1)) return 0;
            b->gap_start-=n; b->gap_end-=n;
        } else {
            if(!io(b,b->gap_end,n,0) || !io(b,b->gap_start,n,1)) return 0;
            b->gap_start+=n; b->gap_end+=n;
        }
    }
    return 1;
}
#endif
unsigned char app_text_insert(app_text_buffer* b,unsigned int at,unsigned char c) {
#ifdef APP_EDITOR_DEFER
    if(at!=b->gap_start || b->gap_start==b->gap_end) return 0;
    b->scratch[0]=c;if(!io(b,b->gap_start,1,1)) return 0;
    ++b->gap_start;b->cache_size=0;return 1;
#else
    if(b->gap_start==b->gap_end || !app_text_move_gap(b,at)) return 0;
    b->scratch[0]=c;
    return app_text_insert_scratch(b,1);
#endif
}
#ifndef APP_EDITOR_DEFER
unsigned char app_text_insert_scratch(app_text_buffer* b,unsigned char n) {
    if(n>APP_TEXT_CHUNK || n>b->gap_end-b->gap_start) return 0;
    if(n && !io(b,b->gap_start,n,1)) return 0;
    b->gap_start+=n;b->cache_size=0;return 1;
}
#endif
unsigned char app_text_delete(app_text_buffer* b,unsigned int at,unsigned int n) {
    if(at>app_text_length(b) || n>app_text_length(b)-at) return 0;
    /* Backspace/undo immediately before the gap need no read/copy at all. */
    if(at+n==b->gap_start) {b->gap_start=at;b->cache_size=0;return 1;}
#ifdef APP_EDITOR_DEFER
    return 0; /* Nonlocal deletion is dispatched to the shared library. */
#else
    if(!app_text_move_gap(b,at)) return 0;
    b->gap_end+=n; b->cache_size=0; return 1;
#endif
}
