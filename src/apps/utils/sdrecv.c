/* PC-to-SD receiver. GPL-3.0-only, project-authored.
 * Shared J8VF framing, distinct SD message types; docs/tools/SD_UPLOAD.md.
 * The FAT source callback must not reenter FAT or resident serial input. */
#include "app_common.h"
#include "app_path.h"
#include "app_fat_prepare.h"
#include "app_platform_uart.h"
#include "app_crc32.h"

#define START 48
#define REQUEST 49
#define DATA 50
#define VERIFY 51
#define COMMIT 52
#define DONE 53
#define CLOSE 55
#define ABORT 56
#define RETRIES 8

static const unsigned char magic[4]={'J','8','V','F'};
static unsigned char header[11],packet[256],wire_crc[4],file_crc[4],expected[4];
static unsigned char trailer[4],control[5],kind,stopped;
static unsigned int size,received,length;
static unsigned long sequence,budget;

static void reset_crc(unsigned char* p) {
    unsigned char i; for(i=0;i<4;++i) p[i]=255;
}
static void add_crc(unsigned char* p,unsigned char value) {
    p[0]^=value; step_nibble(p); step_nibble(p);
}
static unsigned long get32(const unsigned char* p) {
    return (unsigned long)p[0]|((unsigned long)p[1]<<8)|((unsigned long)p[2]<<16)|((unsigned long)p[3]<<24);
}
static void put32(unsigned char* p,unsigned long value) {
    unsigned char i; for(i=0;i<4;++i){p[i]=(unsigned char)value;value>>=8;}
}
static unsigned char next_byte(unsigned char* value) {
    /* CPU-dependent bounded polling, including the whole frame/noise scan.
     * No RTC dependency, no infinite wait after cable/host loss. */
    while(budget) {
        --budget;
        if(app_uart_try_get(value)) return 1;
    }
    return 0;
}
static unsigned char receive(void) {
    unsigned char matched=0,value,i;
    unsigned int n;
    budget=16384UL;
    while(matched<4) {
        if(!next_byte(&value)) return 0;
        if(value==magic[matched]) ++matched;
        else matched=(unsigned char)(value==magic[0]);
    }
    for(i=0;i<4;++i) header[i]=magic[i];
    for(i=4;i<11;++i) if(!next_byte(header+i)) return 0;
    length=(unsigned int)header[9]|((unsigned int)header[10]<<8);
    if(length>sizeof(packet)) return 0;
    reset_crc(wire_crc);
    for(i=0;i<11;++i) add_crc(wire_crc,header[i]);
    for(n=0;n<length;++n) {
        if(!next_byte(packet+n)) return 0;
        add_crc(wire_crc,packet[n]);
    }
    for(i=0;i<4;++i) if(!next_byte(trailer+i)) return 0;
    for(i=0;i<4;++i) { value=wire_crc[i]; value^=255; if(trailer[i]!=value) break; }
    if(i!=4) return 0;
    kind=header[4]; sequence=get32(header+5);
    if(kind==ABORT && !length) stopped=1;
    return 1;
}
static void send(unsigned char type,unsigned long seq,unsigned char count) {
    unsigned char i;
    for(i=0;i<4;++i) header[i]=magic[i];
    header[4]=type; put32(header+5,seq); header[9]=count; header[10]=0;
    reset_crc(wire_crc);
    for(i=0;i<11;++i){add_crc(wire_crc,header[i]);app_uart_put(header[i]);}
    for(i=0;i<count;++i){add_crc(wire_crc,control[i]);app_uart_put(control[i]);}
    for(i=0;i<4;++i) app_uart_put((unsigned char)(wire_crc[i]^255));
}
static unsigned char authorize_commit(void) {
    unsigned char attempt,i;
    for(i=0;i<4;++i) if((file_crc[i]^expected[i])!=255U) return 0;
    for(attempt=0;attempt<RETRIES;++attempt) {
        for(i=0;i<4;++i) control[i]=expected[i];
        send(VERIFY,size,4);
        if(receive() && kind==COMMIT && sequence==size && length==4) {
            for(i=0;i<4;++i) if(packet[i]!=expected[i]) return 0;
            return 1;
        }
        if(stopped) return 0;
    }
    return 0;
}
static fat_status_t source(void* context,unsigned int offset,unsigned char* out,unsigned int count) {
    unsigned int take,n;
    unsigned char attempt;
    (void)context;
    if(offset!=received) return FAT_ERR_CANCELLED;
    while(count) {
        take=count>256U?256U:count;
        for(attempt=0;attempt<RETRIES;++attempt) {
            control[0]=(unsigned char)take;control[1]=(unsigned char)(take>>8);
            send(REQUEST,received,2);
            if(receive() && kind==DATA && sequence==received && length==take) break;
            if(stopped) return FAT_ERR_CANCELLED;
        }
        if(attempt==RETRIES) return FAT_ERR_CANCELLED;
        for(n=0;n<take;++n){*out++=packet[n];add_crc(file_crc,packet[n]);}
        received+=take;count-=take;
    }
    if(received==size && !authorize_commit()) return FAT_ERR_CANCELLED;
    return FAT_OK;
}
void transient_main(void) {
    char args[APP_INPUT_BUFFER],resolved[OS_PATH_MAX];
    char* argv[APP_MAX_ARGS];
    int argc=app_get_args(args,argv,APP_MAX_ARGS);
    unsigned char replace=0,attempt,i;
    fat_status_t status=FAT_ERR_CANCELLED;
    if(argc==3 && argv[2][0]=='/' && (argv[2][1]=='Y'||argv[2][1]=='y') && !argv[2][2]) replace=1;
    if((argc!=2 && !replace) || !app_path_is_current_drive(argv[1]) ||
       !app_path_resolve(argv[1],resolved,sizeof(resolved),1)) {
        app_puts("Usage: SDRECV <8.3 path> [/Y]\n");app_exit(1);return;
    }
    app_uart_bind();
    {const char* p="J8SD1 READY\n";while(*p) app_uart_put((unsigned char)*p++);}
    reset_crc(file_crc);
    for(attempt=0;attempt<RETRIES;++attempt) {
        if(attempt) send(54,0,0); /* Request START again after loss/bad CRC. */
        if(receive() && kind==START && sequence==0 && length==8) break;
        if(stopped) break;
    }
    if(!stopped && attempt<RETRIES && length==8 && !packet[2] && !packet[3]) {
        size=(unsigned int)get32(packet);
        for(i=0;i<4;++i) expected[i]=packet[i+4];
        status=app_fat_prepare();
        if(status==FAT_OK) {
            if(!size && !authorize_commit()) status=FAT_ERR_CANCELLED;
            else if(replace) status=fat_write_file_replace_source_path(resolved,source,0,size);
            else status=fat_write_file_new_source_path(resolved,source,0,size);
        }
        app_fat_invalidate_media_cache();
    }
    /* Replay the result until CLOSE. Duplicate COMMIT never repeats a write.
     * A lost DONE is uncertain at the PC; it must not blindly restart /Y. */
    for(attempt=0;attempt<RETRIES;++attempt) {
        control[0]=(unsigned char)status;
        for(i=0;i<4;++i) control[i+1]=(unsigned char)(file_crc[i]^255);
        send(DONE,received,5);
        if(receive() && ((kind==CLOSE && !length) || stopped)) break;
    }
    app_uart_restore();
    app_puts(status==FAT_OK?"SDRECV: saved\n":"SDRECV: failed/cancelled\n");
    app_exit(status==FAT_OK?0:1);
}
