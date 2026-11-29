#ifndef BASIC_VALUE_H
#define BASIC_VALUE_H
#include "basic.h"
void basic_spaces(basic*);
char basic_upper(char);
unsigned char basic_letter(char);
unsigned char basic_word(basic*,const char*);
const char* basic_token(const char*,const char*);
unsigned char basic_boundary(const char*);
int basic_checked(basic*,long);
int basic_expression(basic*);
unsigned char basic_numeric_function(const char**);
unsigned char basic_input_kind(basic*);
unsigned char basic_parse_target(basic*,basic_target*);
int basic_value_get(basic*,const basic_target*);
void basic_value_set(basic*,const basic_target*,int);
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
