#ifndef JRE8BOS_BASIC_H
#define JRE8BOS_BASIC_H
/* Feasibility profile, not a frozen language/storage ABI. */
#ifndef BASIC_PROGRAM_BYTES
#define BASIC_PROGRAM_BYTES 32768U
#endif
#define BASIC_LINE_BYTES 80
#define BASIC_DEPTH 4
#define BASIC_IO_BYTES 64
#define BASIC_NO_STORE 255
#define BASIC_FOR_DEPTH 8
#define BASIC_CALL_DEPTH 8
typedef struct { unsigned int row; unsigned char column; } basic_position;
typedef struct {
    basic_position resume;
    int limit,step;
    unsigned char variable,call_depth;
} basic_for_frame;
typedef struct { basic_position resume; unsigned char for_depth; } basic_call_frame;
typedef struct basic basic;
/* Stores contain exact byte ranges, without a serialized NUL or native
 * pointers. Read/write callbacks succeed only for the complete request. LOAD
 * normalizes into the supplied staging store and returns its byte length.
 * A failed create must release partial allocations; release owns the store's
 * banks. Callbacks remain at stable addresses across matching overlay reloads. */
typedef struct {
    void (*putc)(char c);
    unsigned char (*cancel)(void);
    unsigned char (*load)(basic*,const char*,unsigned char,unsigned int*);
    unsigned char (*save)(const char*,unsigned char,unsigned int);
    unsigned char (*led)(unsigned int index,unsigned int on);
    unsigned char (*create)(const char*,unsigned int,unsigned char*);
    void (*release)(unsigned char);
    unsigned char (*read)(basic*,unsigned char,unsigned int,char*,unsigned int);
    unsigned char (*write)(basic*,unsigned char,unsigned int,const char*,unsigned int);
    int (*key)(void); /* Nonblocking: -1=no character, otherwise unsigned byte. */
} basic_host;
struct basic {
    basic_host host;
    char text[BASIC_LINE_BYTES],io[BASIC_IO_BYTES];
    int variables[26];
    const char *cursor;
    unsigned int used,line,jump;
    unsigned char active,spare;
    unsigned char error,depth,stopped;
    basic_position pc;
    unsigned int next_row;
    unsigned char running,flow,for_count,call_count;
    basic_for_frame loops[BASIC_FOR_DEPTH];
    basic_call_frame calls[BASIC_CALL_DEPTH];
    basic_position data;
    unsigned char data_active,request,input_cr;
};
enum { BASIC_OK,BASIC_SYNTAX,BASIC_RANGE,BASIC_FULL,BASIC_DIVZERO,
       BASIC_MISSING_LINE,BASIC_BREAK,BASIC_IO,BASIC_UNSUPPORTED,
       BASIC_LOOP,BASIC_RETURN,BASIC_STACK,BASIC_OUT_DATA,BASIC_BAD_DATA };
enum { BASIC_REQUEST_NONE,BASIC_REQUEST_INPUT,BASIC_REQUEST_READ,BASIC_REQUEST_RESTORE };
void basic_init(basic *b,const basic_host *host);
void basic_destroy(basic *b);
unsigned char basic_submit(basic *b,const char *text);
/* A request yields with fixed execution state intact. The frontend must run
 * BASICIO, restore the engine and resume, including after an I/O error. */
unsigned char basic_resume(basic* b);
unsigned char basic_load(basic *b,const char *name);
void basic_report(basic *b);
#endif
