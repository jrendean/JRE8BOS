#ifndef BASIC_IO_H
#define BASIC_IO_H
#include "basic.h"
#include "app_overlay_cache.h"
typedef unsigned char (*basic_source_read)(basic*,unsigned char,unsigned int,char*,unsigned int);
typedef struct { app_overlay_cache_api cache; void (*execute)(basic*); } basic_io_api;
void basic_io_execute(basic*,basic_source_read);
unsigned char basic_store_read(basic*,unsigned char,unsigned int,char*,unsigned int);
unsigned char basic_store_write(basic*,unsigned char,unsigned int,const char*,unsigned int);
unsigned char basic_store_create(const char*,unsigned int,unsigned char*);
void basic_store_release(unsigned char);
#endif
