#ifndef JRE8BOS_BASIC_H
#define JRE8BOS_BASIC_H
/* Feasibility profile, not a frozen language/storage ABI. */
#ifndef BASIC_PROGRAM_BYTES
#define BASIC_PROGRAM_BYTES 32768U
#endif
#define BASIC_LINE_BYTES 80
#define BASIC_DEPTH 4
#ifndef BASIC_IO_BYTES
#define BASIC_IO_BYTES 64
#endif
#define BASIC_NO_STORE 255
#ifdef JRE8BOS_APP
#define BASIC_SOURCE_A_BYTES 65535U
#else
#define BASIC_SOURCE_A_BYTES BASIC_PROGRAM_BYTES
#endif
#define BASIC_FOR_DEPTH 8
#define BASIC_WHILE_FRAME 26 /* outside the numeric variable range */
#define BASIC_CALL_DEPTH 8
#define BASIC_ARRAY_BYTES BASIC_PROGRAM_BYTES
/* Scalars, array directory and fixed double records; values stay <=255. */
#ifndef BASIC_STRING_BYTES
#define BASIC_STRING_BYTES 65535U
#endif
#define BASIC_STRING_DIRECTORY 13338U
#define BASIC_STRING_DATA 13468U
#define BASIC_SCALAR_OFFSET 0xFFFFU
typedef struct { unsigned char variable; unsigned int offset; } basic_target;
typedef struct { unsigned int row; unsigned char column; } basic_position;
#ifdef JRE8BOS_APP
#include "basic_real.h"
typedef basic_single basic_number;
#else
typedef int basic_number;
#endif
typedef struct {
    basic_position resume;
    basic_number limit,step;
    unsigned char variable,call_depth;
} basic_for_frame;
typedef struct { basic_position resume; unsigned char for_depth; } basic_call_frame;
typedef struct basic basic;
#ifdef JRE8BOS_APP
/* The fixed arithmetic service calls the current overlay for a primary.
 * A statement cannot yield while this callback is live. */
typedef basic_single (*basic_atom_fn)(basic*);
typedef unsigned char (*basic_match_fn)(basic*,const char*);
typedef struct {
    basic_single (*evaluate)(basic*,basic_atom_fn,basic_match_fn);
    basic_single (*number)(int);
    unsigned char (*integer)(basic_single,int*);
    unsigned char (*apply)(basic_single*,basic_single,char);
    basic_single (*literal)(basic*);
    basic_single* scalars;
    unsigned char* integer_name;
    signed char (*order)(basic_single,basic_single);
    char* digits;
    basic_single (*random)(basic*,unsigned char*);
} basic_math_api;
#endif
/* Stores contain exact byte ranges, without a serialized NUL or native
 * pointers. Read/write callbacks succeed only for the complete request. LOAD
 * normalizes into the supplied staging store and returns its byte length.
 * A failed create must release partial allocations; release owns the store's
 * banks. Each active overlay must rebind its storage callbacks before use;
 * callback code in the replaced overlay is no longer callable. */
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
    int (*device)(unsigned char index);
#ifdef JRE8BOS_APP
    const basic_math_api* math;
#endif
} basic_host;
struct basic {
    basic_host host;
    char text[BASIC_LINE_BYTES];
#ifndef JRE8BOS_APP
    int variables[26];
#endif
    const char *cursor;
    unsigned int used,line,jump;
    unsigned char active,spare;
    unsigned char error,depth,stopped;
    basic_position pc;
    unsigned int next_row;
    unsigned char running,flow,for_count,call_count;
    basic_call_frame calls[BASIC_CALL_DEPTH];
    basic_position data;
    unsigned char data_active,request,input_cr;
    unsigned int arrays[26],array_used;
    unsigned char array_store,string_store,pending,eval_peak;
    unsigned int random_seed;
    unsigned char clock_resume;
    /* Rarely touched frames follow the hot expression and array state. */
    basic_for_frame loops[BASIC_FOR_DEPTH];
    void (*transfer_capture)(void); /* Fixed app callback immediately before its bounce buffer. */
    /* Keep frequently accessed execution fields within short indexed reach.
     * Only the scratch array grows; every byte remains in fixed frontend RAM. */
    char io[BASIC_IO_BYTES];
};
enum { BASIC_OK,BASIC_SYNTAX,BASIC_RANGE,BASIC_FULL,BASIC_DIVZERO,
       BASIC_MISSING_LINE,BASIC_BREAK,BASIC_IO,BASIC_UNSUPPORTED,
       BASIC_LOOP,BASIC_RETURN,BASIC_STACK,BASIC_OUT_DATA,BASIC_BAD_DATA,
       BASIC_ARRAY,BASIC_SUBSCRIPT,BASIC_REDIM,BASIC_MEMORY,BASIC_TYPE,BASIC_STRING_LONG,BASIC_FRAME_TIMEOUT,BASIC_WHILE_ERROR };
