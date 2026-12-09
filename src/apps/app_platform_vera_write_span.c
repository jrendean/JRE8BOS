#include "app_platform_vera.h"
/* Optional bounded buffer transport, paired with fill_span. No display policy
 * or address ownership here. Constant DATA0 produces an unindexed 6502 store;
 * source indexing has no MMIO side effects. Z80 uses the existing port bridge. */
void app_platform_vera_write_span(const unsigned char* data,unsigned char count) {
#if defined(JRE8BOS_APP) && defined(_6502)
    const unsigned char* cursor=data;
    unsigned char remaining=count;
    if(!remaining) return;
    /* Local copies avoid repeatedly adjusting stack arguments in cc65's
     * inner loop (RAYCAST uses its measured static-locals profile). */
    do {
        *((volatile unsigned char*)(APP_VERA_HOST_BASE+3U))=*cursor++;
    } while(--remaining);
#elif defined(JRE8BOS_APP) && defined(_Z80)
    /* The local-copy loop regressed the measured Z80 transfer by 4.7%. */
    while(count--) z80_io_write_asm(((APP_VERA_HOST_BASE+3U)<<8)|*data++);
#else
    while(count--) app_platform_vera_write_reg(3,*data++);
#endif
}
