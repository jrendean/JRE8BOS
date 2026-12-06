static unsigned int crc_reference(unsigned int value,unsigned char byte) {
    unsigned char bit; unsigned short v=(unsigned short)(value^((unsigned int)byte<<8));
    for(bit=0;bit<8;++bit) {
        if(v&0x8000U) v=(unsigned short)((v<<1)^0x1021U);
        else v=(unsigned short)(v<<1);
    }
    return v;
}
static void crc_tests(void) {
    static const unsigned int seeds[]={0,1,0x1021U,0x7FFFU,0x8000U,0xFFFFU};
    unsigned int i,j,fast=0xFFFFU,slow=0xFFFFU; const char* p="123456789";
    while(*p) fast=app_overlay_crc16(fast,(unsigned char)*p++);
    CHECK(fast==0x29B1U);
    for(i=0;i<sizeof seeds/sizeof seeds[0];++i) for(j=0;j<256;++j)
        CHECK(app_overlay_crc16(seeds[i],(unsigned char)j)==crc_reference(seeds[i],(unsigned char)j));
    fast=0xFFFFU;
    for(i=0;i<32768U;++i) {
        unsigned char byte=(unsigned char)(i*13+(i>>8));
        fast=app_overlay_crc16(fast,byte); slow=crc_reference(slow,byte);
    }
    CHECK(fast==slow);
}