/* PRINT group selects BASICSTR; COMMIT selects BASICCTL and its remaining
 * group uses BASICMEM. DEVICE is separate; remaining 48..63 requests use
 * the file/media overlay. PREPARE selects BASICEXT and CLOCK selects BASICRTC. Lower requests use BASICIO. */
enum { BASIC_REQUEST_NONE,BASIC_REQUEST_INPUT,BASIC_REQUEST_READ,BASIC_REQUEST_RESTORE,
       BASIC_REQUEST_DIM,BASIC_REQUEST_LED,BASIC_REQUEST_FOR,
       BASIC_REQUEST_GOSUB,BASIC_REQUEST_RETURN,BASIC_REQUEST_LIST,BASIC_REQUEST_WHILE,BASIC_REQUEST_WEND,
       BASIC_REQUEST_READ_MORE=12,BASIC_REQUEST_ON,BASIC_REQUEST_SWAP,
       BASIC_REQUEST_PRINT=16,BASIC_REQUEST_ASSIGN,BASIC_REQUEST_LCD, /* Evaluate LCD in BASICSTR. */
       BASIC_REQUEST_COMMIT=32,BASIC_REQUEST_DIMENSION,BASIC_REQUEST_LOAD,BASIC_REQUEST_SAVE,BASIC_REQUEST_NUMASSIGN,
       BASIC_REQUEST_FALSE,BASIC_REQUEST_ELSE,BASIC_REQUEST_TEXT,BASIC_REQUEST_LOCATE,BASIC_REQUEST_SPRITE,BASIC_REQUEST_FILES,BASIC_REQUEST_RANDOMIZE,BASIC_REQUEST_OUTPUT_OPEN,BASIC_REQUEST_OUTPUT_CLOSE,
       BASIC_REQUEST_DEVICE=48,BASIC_REQUEST_OPEN,BASIC_REQUEST_CLOSE,BASIC_REQUEST_LINE_INPUT,BASIC_REQUEST_SCROLL,BASIC_REQUEST_SPRLOAD,BASIC_REQUEST_CIRCLE,BASIC_REQUEST_LCD_WRITE,
       BASIC_REQUEST_PREPARE=64,BASIC_REQUEST_CLOCK=80,BASIC_REQUEST_SOURCE,BASIC_REQUEST_OUTPUT_DATA,BASIC_REQUEST_OUTPUT_START,BASIC_REQUEST_OUTPUT_STAGE }; /* The last group provides GW source and clock services. */
enum { BASIC_PENDING_NONE,BASIC_PENDING_PREPARE,BASIC_PENDING_LOAD,BASIC_PENDING_READY,BASIC_PENDING_SUBMIT,BASIC_PENDING_SKIP=32 };
#define BASIC_INLINE_NUMBER 1
#define BASIC_INLINE_SINGLE 2
#define BASIC_INLINE_SIZE(p) ((unsigned char)*(p)==BASIC_INLINE_SINGLE?6:4)
void basic_init(basic *b,const basic_host *host);
void basic_destroy(basic *b);
unsigned char basic_submit(basic *b,const char *text);
/* Service requests preserve fixed execution state. The guest engine adapter
 * completes NUMASSIGN after unwinding; other requests yield to the frontend,
 * which restores/resumes the engine even after a service error. */
unsigned char basic_resume(basic* b);
unsigned char basic_load(basic *b,const char *name);
void basic_report(basic *b);
#endif
