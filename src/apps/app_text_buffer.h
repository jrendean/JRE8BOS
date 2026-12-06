#ifndef APP_TEXT_BUFFER_H
#define APP_TEXT_BUFFER_H
/* Storage and scratch must remain visible during a bank-service call. The gap
 * leaves edits near the cursor cheap; neither terminal nor FAT belongs here. */
#define APP_TEXT_CHUNK 64
typedef unsigned char (*app_text_transfer)(void*,unsigned int,unsigned char*,unsigned int,unsigned char);
typedef struct {
    app_text_transfer transfer;
    void* context;
    unsigned int capacity, gap_start, gap_end, cache_at;
    unsigned char cache_size, fault;
    unsigned char scratch[APP_TEXT_CHUNK], cache[APP_TEXT_CHUNK];
} app_text_buffer;
void app_text_init(app_text_buffer*,unsigned int,app_text_transfer,void*);
unsigned int app_text_length(const app_text_buffer*);
int app_text_get(app_text_buffer*,unsigned int);
unsigned char app_text_move_gap(app_text_buffer*,unsigned int);
unsigned char app_text_insert(app_text_buffer*,unsigned int,unsigned char);
/* Commit <=APP_TEXT_CHUNK bytes already staged in scratch at the current gap. */
unsigned char app_text_insert_scratch(app_text_buffer*,unsigned char);
unsigned char app_text_delete(app_text_buffer*,unsigned int,unsigned int);
#endif
