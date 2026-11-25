#ifndef BASIC_IO_H
#define BASIC_IO_H
#include "basic.h"
typedef unsigned char (*basic_source_read)(basic*,unsigned char,unsigned int,char*,unsigned int);
typedef struct { void (*execute)(basic*); } basic_io_api;
void basic_io_execute(basic*,basic_source_read);
unsigned char basic_store_read(basic*,unsigned char,unsigned int,char*,unsigned int);
#endif
