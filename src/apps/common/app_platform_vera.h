#ifndef APP_PLATFORM_VERA_H
#define APP_PLATFORM_VERA_H

#if defined(_Z80)
#define APP_VERA_HOST_BASE 0x60U
unsigned char z80_io_read_asm(unsigned char port) __z88dk_fastcall;
void z80_io_write_asm(unsigned int port_and_value) __z88dk_fastcall;
#else
#define APP_VERA_HOST_BASE 0xFE60U
#endif

void app_platform_vera_write_reg(unsigned char reg, unsigned char value);
/* Raw address L/M/H transport; caller owns CTRL selection and high-bit policy. */
void app_platform_vera_write_address(unsigned int low,unsigned char high);
/* Exactly eight register/value pairs (16 bytes), register indices 0..15.
 * Raw transport only: order, CTRL selection and values belong to the caller.
 * No callbacks; source remains unchanged and visible until return. */
#ifdef _Z80
void app_platform_vera_write_regs8(const unsigned char* pairs) __z88dk_fastcall;
#else
void app_platform_vera_write_regs8(const unsigned char* pairs);
#endif
unsigned char app_platform_vera_read_reg(unsigned char reg);
/* Raw ISR (register 7) transport. Caller owns bit tests and acknowledgement
 * masks; reading/acknowledging does not select CTRL or alter either address. */
unsigned char app_platform_vera_read_irq(void);
void app_platform_vera_write_irq(unsigned char mask)
#ifdef _Z80
__z88dk_fastcall
#endif
;
/* Write exactly 256 DATA0 bytes with the caller's current VRAM increment. */
void app_platform_vera_fill_block(unsigned char value);
/* Bounded DATA0 span, 0..255 bytes; zero writes nothing. */
void app_platform_vera_fill_span(unsigned char value,unsigned char count);
/* Stream 0..255 bytes through DATA0, preserving the caller's VRAM increment.
 * Source must remain visible; zero count does not dereference it. */
void app_platform_vera_write_span(const unsigned char* data,unsigned char count);

#endif
