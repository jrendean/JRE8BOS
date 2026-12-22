#ifndef JRE8EMU_FILE_H
#define JRE8EMU_FILE_H
#include "bus.h"
#include <stdio.h>
/* Begin an exclusive sibling temporary. Finish flushes/closes and atomically
 * publishes only success; failure preserves the previous destination. */
emu_result emu_file_begin(const char *destination,FILE **file,char **temporary);
emu_result emu_file_finish(FILE *file,char *temporary,const char *destination,bool success);
bool emu_file_same(FILE *source,const char *destination);
#endif
