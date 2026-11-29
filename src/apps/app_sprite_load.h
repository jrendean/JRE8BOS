#ifndef APP_SPRITE_LOAD_H
#define APP_SPRITE_LOAD_H
/* Exact 128-byte, packed 4bpp 16x16 image. Destination must be 32-byte aligned
 * in $1C040..$1F940. Requires a graphics lease; hides leased sprite zero first.
 * Caller supplies 64 bytes of flat, bank-safe scratch. Returns 0 on I/O/range/
 * cancellation failure; a failed transfer may leave partial image bytes.
 * The file is always closed; enable the sprite only after success. */
unsigned char app_sprite_load_16(const char*,unsigned long,unsigned char*,unsigned char (*)(void));
#endif
