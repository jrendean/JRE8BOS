#ifndef JRE8BOS_BASIC_H
#define JRE8BOS_BASIC_H
/* Feasibility profile, not a frozen language/storage ABI. */
#define BASIC_PROGRAM_BYTES 512
#define BASIC_LINE_BYTES 80
#define BASIC_DEPTH 4
typedef struct basic basic;
typedef struct {
    void (*putc)(char c);
    unsigned char (*cancel)(void);
    /* Load must return NUL-terminated LF text fitting capacity, or fail. */
    unsigned char (*load)(const char *name,char *text,unsigned int capacity);
    unsigned char (*save)(const char *name,const char *text,unsigned int length);
    unsigned char (*led)(unsigned int index,unsigned int on);
} basic_host;
struct basic {
    char program[BASIC_PROGRAM_BYTES],scratch[BASIC_PROGRAM_BYTES];
    int variables[26];
    const basic_host *host;
    const char *cursor;
    unsigned int used,line,jump;
    unsigned char error,depth,stopped;
};
enum { BASIC_OK,BASIC_SYNTAX,BASIC_RANGE,BASIC_FULL,BASIC_DIVZERO,
       BASIC_MISSING_LINE,BASIC_BREAK,BASIC_IO,BASIC_UNSUPPORTED };
void basic_init(basic *b,const basic_host *host);
unsigned char basic_submit(basic *b,const char *text);
unsigned char basic_load(basic *b,const char *name);
void basic_report(basic *b);
#endif
