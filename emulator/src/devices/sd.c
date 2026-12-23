#include "jre8emu/sd.h"
#include "jre8emu/hash.h"
#include "jre8emu/file.h"
#include "jre8emu/state.h"
#include <stdlib.h>
#include <string.h>

struct emu_sd_overlay { uint32_t lba; uint8_t data[512]; emu_sd_overlay *next; };

void emu_sd_init(emu_sd *s) { memset(s,0,sizeof *s); s->idle=true; s->powered=true; s->csd_flags=0x40; }

void emu_sd_overlay_discard(emu_sd *s)
{
    emu_sd_overlay *entry=s->overlay;
    while(entry) { emu_sd_overlay *next=entry->next; free(entry); entry=next; }
    s->overlay=NULL;
    s->overlay_dirty=false;
}
void emu_sd_close(emu_sd *s)
{
    emu_sd_overlay_discard(s);
    if(s->image) fclose(s->image);
    emu_sd_init(s);
}

emu_result emu_sd_open(emu_sd *s,const char *path)
{
    FILE *image=fopen(path,"rb");
    uint8_t digest[32];
    long length;
    if(!image) return EMU_IO_ERROR;
    if(fseek(image,0,SEEK_END)!=0 || (length=ftell(image))<512 ||
       length%512 || length>32L*1024L*1024L || fseek(image,0,SEEK_SET)!=0) {
        fclose(image); return EMU_INVALID;
    }
    if(emu_sha256_file(image,digest)!=EMU_OK) { fclose(image); return EMU_IO_ERROR; }
    emu_sd_close(s); s->image=image; s->sectors=(uint32_t)(length/512);
    memcpy(s->base_digest,digest,32);
    return EMU_OK;
}

emu_result emu_sd_sector_read(emu_sd *s,uint32_t lba,uint8_t *data)
{
    emu_sd_overlay *entry;
    if(!s->image || !s->powered || lba>=s->sectors) return EMU_INVALID;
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
    if(!s->image || !s->powered || s->write_protected || (s->csd_flags&0x30) || lba>=s->sectors) return EMU_INVALID;
    for(entry=s->overlay;entry;entry=entry->next) if(entry->lba==lba) break;
    if(!entry) {
        entry=malloc(sizeof *entry);
        if(!entry) return EMU_IO_ERROR;
        entry->lba=lba; entry->next=s->overlay; s->overlay=entry;
    }
    memcpy(entry->data,data,512); ++s->writes; s->overlay_dirty=true; return EMU_OK;
}

/* J8OVL version 1 is explicitly little endian; no pointers/native structs.
 * SHA256 covers header + sorted records, followed by the 32-byte checksum.
 * This detects corruption/base mismatch; it is not an authentication scheme. */
