#include "app_platform_vera.h"
/* Portable fixed-register reference. This is bus transport, not IRQ policy. */
unsigned char app_platform_vera_read_irq(void) {
#ifdef _Z80
    return z80_io_read_asm((unsigned char)(APP_VERA_HOST_BASE+7));
#else
    return *((volatile unsigned char*)(APP_VERA_HOST_BASE+7));
#endif
}
void app_platform_vera_write_irq(unsigned char mask)
#ifdef _Z80
__z88dk_fastcall
#endif
{
#ifdef _Z80
    z80_io_write_asm(((APP_VERA_HOST_BASE+7)<<8)|mask);
#else
    /* Fixed absolute address: cc65 emits an unindexed STA, avoiding the
     * side-effecting indexed-store bus reads prohibited by the SDK contract. */
    *((volatile unsigned char*)(APP_VERA_HOST_BASE+7))=mask;
#endif
}
