#define BASIC_VALUE_ALIASES
#include "basic_value.h"
#include "basic_string.h"
#ifdef JRE8BOS_APP
#include "basic_runtime.h"
#endif
#include <string.h>

static void reset_data(basic* b) { b->data.row=0; b->data.column=b->data_active=0; }
static void skip_statement(basic* b) {
    unsigned char quoted=0;
    while(*b->cursor) {
        if(*b->cursor=='"') quoted=(unsigned char)!quoted;
        if(!quoted && (*b->cursor==':' || basic_token(b->cursor,"ELSE"))) break;
        ++b->cursor;
    }
}
static unsigned char statement_end(basic* b) {
    spaces(b);
    if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return 0; }
    return (unsigned char)!b->error;
}
static unsigned char BASIC_VALUE_CALL direct_end(basic* b) BASIC_VALUE_CALL_END {
    spaces(b);
    if(*b->cursor) { b->error=BASIC_SYNTAX; return 0; }
    return 1;
}

static void next_statement(basic* b) {
    unsigned char variable=255; basic_number value; basic_for_frame* frame;
    spaces(b);
    if(letter(*b->cursor)) { variable=(unsigned char)(upper(*b->cursor)-'A'); ++b->cursor; }
    if(!statement_end(b)) return;
    if(!b->running) { b->error=BASIC_UNSUPPORTED; return; }
    if(!b->for_count) { b->error=BASIC_LOOP; return; }
    frame=&b->loops[b->for_count-1];
    if(frame->variable==BASIC_WHILE_FRAME || frame->call_depth!=b->call_count || (variable!=255 && variable!=frame->variable)) {
        b->error=BASIC_LOOP; return;
    }
#ifdef JRE8BOS_APP
    value=b->host.math->scalars[frame->variable];
    b->error=b->host.math->apply(&value,frame->step,'+');
    if(b->error) return;
    if(b->host.math->integer_name[frame->variable]) {
        int n;
        b->error=b->host.math->integer(value,&n); if(b->error) return;
        value=b->host.math->number(n);
    }
    b->host.math->scalars[frame->variable]=value;
    if(b->host.math->order(value,frame->limit)!=((frame->step&0x00800000UL)?-1:1))
#else
    value=checked(b,(long)b->variables[frame->variable]+frame->step);
    if(b->error) return;
    b->variables[frame->variable]=value;
    if(frame->step>0?value<=frame->limit:value>=frame->limit)
#endif
    {
        b->pc=frame->resume; b->flow=1;
    } else --b->for_count;
}
/* The service IDs are the existing requests; local actions occupy a separate
 * range. Generate names and actions from one list so they cannot drift. */
enum { COMMAND_REM=80,COMMAND_END,COMMAND_GOTO,COMMAND_NEXT,COMMAND_DATA,
       COMMAND_IF,COMMAND_ELSE,COMMAND_LET,COMMAND_LINE,COMMAND_CLEAR };
