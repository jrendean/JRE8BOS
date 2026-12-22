#ifndef JRE8EMU_HASH_H
#define JRE8EMU_HASH_H
#include "bus.h"
#include <stddef.h>
#include <stdio.h>
typedef struct { uint32_t words[8]; uint64_t bytes; uint8_t block[64]; unsigned used; } emu_sha256;
void emu_sha256_init(emu_sha256 *hash);
void emu_sha256_update(emu_sha256 *hash,const void *bytes,size_t count);
void emu_sha256_finish(emu_sha256 *hash,uint8_t digest[32]);
emu_result emu_sha256_file(FILE *file,uint8_t digest[32]);
#endif
