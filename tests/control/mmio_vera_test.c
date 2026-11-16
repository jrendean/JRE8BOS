#include <assert.h>
#include <stdio.h>

#if defined(TEST_BLOCK)
#include "platform.h"
#define test_write platform_vera_write_reg
#define test_read platform_vera_read_reg
#else
#include "app_platform_vera.h"
#define test_write app_platform_vera_write_reg
#define test_read app_platform_vera_read_reg
#endif

/* sim65 treats these locations as ordinary RAM. This checks address/value ABI;
 * test_control.ps1 separately guards the generated bus-access instructions. */
int main(void) {
    unsigned char reg;
    volatile unsigned char* ports = (volatile unsigned char*)0xFE60;

    for (reg = 0; reg < 32; reg++) test_write(reg, (unsigned char)(reg ^ 0xA5));
    for (reg = 0; reg < 32; reg++) {
        assert(ports[reg] == (unsigned char)(reg ^ 0xA5));
        assert(test_read(reg) == (unsigned char)(reg ^ 0xA5));
    }
    test_write(3, 0);
    assert(ports[3] == 0);
    test_write(3, 0xE3);
    assert(ports[3] == 0xE3);
    test_write(3, 255);
    assert(ports[3] == 255);
    puts("6502 VERA MMIO address/value tests passed");
    return 0;
}