#include "basic_commands.h"
#define COMMAND_NAME(name,action) name "\0"
#define COMMAND_ACTION(name,action) action,
static const char command_names[]=BASIC_COMMANDS(COMMAND_NAME);
static const unsigned char command_actions[]={BASIC_COMMANDS(COMMAND_ACTION)};
#undef COMMAND_NAME
#undef COMMAND_ACTION
#undef BASIC_COMMANDS
static unsigned char command(register basic* b) {
    const char *name=command_names,*end; unsigned char index=0;
    /* Single-letter references are much more common than keywords. */
    if(!letter(b->cursor[1])) return 0;
    while(*name) {
        end=basic_token(b->cursor,name);
        if(end) { b->cursor=end; return command_actions[index]; }
        while(*name++) {} ++index;
    }
    return 0;
}
#ifdef __CC65__
#pragma register-vars (on)
#endif
static void clear_variables(basic* b) {
#ifdef JRE8BOS_APP
    memset(b->host.math->scalars,0,26*sizeof(basic_single));
#else
    memset(b->variables,0,sizeof b->variables);
#endif
    b->for_count=b->call_count=0;
    basic_arrays_clear(b);
}
static unsigned char statement(register basic *b)
{
    int value; unsigned char action=command(b);
    if(action && action<COMMAND_REM) { b->request=action; return 0; }
    switch(action) {
    case COMMAND_REM: while(*b->cursor) ++b->cursor; break;
    case COMMAND_END: b->stopped=1; break;
    case COMMAND_GOTO: b->jump=basic_line_number(b); break;
    case COMMAND_NEXT: next_statement(b); break;
    case COMMAND_DATA: skip_statement(b); break;
    case COMMAND_IF:
        if(!b->running) b->pc.column=1;
        /* A nonzero fraction is true even when its nearest integer is zero. */
#ifdef JRE8BOS_APP
        value=(basic_result(b)!=0);
#else
        value=expression(b);
#endif
        /* An untaken GOTO is skipped by the same ELSE scanner as THEN.
         * Leave the keyword for normal target validation on the taken arm. */
        if(!word(b,"THEN") && !basic_token(b->cursor,"GOTO")) b->error=BASIC_SYNTAX;
        if(!b->error) {
            spaces(b);
            if(basic_boundary(b->cursor)) b->error=BASIC_SYNTAX;
            else if(!value) b->request=BASIC_REQUEST_FALSE;
            else if(*b->cursor>='0' && *b->cursor<='9') b->jump=basic_line_number(b);
            else return 1;
        }
        break;
    case COMMAND_ELSE:
        if(!b->running && !b->pc.column) b->error=BASIC_SYNTAX;
        else b->request=BASIC_REQUEST_ELSE;
        break;
    case COMMAND_CLEAR: if(statement_end(b)) clear_variables(b); break;
    case COMMAND_LET: basic_assignment(b); break;
    case COMMAND_LINE: {
        const char* start=b->cursor;
        if(word(b,"INPUT")) b->request=BASIC_REQUEST_LINE_INPUT;
        else { b->cursor=start-4; b->request=BASIC_REQUEST_DEVICE; }
        break;
    }
    default:
        if(letter(*b->cursor) && letter(b->cursor[1]) && !basic_token(b->cursor,"MID$"))
            b->request=BASIC_REQUEST_DEVICE;
        else basic_assignment(b);
    }
    return 0;
}
static void execute(register basic *b)
{
    do {
        spaces(b); if(!*b->cursor) return;
        if(b->host.cancel && b->host.cancel()) { b->error=BASIC_BREAK; return; }
        if(*b->cursor=='?') { ++b->cursor; b->request=BASIC_REQUEST_PRINT; return; }
        /* Literal paths are parsed by the file service, without preparation. */
        if(word(b,"LCD")) { b->request=BASIC_REQUEST_LCD; return; }
        if(word(b,"FILES")) { b->request=BASIC_REQUEST_FILES; return; }
        if(word(b,"OPEN")) { b->request=BASIC_REQUEST_OPEN; return; }
        if(basic_needs_prepare(b)) {
            if(!b->running) {
                if(strlen(b->cursor)>=BASIC_LINE_BYTES) { b->error=BASIC_FULL; return; }
                memmove(b->text,b->cursor,strlen(b->cursor)+1); b->cursor=b->text;
            }
            b->pending=BASIC_PENDING_PREPARE; b->request=BASIC_REQUEST_PREPARE; return;
        }
        if(statement(b)) continue;
        spaces(b);
        if(b->error || b->request) return;
        if(!basic_boundary(b->cursor)) { b->error=BASIC_SYNTAX; return; }
        if(b->jump || b->flow || b->stopped || !*b->cursor) return;
        if(*b->cursor==':') ++b->cursor;
    } while(*b->cursor);
}
/* All program offsets are logical bytes. No pointers into banked RAM escape. */
static unsigned char read_bytes(basic* b,unsigned char store,unsigned int at,char* data,unsigned int n) {
    if(!b->host.read(b,store,at,data,n)) { b->error=BASIC_IO; return 0; }
    return 1;
}
static unsigned char write_bytes(basic* b,unsigned char store,unsigned int at,const char* data,unsigned int n) {
    if(!b->host.write(b,store,at,data,n)) { b->error=BASIC_IO; return 0; }
    return 1;
}
static unsigned char get_line(basic* b,unsigned char store,unsigned int used,unsigned int at,unsigned int* next) {
    unsigned int n=used-at,i;
    if(n>BASIC_LINE_BYTES) n=BASIC_LINE_BYTES;
    if(!read_bytes(b,store,at,b->text,n)) return 0;
    for(i=0;i<n;++i) if(b->text[i]=='\n') { b->text[i]=0; *next=at+i+1; return 1; }
    /* A file may omit its final newline. Leave room for the terminator. */
    if(n<BASIC_LINE_BYTES && at+n==used) { b->text[n]=0; *next=used; return 1; }
    b->error=BASIC_FULL; return 0;
}
static unsigned char copy_bytes(basic* b,unsigned int from,unsigned int to,unsigned int n) {
    unsigned int chunk;
    while(n) {
        chunk=n>BASIC_IO_BYTES?BASIC_IO_BYTES:n;
        if(!read_bytes(b,b->active,from,b->io,chunk) || !write_bytes(b,b->spare,to,b->io,chunk)) return 0;
        from+=chunk; to+=chunk; n-=chunk;
    }
    return 1;
}
static void swap_store(basic* b,unsigned int used) {
    unsigned char old=b->active; b->active=b->spare; b->spare=old; b->used=used;
    reset_data(b);
}
static void edit(register basic* b,const char* text) {
    unsigned int target,start=0,end,next,n,length,new_length,total;
    char newline='\n';
    target=basic_line_number(b); spaces(b); if(b->error) return;
    length=(unsigned int)strlen(text);
    if(length>=BASIC_LINE_BYTES) { b->error=BASIC_FULL; return; }
    new_length=*b->cursor?length+1:0;
    end=0;
    while(start<b->used) {
        if(!get_line(b,b->active,b->used,start,&next)) return;
        b->cursor=b->text; n=basic_line_number(b);
        if(n>=target) { end=n==target?next:start; break; }
        start=next; end=start;
    }
    total=b->used-(end-start)+new_length;
    if(total>=BASIC_PROGRAM_BYTES) { b->error=BASIC_FULL; return; }
    if(!copy_bytes(b,0,0,start)) return;
    if(new_length && (!write_bytes(b,b->spare,start,text,length) ||
       !write_bytes(b,b->spare,start+length,&newline,1))) return;
    if(!copy_bytes(b,end,start+new_length,b->used-end)) return;
    swap_store(b,total);
}
static void run_loop(register basic* b,unsigned char continuing) {
    unsigned int next,n;
    while(b->pc.row<b->used && !b->error && !b->stopped) {
        if(continuing) { if(continuing==1 && *b->cursor==':') ++b->cursor; continuing=0; }
        else {
            if(!get_line(b,b->active,b->used,b->pc.row,&b->next_row)) break;
            b->cursor=b->text; b->line=basic_line_number(b);
            if(b->pc.column) b->cursor=b->text+b->pc.column;
        }
        if(!b->jump && !b->flow) execute(b);
        if(b->request && !b->error) return;
        if(b->jump && !b->error) {
            b->pc.row=0; b->pc.column=0;
            while(b->pc.row<b->used) {
                if(!get_line(b,b->active,b->used,b->pc.row,&next)) break;
                b->cursor=b->text; n=basic_line_number(b);
                if(n==b->jump) break;
                b->pc.row=next;
            }
            if(b->pc.row==b->used) b->error=BASIC_MISSING_LINE;
            b->jump=0;
        } else if(b->flow) b->flow=0;
        else { b->pc.row=b->next_row; b->pc.column=0; }
    }
    b->running=b->flow=b->for_count=b->call_count=0;
#ifdef JRE8BOS_APP
    if(!b->error && ((basic_runtime*)b)->output.channel) {
        b->stopped=0; b->cursor=""; b->request=BASIC_REQUEST_OUTPUT_CLOSE;
    }
    basic_channels_reset(b);
#endif
}
static void run(basic* b) {
    clear_variables(b); reset_data(b);
    b->pc.row=0; b->pc.column=0; b->running=1;
    run_loop(b,0);
}
unsigned char basic_load(basic* b,const char* name) {
    unsigned int at=0,next,used=0,previous=0,n;
    char newline='\n',last;
    b->error=0; b->line=0;
    if(!b->host.load || !b->host.load(b,name,b->spare,&used)) return b->error=BASIC_IO;
    if(used>=BASIC_PROGRAM_BYTES) return b->error=BASIC_FULL;
    while(at<used) {
        if(!get_line(b,b->spare,used,at,&next)) return b->error;
        b->cursor=b->text; n=basic_line_number(b); spaces(b);
        if(b->error || n<=previous || !*b->cursor) return b->error=BASIC_SYNTAX;
        previous=n; at=next;
    }
    if(used) {
        if(!read_bytes(b,b->spare,used-1,&last,1)) return b->error;
        if(last!='\n') {
            if(used+1>=BASIC_PROGRAM_BYTES) return b->error=BASIC_FULL;
            if(!write_bytes(b,b->spare,used++,&newline,1)) return b->error;
        }
    }
    clear_variables(b); swap_store(b,used); return BASIC_OK;
}
#ifndef BASIC_ENGINE
void basic_destroy(basic* b) {
    basic_arrays_clear(b);
    if(b->active!=BASIC_NO_STORE) b->host.release(b->active);
    if(b->spare!=BASIC_NO_STORE) b->host.release(b->spare);
    b->active=b->spare=BASIC_NO_STORE;
}
#endif
void basic_init(basic* b,const basic_host* host) {
    unsigned char id;
    memset(b,0,sizeof *b); b->host=*host; b->random_seed=1; b->active=b->spare=b->array_store=b->string_store=BASIC_NO_STORE;
    if(!b->host.create("BASIC-A",BASIC_SOURCE_A_BYTES,&id)) { b->error=BASIC_FULL; return; }
    b->active=id;
    if(!b->host.create("BASIC-B",BASIC_SOURCE_A_BYTES,&id)) { b->host.release(b->active); b->active=BASIC_NO_STORE; b->error=BASIC_FULL; return; }
    b->spare=id;
}
unsigned char basic_submit(register basic *b,const char *text)
{
    b->error=b->depth=b->stopped=b->request=b->pending=0; b->line=b->jump=0; b->cursor=text; spaces(b);
    b->pc.column=0;
    if(*b->cursor>='0' && *b->cursor<='9') {
#ifdef JRE8BOS_APP
        /* Numbered edits scan existing lines into text; preserve the submitted
         * record in otherwise idle value scratch while that scan runs. */
        strcpy(basic_string_buffer,b->cursor); edit(b,basic_string_buffer);
#else
        edit(b,b->cursor);
#endif
    }
    else if(word(b,"LOAD")) b->request=BASIC_REQUEST_LOAD;
    else if(word(b,"SAVE")) b->request=BASIC_REQUEST_SAVE;
    else if(word(b,"RUN")) {
        spaces(b);
        if(*b->cursor) {
            b->jump=basic_line_number(b);
            if(!b->used && b->jump) b->error=BASIC_MISSING_LINE;
        }
        if(!b->error && direct_end(b)) run(b);
    }
    else if(word(b,"LIST")) b->request=BASIC_REQUEST_LIST;
    else if(word(b,"NEW")) { if(direct_end(b)) { b->used=0; reset_data(b); clear_variables(b); } }
    else if(*b->cursor) { execute(b); if(!b->error && b->jump) b->error=BASIC_UNSUPPORTED; }
    return b->error;
}
unsigned char basic_resume(register basic* b) {
    unsigned char pending=b->pending; b->pending=0;
    if(pending==BASIC_PENDING_LOAD) { if(!b->error) (void)basic_load(b,b->text); return b->error; }
    if(pending==BASIC_PENDING_PREPARE && !b->error) b->pending=BASIC_PENDING_READY;
    if(b->running) run_loop(b,pending==BASIC_PENDING_PREPARE?2:1);
    else if(!b->error) {
        if(pending!=BASIC_PENDING_PREPARE && *b->cursor==':') ++b->cursor;
        execute(b);
        if(!b->error && b->jump) b->error=BASIC_UNSUPPORTED;
    }
    return b->error;
}
