#ifndef APP_OVERLAY_CRC_H
#define APP_OVERLAY_CRC_H
/* CRC-16/CCITT-FALSE, polynomial 1021, initial FFFF. A 16-entry table keeps
 * the fixed frontend small while processing two nibbles instead of eight bits. */
static unsigned int app_overlay_crc16(unsigned int value,unsigned char byte) {
    static const unsigned short table[16]={
        0x0000,0x1021,0x2042,0x3063,0x4084,0x50A5,0x60C6,0x70E7,
        0x8108,0x9129,0xA14A,0xB16B,0xC18C,0xD1AD,0xE1CE,0xF1EF
    };
    unsigned short v=(unsigned short)(value^((unsigned int)byte<<8));
    v=(unsigned short)((v<<4)^table[v>>12]);
    v=(unsigned short)((v<<4)^table[v>>12]);
    return v;
}
#endif
