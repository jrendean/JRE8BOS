#ifndef APP_OVERLAY_CRC_H
#define APP_OVERLAY_CRC_H
/* CRC-16/CCITT-FALSE: fold the incoming high byte by its high nibble,
 * then apply the 1021 polynomial's x^12, x^5 and constant terms. This is
 * the same eight-bit recurrence without a lookup table or bit loop. Keep
 * shifts unsigned and truncate to 16 bits on wider hosted test compilers. */
static unsigned int app_overlay_crc16(unsigned int value,unsigned char byte) {
    unsigned char folded=(unsigned char)((value>>8)^byte);
    folded^=folded>>4;
    return (unsigned short)((value<<8)^((unsigned int)folded<<12)^
                            ((unsigned int)folded<<5)^folded);
}
#endif
