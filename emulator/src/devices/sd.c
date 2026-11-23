#include "jre8emu/sd.h"
#include <stdlib.h>
#include <string.h>

struct emu_sd_overlay { uint32_t lba; uint8_t data[512]; emu_sd_overlay *next; };

void emu_sd_init(emu_sd *s) { memset(s,0,sizeof *s); s->idle=true; }

void emu_sd_close(emu_sd *s)
{
    emu_sd_overlay *entry=s->overlay;
    while(entry) { emu_sd_overlay *next=entry->next; free(entry); entry=next; }
    if(s->image) fclose(s->image);
    emu_sd_init(s);
}

emu_result emu_sd_open(emu_sd *s,const char *path)
{
    FILE *image=fopen(path,"rb");
    long length;
    if(!image) return EMU_IO_ERROR;
    if(fseek(image,0,SEEK_END)!=0 || (length=ftell(image))<512 ||
       length%512 || length>32L*1024L*1024L || fseek(image,0,SEEK_SET)!=0) {
        fclose(image); return EMU_INVALID;
    }
    emu_sd_close(s); s->image=image; s->sectors=(uint32_t)(length/512);
    return EMU_OK;
}

emu_result emu_sd_sector_read(emu_sd *s,uint32_t lba,uint8_t *data)
{
    emu_sd_overlay *entry;
    if(!s->image || lba>=s->sectors) return EMU_INVALID;
    for(entry=s->overlay;entry;entry=entry->next)
        if(entry->lba==lba) { memcpy(data,entry->data,512); ++s->reads; return EMU_OK; }
    if(fseek(s->image,(long)lba*512L,SEEK_SET)!=0 || fread(data,1,512,s->image)!=512) {
        s->io_error=true; return EMU_IO_ERROR;
    }
    ++s->reads; return EMU_OK;
}

emu_result emu_sd_sector_write(emu_sd *s,uint32_t lba,const uint8_t *data)
{
    emu_sd_overlay *entry;
    if(!s->image || lba>=s->sectors) return EMU_INVALID;
    for(entry=s->overlay;entry;entry=entry->next) if(entry->lba==lba) break;
    if(!entry) {
        entry=malloc(sizeof *entry);
        if(!entry) return EMU_IO_ERROR;
        entry->lba=lba; entry->next=s->overlay; s->overlay=entry;
    }
    memcpy(entry->data,data,512); ++s->writes; return EMU_OK;
}

static uint16_t crc16(const uint8_t *bytes,unsigned count)
{
    uint16_t crc=0; unsigned i,b;
    for(i=0;i<count;++i) {
        crc^=(uint16_t)bytes[i]<<8;
        for(b=0;b<8;++b) crc=(uint16_t)((crc<<1)^((crc&0x8000)?0x1021:0));
    }
    return crc;
}

static uint8_t crc7(const uint8_t *bytes,unsigned count)
{
    uint8_t crc=0; unsigned i,b;
    for(i=0;i<count;++i)
        for(b=0;b<8;++b) {
            bool xor_bit=((bytes[i]<<(b))&0x80u)!=0;
            xor_bit=xor_bit!=((crc&0x40u)!=0);
            crc=(uint8_t)((crc<<1)&0x7f);
            if(xor_bit) crc^=9;
        }
    return (uint8_t)((crc<<1)|1u);
}

static void reply(emu_sd *s,uint8_t value)
{
    s->response_at=0; s->response_count=2;
    s->response[0]=0xff; s->response[1]=value;
}

static void data_reply(emu_sd *s,const uint8_t *data,unsigned length)
{
    uint16_t crc=crc16(data,length);
    s->response[2]=0xff; s->response[3]=0xfe;
    memcpy(s->response+4,data,length);
    s->response[4+length]=(uint8_t)(crc>>8); s->response[5+length]=(uint8_t)crc;
    s->response_count=6+length;
}

