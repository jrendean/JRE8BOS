/* Read-only VERA flash backup. SPI routing/JEDEC read behavior follows the
 * jburks rev4 schematic and W25Q16JV datasheet; provenance and wire contract:
 * docs/hardware/VERA_FLASH_BACKUP.md. No erase/program/write-enable command
 * exists here. All code/data stays resident while JP1 disconnects the SD card. */
#include "app_common.h"
#include "app_platform_vera.h"
#include "app_platform_uart.h"
#include "app_crc32.h"

#define FRAME_HEADER 1
#define FRAME_DATA 2
#define FRAME_END 3
#define FRAME_ERROR 4
#define CMD_BEGIN 16
#define CMD_ACK 17
#define CMD_RETRY 18
#define CMD_ABORT 19
#define CMD_OPEN 20
#define CMD_BAUD 21
#define CMD_PING 22

static const unsigned char magic[4]={'J','8','V','F'};
static unsigned char header[11],incoming[8],payload[260];
static unsigned char frame_crc[4],image_crc[4],received_crc[4];
static unsigned char command,receive_length,saved_spi,error;
static unsigned long receive_sequence;

static void crc_reset(unsigned char* crc) {
    unsigned char i; for(i=0;i<4;++i) crc[i]=255;
}
static void crc_byte(unsigned char* crc,unsigned char value) {
    crc[0]^=value; step_nibble(crc); step_nibble(crc);
}
static unsigned long get32(const unsigned char* p) {
    return (unsigned long)p[0]|((unsigned long)p[1]<<8)|((unsigned long)p[2]<<16)|((unsigned long)p[3]<<24);
}
static void put32(unsigned char* p,unsigned long value) {
    unsigned char i; for(i=0;i<4;++i) { p[i]=(unsigned char)value; value>>=8; }
}
static void raw_text(const char* text) {
    while(*text) app_uart_put((unsigned char)*text++);
}
static void receive(void) {
    unsigned char n,value,matched;
    for(;;) {
        matched=0;
        while(matched<4) {
            value=app_uart_get();
            if(value==magic[matched]) ++matched;
            else matched=(unsigned char)(value==magic[0]);
        }
        for(n=0;n<4;++n) header[n]=magic[n];
        for(n=4;n<11;++n) header[n]=app_uart_get();
        if(header[10] || header[9]>sizeof(incoming)) continue;
        receive_length=header[9]; crc_reset(frame_crc);
        for(n=0;n<11;++n) crc_byte(frame_crc,header[n]);
        for(n=0;n<receive_length;++n) { incoming[n]=app_uart_get(); crc_byte(frame_crc,incoming[n]); }
        for(n=0;n<4;++n) received_crc[n]=app_uart_get();
        for(n=0;n<4;++n) if(received_crc[n]!=(unsigned char)(frame_crc[n]^255)) break;
        if(n==4) { command=header[4]; receive_sequence=get32(header+5); return; }
    }
}
static void send_frame(unsigned char type,unsigned long sequence,unsigned int length) {
    unsigned int n; unsigned char value;
    for(n=0;n<4;++n) header[n]=magic[n];
    header[4]=type; put32(header+5,sequence);
    header[9]=(unsigned char)length; header[10]=(unsigned char)(length>>8);
    crc_reset(frame_crc);
    for(n=0;n<11+length;++n) {
        value=n<11?header[n]:payload[n-11]; crc_byte(frame_crc,value); app_uart_put(value);
    }
    for(n=0;n<4;++n) app_uart_put((unsigned char)(frame_crc[n]^255));
}
static unsigned char send_acknowledged(unsigned char type,unsigned long sequence,unsigned int length) {
    for(;;) {
        send_frame(type,sequence,length);
        for(;;) {
            receive();
            if(command==CMD_ABORT && !receive_length) return 0;
            if(!receive_length && receive_sequence==sequence) {
                if(command==CMD_ACK) return 1;
                if(command==CMD_RETRY) break;
            }
            /* A lost initial request/response may cause BEGIN to be repeated. */
            if(command==CMD_BEGIN && receive_length==8) break;
        }
    }
}
static unsigned char spi_idle(void) {
    unsigned int remaining=65535u;
    while(app_platform_vera_read_reg(31)&128) if(!--remaining) return 0;
    return 1;
}
static unsigned char spi_byte(unsigned char value,unsigned char* result) {
    if(!spi_idle()) return 0;
    app_platform_vera_write_reg(30,value);
    if(!spi_idle()) return 0;
    *result=app_platform_vera_read_reg(30); return 1;
}
static unsigned char flash_id(void) {
    unsigned char n,ignored,ok;
    app_platform_vera_write_reg(31,1);
    ok=spi_byte(0x9f,&ignored);
    for(n=0;n<3 && ok;++n) ok=spi_byte(255,payload+1+n);
    app_platform_vera_write_reg(31,0); return ok;
}
static unsigned char flash_read(unsigned long address,unsigned int count) {
    unsigned int n; unsigned char ignored,ok;
    app_platform_vera_write_reg(31,1);
    ok=spi_byte(3,&ignored) && spi_byte((unsigned char)(address>>16),&ignored) &&
        spi_byte((unsigned char)(address>>8),&ignored) && spi_byte((unsigned char)address,&ignored);
    for(n=0;n<count && ok;++n) ok=spi_byte(255,payload+4+n);
    app_platform_vera_write_reg(31,0); return ok;
}
static void report_error(const char* text) {
    unsigned int n=0; while(text[n] && n<sizeof(payload)) { payload[n]=(unsigned char)text[n]; ++n; }
    send_frame(FRAME_ERROR,0,n);
}
static void report_id_error(void) {
    static const char hex[]="0123456789ABCDEF";
    static const char prefix[]="Unsupported JEDEC ";
    static const char suffix[]="; check JP1 and flash marking";
    unsigned char id[3],i; unsigned int n=0;
    for(i=0;i<3;++i) id[i]=payload[i+1];
    while(prefix[n]) { payload[n]=(unsigned char)prefix[n]; ++n; }
    for(i=0;i<3;++i) {
        if(i) payload[n++]=' ';
        payload[n++]=(unsigned char)hex[id[i]>>4]; payload[n++]=(unsigned char)hex[id[i]&15];
    }
    for(i=0;suffix[i];++i) payload[n++]=(unsigned char)suffix[i];
    send_frame(FRAME_ERROR,0,n);
}
void transient_main(void) {
    char args[APP_INPUT_BUFFER]; char* argv[APP_MAX_ARGS];
    unsigned long capacity,start,count,address,remaining,sequence;
    unsigned int size,n;
    if(app_get_args(args,argv,APP_MAX_ARGS)!=1) { app_puts("Usage: VERADUMP (PC receiver; JP1 open at launch)\n"); app_exit(1); return; }
    app_uart_bind();
    if(!spi_idle()) { app_puts("VERADUMP: SPI busy; keep JP1 open.\n"); app_exit(1); return; }
    saved_spi=app_platform_vera_read_reg(31)&6;
    app_platform_vera_write_reg(31,0);
    app_puts("VERADUMP: keep JP1 open until the PC receiver prompts.\n");
    /* Advertise readiness only after console/VERA drawing has finished. */
    raw_text("VERADUMP1 READY\n");
    for(;;) {
        receive();
        if(command==CMD_ABORT && !receive_length) { error=1; break; }
        /* Negotiate only before BEGIN, while JP1 is still open. Send the
         * switch marker entirely at the current speed before changing it.
         * PING is repeatable, so no new-speed readiness bytes can be lost
         * while the PC reconfigures its port. */
        if(command==CMD_BAUD && receive_length==1 && !receive_sequence &&
           incoming[0]>=1 && incoming[0]<=3) {
            raw_text("VERADUMP1 BAUD_SWITCH\n");
            app_uart_set_divisor(incoming[0]);
            continue;
        }
        if(command==CMD_PING && !receive_length && !receive_sequence) {
            raw_text("VERADUMP1 BAUD_READY\n"); continue;
        }
        if(command!=CMD_BEGIN || receive_length!=8 || receive_sequence) continue;
        start=get32(incoming); count=get32(incoming+4);
        if(!flash_id()) { report_error("SPI timeout"); error=1; break; }
        /* W25Q JV/FV 1..16 MiB, 24-bit addressing. Reject absent/unknown chips
         * instead of interpreting SD responses or guessing their capacity. */
        if(payload[1]!=0xef || (payload[2]!=0x40 && payload[2]!=0x60) || payload[3]<20 || payload[3]>24) {
            report_id_error(); error=1; break;
        }
        capacity=1UL<<payload[3];
        if(start>=capacity || (count && count>capacity-start)) { report_error("Range exceeds flash"); error=1; break; }
        if(!count) count=capacity-start;
        payload[0]=1; put32(payload+4,capacity); put32(payload+8,start); put32(payload+12,count);
        if(!send_acknowledged(FRAME_HEADER,0,16)) { error=1; break; }
        address=start; remaining=count; sequence=1; crc_reset(image_crc);
        while(remaining) {
            size=(unsigned int)(remaining>256?256:remaining);
            if(!flash_read(address,size)) { report_error("SPI timeout"); error=1; break; }
            put32(payload,address);
            for(n=0;n<size;++n) crc_byte(image_crc,payload[4+n]);
            if(!send_acknowledged(FRAME_DATA,sequence,size+4)) { error=1; break; }
            address+=size; remaining-=size; ++sequence;
        }
        if(!error) {
            put32(payload,count);
            for(n=0;n<4;++n) payload[4+n]=(unsigned char)(image_crc[n]^255);
            if(!send_acknowledged(FRAME_END,sequence,8)) error=1;
        }
        break;
    }
    app_platform_vera_write_reg(31,0);
    raw_text("\nVERADUMP1 OPEN_JP1 - restore SD, then confirm on PC.\n");
    for(;;) {
        receive();
        if(command==CMD_OPEN && !receive_length && !receive_sequence) break;
        if(command==CMD_ABORT && !receive_length) raw_text("\nVERADUMP1 OPEN_JP1\n");
    }
    app_platform_vera_write_reg(31,saved_spi);
    app_fat_invalidate_media_cache();
    raw_text("VERADUMP1 DONE\n");
    app_uart_restore();
    app_exit(error);
}