static void put32(uint8_t *p,uint32_t n)
{ unsigned i; for(i=0;i<4;++i) p[i]=(uint8_t)(n>>(i*8)); }
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static int compare_lba(const void *a,const void *b)
{
    const emu_sd_overlay *const *x=a,*const *y=b;
    return (*x)->lba<(*y)->lba?-1:(*x)->lba>(*y)->lba?1:0;
}
emu_result emu_sd_overlay_save(emu_sd *s,const char *path)
{
    emu_sd_overlay *entry,**sorted; uint32_t count=0,i;
    uint8_t header[48]={ 'J','8','O','V','L',1,0,0 },digest[32],record[516];
    emu_sha256 hash; FILE *file; char *temporary; bool ok=true; emu_result result;
    if(!s->image || emu_file_same(s->image,path)) return EMU_INVALID;
    result=emu_sha256_file(s->image,digest);
    if(result!=EMU_OK) return result;
    if(memcmp(digest,s->base_digest,32)) return EMU_INVALID;
    for(entry=s->overlay;entry;entry=entry->next) ++count;
    sorted=malloc((count?count:1)*sizeof *sorted); if(!sorted) return EMU_IO_ERROR;
    i=0; for(entry=s->overlay;entry;entry=entry->next) sorted[i++]=entry;
    qsort(sorted,count,sizeof *sorted,compare_lba);
    memcpy(header+8,digest,32); put32(header+40,s->sectors); put32(header+44,count);
    result=emu_file_begin(path,&file,&temporary);
    if(result!=EMU_OK) { free(sorted); return result; }
    emu_sha256_init(&hash); emu_sha256_update(&hash,header,sizeof header);
    ok=fwrite(header,1,sizeof header,file)==sizeof header;
    for(i=0;i<count && ok;++i) {
        put32(record,sorted[i]->lba); memcpy(record+4,sorted[i]->data,512);
        emu_sha256_update(&hash,record,sizeof record);
        ok=fwrite(record,1,sizeof record,file)==sizeof record;
    }
    emu_sha256_finish(&hash,digest);
    if(ok) ok=fwrite(digest,1,32,file)==32;
    free(sorted); result=emu_file_finish(file,temporary,path,ok);
    if(result==EMU_OK) s->overlay_dirty=false;
    return result;
}
emu_result emu_sd_overlay_load(emu_sd *s,const char *path)
{
    uint8_t header[48],record[516],expected[32],actual[32];
    FILE *file; emu_sd draft; emu_sha256 hash; uint32_t count,i,previous=0;
    emu_result result=EMU_INVALID; bool valid;
    if(!s->image || emu_file_same(s->image,path)) return EMU_INVALID;
    if(emu_sha256_file(s->image,actual)!=EMU_OK) return EMU_IO_ERROR;
    if(memcmp(actual,s->base_digest,32)) return EMU_INVALID;
    file=fopen(path,"rb"); if(!file) return EMU_IO_ERROR;
    emu_sd_init(&draft); draft.image=s->image; draft.sectors=s->sectors;
    if(fread(header,1,48,file)!=48 || memcmp(header,"J8OVL\1\0\0",8) ||
       memcmp(header+8,s->base_digest,32) || get32(header+40)!=s->sectors) goto done;
    count=get32(header+44); if(count>s->sectors) goto done;
    emu_sha256_init(&hash); emu_sha256_update(&hash,header,48);
    for(i=0;i<count;++i) {
        uint32_t lba;
        if(fread(record,1,516,file)!=516) goto done;
        emu_sha256_update(&hash,record,516); lba=get32(record);
        if(lba>=s->sectors || (i && lba<=previous)) goto done;
        previous=lba; result=emu_sd_sector_write(&draft,lba,record+4);
        if(result!=EMU_OK) goto done;
        result=EMU_INVALID;
    }
    emu_sha256_finish(&hash,actual);
    valid=fread(expected,1,32,file)==32 && !memcmp(expected,actual,32) && fgetc(file)==EOF && !ferror(file);
    if(valid) result=EMU_OK;
done:
    if(fclose(file)) result=EMU_IO_ERROR;
    if(result==EMU_OK) { emu_sd_overlay_discard(s); s->overlay=draft.overlay; draft.overlay=NULL; }
    emu_sd_overlay_discard(&draft); return result;
}
void emu_sd_power(emu_sd *s,bool powered)
{
    s->powered=powered; s->selected=false; s->idle=true; s->initialized=false;
    s->app=false; s->crc_enabled=false; s->startup_clocks=0; s->command_count=0;
    s->response_at=s->response_count=s->write_count=0;
    s->write_pending=s->multi_write=s->multi_read=false; s->busy_until=0;
    s->program_csd=false;
    s->written_blocks=0;
    s->erase_phase=s->status2=0; s->erase_first=s->erase_last=0;
    /* Completed sectors persist in the overlay. An incomplete token is lost. */
}
void emu_sd_serialize(emu_sd *card,emu_state_stream *s)
{
    uint32_t count=0,i,base_sectors=card->sectors,previous=0; emu_sd_overlay *entry,**sorted=NULL;
    uint8_t identity[32]; bool dirty;
#define F(M,W) EMU_FIELD(emu_sd,M,W)
#define B(M) EMU_BOOL(emu_sd,M)
    static const emu_state_field fields[]={F(sectors,4),B(selected),B(idle),B(app),B(crc_enabled),B(initialized),
        F(command,1),F(command_count,1),F(response,1),F(response_at,4),F(response_count,4),F(startup_clocks,4),
        F(write_data,1),F(write_count,4),B(write_pending),B(multi_write),F(write_lba,4),F(busy_until,8),
        F(commands,8),F(reads,8),F(writes,8),B(io_error),F(base_digest,1),B(multi_read),B(sdsc),B(powered),
        B(write_protected),B(overlay_dirty),F(read_lba,4)};
    static const emu_state_field counter[]={ {0,1,4} };
#undef F
#undef B
    memcpy(identity,card->base_digest,32);
    EMU_FIELDS(s,card,fields);
    if(s->reading && (card->sectors!=base_sectors || memcmp(identity,card->base_digest,32) ||
       card->command_count>5 || card->response_count>520 || card->response_at>card->response_count ||
       card->write_count>514 || card->startup_clocks>80)) s->failed=true;
    dirty=card->overlay_dirty;
    if(!s->reading) for(entry=card->overlay;entry;entry=entry->next) ++count;
    EMU_FIELDS(s,&count,counter); if(count>card->sectors) s->failed=true;
    if(!s->reading && count && !s->failed) {
        sorted=malloc(count*sizeof *sorted);
        if(!sorted) s->failed=true;
        else { i=0; for(entry=card->overlay;entry;entry=entry->next) sorted[i++]=entry;
            qsort(sorted,count,sizeof *sorted,compare_lba); }
    }
    for(i=0;i<count && !s->failed;++i) {
        uint32_t lba=s->reading?0:sorted[i]->lba; uint8_t data[512];
        EMU_FIELDS(s,&lba,counter);
        if(!s->reading) memcpy(data,sorted[i]->data,512);
        emu_state_bytes(s,data,512);
        if(s->reading && !s->failed) {
            if((i && lba<=previous) || lba>=card->sectors) s->failed=true;
            else {
                /* Restore completed writes even if the snapshotted card has
                 * since been powered off or write-protected. */
                emu_sd_overlay *loaded=malloc(sizeof *loaded);
                if(!loaded) s->failed=true;
                else { loaded->lba=lba; memcpy(loaded->data,data,512); loaded->next=card->overlay; card->overlay=loaded; }
            }
        }
        previous=lba;
    }
    free(sorted);
    card->overlay_dirty=dirty;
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

static void data_reply_after(emu_sd *s,unsigned prefix,const uint8_t *data,unsigned length)
{
    uint16_t crc=crc16(data,length);
    s->response[prefix++]=0xff; s->response[prefix++]=0xfe;
    memcpy(s->response+prefix,data,length);
    prefix+=length;
    s->response[prefix++]=(uint8_t)(crc>>8); s->response[prefix++]=(uint8_t)crc;
    s->response_count=prefix;
}

static void data_reply(emu_sd *s,const uint8_t *data,unsigned length)
{ data_reply_after(s,2,data,length); }

static void erase_reset(emu_sd *s)
{ s->erase_phase=0; s->erase_first=s->erase_last=0; }

/* Allocate the complete replacement before changing existing sectors. This
 * keeps a host allocation failure from silently erasing part of the range. */
static bool erase_range(emu_sd *s)
{
    emu_sd_overlay *draft=NULL,**link,*entry; uint32_t lba;
    for(lba=s->erase_first;lba<=s->erase_last;++lba) {
        entry=calloc(1,sizeof *entry);
        if(!entry) {
            while(draft) { entry=draft; draft=entry->next; free(entry); }
            s->io_error=true; return false;
        }
        entry->lba=lba; entry->next=draft; draft=entry;
    }
    link=&s->overlay;
    while(*link) {
        entry=*link;
        if(entry->lba>=s->erase_first && entry->lba<=s->erase_last) {
            *link=entry->next; free(entry);
        } else link=&entry->next;
    }
    *link=draft; s->overlay_dirty=true;
    s->writes+=(uint64_t)s->erase_last-s->erase_first+1;
    return true;
}

static bool csd(const emu_sd *s,uint8_t data[16])
{
    uint32_t units=(s->sectors+1023)/1024,size=units?units-1:0;
    memset(data,0,16);
    /* Classes 0/2/4/5/8/10; lock/password class 7 is not implemented. */
    data[0]=0x40; data[1]=0x0e; data[3]=0x32; data[4]=0x53; data[5]=0x59;
    data[7]=(uint8_t)((size>>16)&63); data[8]=(uint8_t)(size>>8); data[9]=(uint8_t)size;
    data[10]=0x7f; data[11]=0x80; data[12]=0x0a; data[13]=0x40; data[14]=s->csd_flags;
    if(s->sdsc) {
        unsigned multiplier=0; uint32_t small=s->sectors/4;
        if(s->sectors%4) return false;
        while(small>4096 && multiplier<7) { ++multiplier; small>>=1; }
        if(!small || small>4096 || (small<<(multiplier+2))!=s->sectors) return false;
        size=small-1; data[0]=0;
        data[6]=(uint8_t)((size>>10)&3); data[7]=(uint8_t)(size>>2);
        data[8]=(uint8_t)((size&3)<<6); data[9]=(uint8_t)(multiplier>>1);
        data[10]=(uint8_t)(((multiplier&1)<<7)|0x7f);
    }
    data[15]=crc7(data,15); return true;
}
static bool program_csd(emu_sd *s)
{
    uint8_t old[16],mask=s->sdsc?0xfc:0x70,once=s->sdsc?0xe0:0x60;
    if(!csd(s,old) || memcmp(old,s->write_data,14) ||
       ((old[14]^s->write_data[14])&~mask) ||
       (old[14]&once&~s->write_data[14]) || s->write_data[15]!=crc7(s->write_data,15)) {
        s->status2|=0x80; return false;
    }
    s->csd_flags=s->write_data[14]; return true;
}
static void command(emu_sd *s,emu_tick tick)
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
    /* SD Physical Layer 3.01 sections 4.3.5 and 7.3: CMD13 may inspect
     * between erase commands; another command cancels the pending sequence. */
    if(s->erase_phase && cmd!=13 && cmd!=32 && cmd!=33 && cmd!=38 && cmd!=0) {
        erase_reset(s); s->response[1]|=2;
    }
    switch(cmd) {
    case 0:
        s->idle=true; s->initialized=false; s->response[1]=1; s->crc_enabled=false;
        s->multi_read=s->multi_write=s->write_pending=false; s->written_blocks=0;
        s->program_csd=false;
        erase_reset(s); s->status2=0; break;
    case 6: {
        unsigned group;
        if(app) { s->response[1]|=4; break; } /* ACMD6 is from native SD mode. */
        if(!s->initialized) break;
        /* Switch Function Status v0. This SPI profile offers default functions
         * only. Value 15 in an argument leaves the group unchanged. */
        data[1]=100; /* Nominal default current in mA for this profile. */
        for(group=0;group<6;++group) {
            unsigned request=(arg>>(4*group))&15, selection=request==0 || request==15?0:15;
            data[12-2*group]=0x80; data[13-2*group]=1;
            data[16-group/2]|=(uint8_t)(selection<<(4*(group%2)));
            if(selection==15) data[1]=0;
        }
        data_reply(s,data,64); break;
    }
    case 8:
        s->response[2]=0; s->response[3]=0;
        s->response[4]=(arg&0xf00)==0x100?1:0;
        s->response[5]=(uint8_t)arg; s->response_count=6;
        break;
    case 55: s->app=true; break;
    case 41:
        if(!app) { s->response[1]|=4; break; }
        if(!s->sdsc && !(arg&0x40000000)) break;
        s->idle=false; s->initialized=true; s->response[1]=0; break;
    case 58:
        /* CCS is valid only after the card finishes power-up. */
        s->response[2]=(uint8_t)(s->initialized?(s->sdsc?0x80:0xc0):0);
        s->response[3]=0xff; s->response[4]=0x80; s->response[5]=0;
        s->response_count=6; break;
    case 59: s->crc_enabled=(arg&1)!=0; break;
    case 16: if(arg!=512) s->response[1]|=0x40; break;
    case 13:
        s->response[2]=s->status2; s->status2=0; s->response_count=3;
        /* SD Status describes a regular one-bit card with no optional
         * speed, erase timing or protection features advertised. */
        if(app && s->initialized) data_reply_after(s,3,data,64);
        break;
    case 9: {
        if(!s->initialized) break;
        if(!csd(s,data)) { s->response[1]|=0x40; break; }
        data_reply(s,data,16); break;
    }
    case 10:
        if(!s->initialized) break;
        data[0]=0x7f; memcpy(data+1,"JREEMU",6); data[15]=crc7(data,15);
        data_reply(s,data,16); break;
    case 12:
        s->multi_read=false; s->write_pending=false; s->multi_write=false;
        s->busy_until=0; break;
    case 17: case 18:
        if(!s->initialized) { s->response[1]=1; break; }
        if(s->sdsc) { if(arg&511) { s->response[1]=0x40; break; } arg>>=9; }
        if(arg>=s->sectors) { s->response[1]=0x20; break; }
        if(emu_sd_sector_read(s,arg,data)!=EMU_OK) { s->response[2]=1; s->response_count=3; break; }
        data_reply(s,data,512); s->multi_read=cmd==18; s->read_lba=arg+1; break;
    case 22:
        if(!app) { s->response[1]|=4; break; }
        if(!s->initialized) break;
        data[0]=(uint8_t)(s->written_blocks>>24); data[1]=(uint8_t)(s->written_blocks>>16);
        data[2]=(uint8_t)(s->written_blocks>>8); data[3]=(uint8_t)s->written_blocks;
        data_reply(s,data,4); break;
    case 24: case 25:
        if(!s->initialized) { s->response[1]=1; break; }
        if(s->write_protected || (s->csd_flags&0x30)) { s->response[1]=0x40; break; }
        if(s->sdsc) { if(arg&511) { s->response[1]=0x40; break; } arg>>=9; }
        if(arg>=s->sectors) { s->response[1]=0x20; break; }
        s->write_lba=arg; s->write_count=0; s->written_blocks=0; s->write_pending=true;
        s->multi_write=cmd==25; break;
    case 27:
        if(!s->initialized) break;
        if(s->write_protected) { s->response[1]|=0x40; break; }
        s->write_pending=s->program_csd=true; s->multi_write=false; s->write_count=0; break;
    case 23: if(!app) s->response[1]|=4; break;
    case 32: case 33:
        if(!s->initialized) break;
        if(app) { s->response[1]|=4; erase_reset(s); break; }
        if((cmd==32 && s->erase_phase) || (cmd==33 && s->erase_phase!=1)) {
            s->response[1]|=0x10; erase_reset(s); break;
        }
        /* Erase addresses ignore the sub-block bits for SDSC. */
        if(s->sdsc) arg>>=9;
        if(arg>=s->sectors) { s->response[1]|=0x20; erase_reset(s); break; }
        if(cmd==32) { s->erase_first=arg; s->erase_phase=1; }
        else if(arg<s->erase_first) { s->response[1]|=0x40; erase_reset(s); }
        else { s->erase_last=arg; s->erase_phase=2; }
        break;
    case 38:
        if(!s->initialized) break;
        if(app) { s->response[1]|=4; erase_reset(s); break; }
        if(s->erase_phase!=2) { s->response[1]|=0x10; erase_reset(s); break; }
        if(arg) { s->response[1]|=0x40; erase_reset(s); break; }
        if(s->write_protected || (s->csd_flags&0x30)) s->status2|=0x20; /* WP_ERASE_SKIP in R2. */
        else if(!erase_range(s)) s->status2|=4;
        else s->busy_until=tick>UINT64_MAX-250000?UINT64_MAX:tick+250000;
        erase_reset(s); break;
    case 51:
        if(!app) { s->response[1]|=4; break; }
        if(!s->initialized) break;
        /* SCR structure 0, SD physical spec 2.0, single-bit profile. */
        data[0]=2; data[1]=1;
        data_reply(s,data,8); break;
    default: s->response[1]|=4; break; /* Unsupported command reports illegal. */
    }
}

