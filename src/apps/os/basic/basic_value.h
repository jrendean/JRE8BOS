#ifndef BASIC_VALUE_H
#define BASIC_VALUE_H
#include "basic.h"
/* Direct calls within each overlay; API callbacks retain their convention. */
#if defined(__CC65__)
#define BASIC_VALUE_CALL __fastcall__
#define BASIC_VALUE_CALL_END
#elif defined(_Z80) && defined(__SDCC)
#define BASIC_VALUE_CALL
#define BASIC_VALUE_CALL_END __z88dk_fastcall
#else
#define BASIC_VALUE_CALL
#define BASIC_VALUE_CALL_END
#endif
void BASIC_VALUE_CALL basic_spaces(basic*) BASIC_VALUE_CALL_END;
char BASIC_VALUE_CALL basic_upper(char) BASIC_VALUE_CALL_END;
unsigned char BASIC_VALUE_CALL basic_letter(char) BASIC_VALUE_CALL_END;
unsigned char basic_word(basic*,const char*);
const char* basic_token(const char*,const char*);
unsigned char BASIC_VALUE_CALL basic_boundary(const char*) BASIC_VALUE_CALL_END;
int basic_checked(basic*,long);
int basic_expression(basic*);
#ifdef JRE8BOS_APP
basic_single basic_result(basic*);
#endif
/* First digit required. Accept magnitudes up to 32768 for signed literals. */
unsigned int BASIC_VALUE_CALL basic_decimal(basic*) BASIC_VALUE_CALL_END;
/* Shared unsigned literal line reference: decimal 1..32767, no sign. */
unsigned int BASIC_VALUE_CALL basic_line_number(basic*) BASIC_VALUE_CALL_END;
/* Apply a parsed relation to an ordering sign; callers avoid signed subtraction. */
int basic_compare(int,char,char);
unsigned char basic_arguments(basic*,int*,unsigned char);
unsigned char basic_numeric_function(const char**);
unsigned char basic_input_kind(basic*);
unsigned char basic_parse_target(basic*,basic_target*);
#ifdef JRE8BOS_APP
typedef basic_single basic_number;
#define BASIC_NUMBER(b,v) ((b)->host.math->number(v))
#define BASIC_CELL_SHIFT(b,v) ((b)->host.math->integer_name[v]?1U:2U)
#else
typedef int basic_number;
#define BASIC_NUMBER(b,v) (v)
#define BASIC_CELL_SHIFT(b,v) 1U
#endif
basic_number basic_value_get(basic*,const basic_target*);
void basic_value_set(basic*,const basic_target*,basic_number);
void basic_arrays_clear(basic*);
void basic_assignment(basic*);
void basic_numeric_assign(basic*);
#ifdef BASIC_VALUE_ALIASES
#define spaces basic_spaces
#define upper basic_upper
#define letter basic_letter
#define word basic_word
#define checked basic_checked
#define expression basic_expression
#endif
#endif
