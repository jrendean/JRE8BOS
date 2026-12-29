#ifndef BASIC_STRING_H
#define BASIC_STRING_H
#include "basic.h"
#include "app_overlay_cache.h"
#ifdef JRE8BOS_APP
#define BASIC_STRING_WORK_LIMIT (512-APP_OVERLAY_CACHE_SCRATCH_BYTES)
#else
#define BASIC_STRING_WORK_LIMIT 512
#endif
unsigned char basic_format_number(int,char*);
unsigned char basic_string_start(const char*);
unsigned int basic_string_format(basic*);
void basic_string_assign(basic*);
void basic_string_execute(basic*);
void basic_input_cache_reset(const char*);
#if defined(BASIC_STRING_MODULE)
basic_single basic_string_random(basic*);
#endif
basic_number basic_string_number(basic*,unsigned char);
int basic_string_compare(basic*);
unsigned char basic_string_value(basic*);
unsigned char basic_needs_prepare(basic*);
void basic_prepare(basic*);
/* Shared transient editor/evaluation buffer; never part of fixed context. */
#if !defined(JRE8BOS_APP) || defined(BASIC_CONTROL_MODULE)
extern char basic_string_buffer[256];
#else
#define basic_string_buffer (basic_string_message.value)
#endif
typedef struct { unsigned int selector,records; } basic_string_target;
typedef struct {
    basic_string_target target;
    unsigned int length,start,count;
    unsigned char mid;
    char value[256];
} basic_string_mail;
/* The same mailbox carries one formatted PRINT item after evaluation unwinds. */
enum { BASIC_LCD_CLEAR=10,BASIC_LCD_LOCATE,BASIC_LCD_PRINT };
enum { BASIC_STRING_DISPLAY=2,BASIC_STRING_DISPLAY_READY,BASIC_STRING_READ };
/* LOAD owns the same 512-byte scratch only when no commit is pending. */
typedef char basic_string_mail_fits[(sizeof(basic_string_mail)<=BASIC_STRING_WORK_LIMIT)?1:-1];
#ifdef JRE8BOS_APP
#define basic_string_message (*(basic_string_mail*)0x4000U)
typedef struct { unsigned char valid; char date[10],time[8]; } basic_clock_mail;
#define BASIC_CLOCK_OFFSET (BASIC_STRING_WORK_LIMIT-sizeof(basic_clock_mail))
#define basic_clock_message (*(basic_clock_mail*)(0x4000U+BASIC_CLOCK_OFFSET))
unsigned char basic_clock_needed(basic*,unsigned char);
#else
extern basic_string_mail basic_string_message;
#endif
unsigned char basic_string_target_parse(basic*,basic_string_target*);
unsigned char basic_string_record(basic*,const basic_string_target*,unsigned int*,unsigned char*);
void basic_string_stage(basic*,const basic_string_target*,unsigned int,unsigned int,unsigned int,unsigned char);
void basic_memory_execute(basic*);
void basic_files(basic*,const char*);
void basic_channels_reset(basic*);
void basic_inline_number(char*,const char*,int,unsigned char);
void basic_string_dimension(basic*,unsigned char,unsigned int);
void basic_string_commit(basic*,const basic_string_target*,unsigned int);
/* Apply one staged assignment after its evaluator has unwound. */
void basic_string_apply(basic*);

#endif