void emu_sd_select(emu_sd *s,bool selected)
{
    if(s->selected==selected) return;
    s->selected=selected; s->command_count=0; s->response_count=0; s->response_at=0;
    s->write_pending=false; s->multi_write=false; s->write_count=0;
    s->program_csd=false;
    s->multi_read=false;
    /* APP_CMD survives CS changes; power/idle state and programming busy do too. */
}

uint8_t emu_sd_transfer(emu_sd *s,uint8_t data,emu_tick tick)
{
    if(!s->image || !s->powered) return 0xff;
    if(!s->selected) { if(s->startup_clocks<80) s->startup_clocks+=8; return 0xff; }
    if(s->startup_clocks<74) return 0xff;
    /* CMD12 can stop a multiple read without an extra data block, including
     * while MISO is shifting the previous block. MOSI is independent. */
    if(s->multi_read && (s->command_count || data==0x4c)) {
        uint8_t outgoing=s->response_at<s->response_count?s->response[s->response_at++]:0xff;
        s->command[s->command_count++]=data;
        if(s->command_count==6) { s->command_count=0; command(s,tick); }
        return outgoing;
    }
    if(s->response_at<s->response_count) return s->response[s->response_at++];
    if(tick<s->busy_until) return 0;
    if(s->multi_read) {
        uint8_t bytes[512];
        if(s->read_lba>=s->sectors || emu_sd_sector_read(s,s->read_lba,bytes)!=EMU_OK) {
            s->multi_read=false; return 8;
        }
        ++s->read_lba; data_reply(s,bytes,512); s->response_at=3;
        return s->response[2];
    }
    if(s->write_pending) {
        if(s->write_count==0) {
            if(s->multi_write && data==0xfd) {
                s->write_pending=s->multi_write=false; return 0xff;
            }
            if(data==(s->multi_write?0xfc:0xfe)) s->write_count=1;
        } else {
            s->write_data[s->write_count++-1]=data;
            unsigned size=s->program_csd?16:512;
            if(s->write_count==size+3) {
                uint16_t crc=crc16(s->write_data,size);
                bool valid=!s->crc_enabled ||
                    (s->write_data[size]==(uint8_t)(crc>>8) && s->write_data[size+1]==(uint8_t)crc);
                uint8_t response=valid?0x05:0x0b;
                bool registers=s->program_csd;
                if(valid && (registers?!program_csd(s):emu_sd_sector_write(s,s->write_lba,s->write_data)!=EMU_OK)) response=0x0d;
                s->response_at=0; s->response_count=1; s->response[0]=response;
                s->write_count=0;
                if(response==0x05) {
                    s->write_pending=s->multi_write;
                    if(!registers) { ++s->write_lba; ++s->written_blocks; }
                    s->busy_until=tick>UINT64_MAX-250000?UINT64_MAX:tick+250000;
                } else {
                    /* A rejected payload is not programmed. End the data
                     * phase so the host can stop/recover with CMD12. */
                    s->write_pending=s->multi_write=false;
                }
                s->program_csd=false;
            }
        }
        return 0xff;
    }
    if(!s->command_count && (data&0xc0)!=0x40) return 0xff;
    s->command[s->command_count++]=data;
    if(s->command_count==6) { s->command_count=0; command(s,tick); }
    return 0xff;
}