static void command(emu_sd *s)
{
    uint8_t cmd=s->command[0]&63u;
    uint32_t arg=((uint32_t)s->command[1]<<24)|((uint32_t)s->command[2]<<16)|
                 ((uint32_t)s->command[3]<<8)|s->command[4];
    bool app=s->app;
    uint8_t data[512]={0};
    s->app=false; ++s->commands;
    reply(s,s->idle?1:0);
    if((s->crc_enabled || cmd==0 || cmd==8) && s->command[5]!=crc7(s->command,5)) {
        s->response[1]|=8; return;
    }
    switch(cmd) {
    case 0:
        s->idle=true; s->initialized=false; s->response[1]=1; s->crc_enabled=false; break;
    case 8:
        s->response[2]=0; s->response[3]=0; s->response[4]=1;
        s->response[5]=(uint8_t)arg; s->response_count=6;
        if((arg&0xfff)!=0x1aa) s->response[1]|=0x40;
        break;
    case 55: s->app=true; break;
    case 41:
        if(!app) { s->response[1]|=4; break; }
        s->idle=false; s->initialized=true; s->response[1]=0; break;
    case 58:
        s->response[2]=(uint8_t)(s->initialized?0xc0:0x40);
        s->response[3]=0xff; s->response[4]=0x80; s->response[5]=0;
        s->response_count=6; break;
    case 59: s->crc_enabled=(arg&1)!=0; break;
    case 16: if(arg!=512) s->response[1]|=0x40; break;
    case 13: s->response[2]=0; s->response_count=3; break;
    case 9: {
        uint32_t units=(s->sectors+1023)/1024;
        uint32_t size=units?units-1:0;
        data[0]=0x40; data[3]=0x32; data[4]=0x5b; data[5]=0x59;
        data[7]=(uint8_t)((size>>16)&63); data[8]=(uint8_t)(size>>8); data[9]=(uint8_t)size;
        data[10]=0x7f; data[11]=0x80; data[12]=0x0a; data[14]=0x40;
        data[15]=crc7(data,15); data_reply(s,data,16); break;
    }
    case 10:
        data[0]=0x7f; memcpy(data+1,"JREEMU",6); data[15]=crc7(data,15);
        data_reply(s,data,16); break;
    case 17:
        if(!s->initialized) { s->response[1]=1; break; }
        if(arg>=s->sectors) { s->response[1]=0x20; break; }
        if(emu_sd_sector_read(s,arg,data)!=EMU_OK) { s->response[2]=1; s->response_count=3; break; }
        data_reply(s,data,512); break;
    case 24: case 25:
        if(!s->initialized) { s->response[1]=1; break; }
        if(arg>=s->sectors) { s->response[1]=0x20; break; }
        s->write_lba=arg; s->write_count=0; s->write_pending=true;
        s->multi_write=cmd==25; break;
    case 23: if(!app) s->response[1]|=4; break;
    default: s->response[1]|=4; break; /* Unsupported command reports illegal. */
    }
}

void emu_sd_select(emu_sd *s,bool selected)
{
    if(s->selected==selected) return;
    s->selected=selected; s->command_count=0; s->response_count=0; s->response_at=0;
    s->write_pending=false; s->write_count=0;
    /* APP_CMD survives CS changes; power/idle state and programming busy do too. */
}

uint8_t emu_sd_transfer(emu_sd *s,uint8_t data,emu_tick tick)
{
    if(!s->image) return 0xff;
    if(!s->selected) { if(s->startup_clocks<80) s->startup_clocks+=8; return 0xff; }
    if(s->startup_clocks<74) return 0xff;
    if(s->response_at<s->response_count) return s->response[s->response_at++];
    if(tick<s->busy_until) return 0;
    if(s->write_pending) {
        if(s->write_count==0) {
            if(s->multi_write && data==0xfd) { s->write_pending=false; return 0xff; }
            if(data==(s->multi_write?0xfc:0xfe)) s->write_count=1;
        } else {
            s->write_data[s->write_count++-1]=data;
            if(s->write_count==515) {
                uint16_t crc=crc16(s->write_data,512);
                bool valid=!s->crc_enabled ||
                    (s->write_data[512]==(uint8_t)(crc>>8) && s->write_data[513]==(uint8_t)crc);
                uint8_t response=valid?0x05:0x0b;
                if(valid && emu_sd_sector_write(s,s->write_lba,s->write_data)!=EMU_OK) response=0x0d;
                s->response_at=0; s->response_count=1; s->response[0]=response;
                s->write_pending=s->multi_write; s->write_count=0; ++s->write_lba;
                s->busy_until=tick>UINT64_MAX-250000?UINT64_MAX:tick+250000;
            }
        }
        return 0xff;
    }
    if(!s->command_count && (data&0xc0)!=0x40) return 0xff;
    s->command[s->command_count++]=data;
    if(s->command_count==6) { s->command_count=0; command(s); }
    return 0xff;
}
