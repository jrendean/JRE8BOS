#include "jre8emu/host_input.h"
#include <string.h>
/* Match ATtiny US set-2 translation and packet ordering. Modifier/caps keys
 * are consumed by the adapter; other makes precede CHAR/NAV and every break
 * emits KEY_UP. Keep this model separate from firmware as a protocol oracle. */
typedef struct { uint8_t scan; char normal,shift; } key;
static const key keys[]={
    {0x0d,'\t','\t'},{0x0e,'`','~'},{0x15,'q','Q'},{0x16,'1','!'},
    {0x1a,'z','Z'},{0x1b,'s','S'},{0x1c,'a','A'},{0x1d,'w','W'},
    {0x1e,'2','@'},{0x21,'c','C'},{0x22,'x','X'},{0x23,'d','D'},
    {0x24,'e','E'},{0x25,'4','$'},{0x26,'3','#'},{0x29,' ',' '},
    {0x2a,'v','V'},{0x2b,'f','F'},{0x2c,'t','T'},{0x2d,'r','R'},
    {0x2e,'5','%'},{0x31,'n','N'},{0x32,'b','B'},{0x33,'h','H'},
    {0x34,'g','G'},{0x35,'y','Y'},{0x36,'6','^'},{0x3a,'m','M'},
    {0x3b,'j','J'},{0x3c,'u','U'},{0x3d,'7','&'},{0x3e,'8','*'},
    {0x41,',','<'},{0x42,'k','K'},{0x43,'i','I'},{0x44,'o','O'},
    {0x45,'0',')'},{0x46,'9','('},{0x49,'.','>'},{0x4a,'/','?'},
    {0x4b,'l','L'},{0x4c,';',':'},{0x4d,'p','P'},{0x4e,'-','_'},
    {0x52,'\'','"'},{0x54,'[','{'},{0x55,'=','+'},{0x5a,'\r','\r'},
    {0x5b,']','}'},{0x5d,'\\','|'},{0x66,'\b','\b'},{0x69,'1','1'},
    {0x6b,'4','4'},{0x6c,'7','7'},{0x70,'0','0'},{0x71,'.','.'},
    {0x72,'2','2'},{0x73,'5','5'},{0x74,'6','6'},{0x75,'8','8'},
    {0x76,27,27},{0x79,'+','+'},{0x7a,'3','3'},{0x7b,'-','-'},
    {0x7c,'*','*'},{0x7d,'9','9'}
};
static emu_result push(emu_host_input *in,unsigned type,unsigned device,unsigned lo,unsigned hi)
{
    if(in->count==EMU_HOST_INPUT_CAPACITY) { ++in->overflow; in->lost=true; return EMU_OVERFLOW; }
    in->packets[(in->head+in->count)%EMU_HOST_INPUT_CAPACITY]=
        type|(device<<8)|((lo&255)<<16)|((hi&255)<<24);
    ++in->count; return EMU_OK;
}
static bool forwarded_key(unsigned index)
{
    unsigned scan=index&255;
    return scan!=0x12 && scan!=0x59 && scan!=0x14 && index!=0x58;
}
emu_result emu_host_key(emu_host_input *in,uint8_t scan,bool extended,bool down)
{
    unsigned i,index=scan+(extended?256:0),ch=0,nav=0;
    emu_result result;
    bool was=in->held[index],shift,ctrl;
    in->held[index]=down;
    if(in->firmware) return push(in,0x80,0,scan,(down?1:0)|(extended?2:0));
    if(!forwarded_key(index)) {
        if(index==0x58 && down&&!was) in->caps=!in->caps;
        return EMU_OK;
    }
    result=push(in,down?0x10:0x11,0,scan,extended?1:0);
    if(result!=EMU_OK || !down) return result;
    shift=in->held[0x12]||in->held[0x59]; ctrl=in->held[0x14]||in->held[0x114];
    if(extended) {
        if(scan==0x6b) nav=1;
        if(scan==0x74) nav=2;
        if(scan==0x75) nav=3;
        if(scan==0x72) nav=4;
        if(scan==0x4a) ch='/';
        if(scan==0x5a) ch='\r';
    } else for(i=0;i<sizeof keys/sizeof *keys;++i) if(keys[i].scan==scan) {
        bool upper=keys[i].normal>='a' && keys[i].normal<='z'?(shift!=in->caps):shift;
        ch=(uint8_t)(upper?keys[i].shift:keys[i].normal); break;
    }
    if(ctrl) {
        if(ch>='a' && ch<='z') ch=ch-'a'+1;
        else if(ch>='A' && ch<='Z') ch=ch-'A'+1;
        else if(ch>='[' && ch<=']') ch=ch-'['+27;
        else if(ch=='^') ch=30; else if(ch=='_' || ch=='-') ch=31; else ch=0;
    }
    if(down&&nav) return push(in,0x13,0,nav,0);
    if(ch) return push(in,0x12,0,ch,0);
    return EMU_OK;
}
emu_result emu_host_mouse(emu_host_input *in,int dx,int dy,uint8_t buttons)
{
    emu_result result;
    buttons&=7;
    if(in->firmware) {
        bool changed=buttons!=in->mouse_buttons; in->mouse_buttons=buttons;
        if(!dx && !dy && changed) return push(in,0x82,buttons,0,0);
        while(dx || dy) {
            int x=dx>127?127:dx< -127?-127:dx,y=dy>127?127:dy< -127?-127:dy;
            result=push(in,0x82,buttons,(uint8_t)x,(uint8_t)y); if(result!=EMU_OK) return result;
            dx-=x; dy-=y;
        }
        return EMU_OK;
    }
    if(buttons!=in->mouse_buttons) {
        in->mouse_buttons=buttons; /* Track physical state even if its packet is lost. */
        result=push(in,0x31,5,buttons,0); if(result!=EMU_OK) return result;
    }
    while(dx || dy) {
        int x=dx>127?127:dx< -127?-127:dx,y=dy>127?127:dy< -127?-127:dy;
        result=push(in,0x30,5,(uint8_t)x,(uint8_t)y); if(result!=EMU_OK) return result;
        dx-=x; dy-=y;
    }
    return EMU_OK;
}
emu_result emu_host_snes(emu_host_input *in,unsigned port,uint16_t buttons)
{
    emu_result result;
    if(port>=4) return EMU_INVALID;
    buttons&=0xfff;
    if(in->snes[port]==buttons) return EMU_OK;
    in->snes[port]=buttons;
    result=push(in,0x20,port+1,buttons,buttons>>8);
    return result;
}
emu_result emu_host_wheel(emu_host_input *in,int delta)
{
    while(delta) {
        int amount=delta>127?127:delta< -127?-127:delta;
        emu_result result=push(in,0x32,5,(uint8_t)amount,0);
        if(result!=EMU_OK) return result;
        delta-=amount;
    }
    return EMU_OK;
}
static void firmware_releases(emu_host_input *in,bool clear)
{
    unsigned i;
    for(i=0;i<512;++i) if(in->transmitted[i]) (void)push(in,0x80,0,i&255,i>=256?2:0);
    (void)push(in,0x31,5,clear?0:in->mouse_buttons,0);
    for(i=0;i<4;++i) (void)push(in,0x20,i+1,clear?0:in->snes[i],clear?0:in->snes[i]>>8);
}
void emu_host_release(emu_host_input *in)
{
    unsigned i;
    /* Discard unsent host events and reserve room for every release. Already
     * delivered packets remain in the real 15-event adapter queue. */
    in->head=in->count=0;
    /* A discarded queue may contain a break for a key no longer held on the
     * host. Reset delivered state too; enumerating current holds cannot find it. */
    in->lost=false;
    if(in->firmware) {
        firmware_releases(in,true);
        memset(in->held,0,sizeof in->held);
        memset(in->snes,0,sizeof in->snes); in->mouse_buttons=0;
        return;
    }
    (void)push(in,0x7f,0,1,0);
    /* Release every forwarded raw key, then clear consumed modifiers. */
    for(i=0;i<512;++i) if(in->held[i] && forwarded_key(i))
        (void)emu_host_key(in,(uint8_t)i,i>=256,false);
    memset(in->held,0,sizeof in->held);
    (void)emu_host_mouse(in,0,0,0);
    for(i=0;i<4;++i) (void)emu_host_snes(in,i,0);
}
void emu_host_input_drain(emu_host_input *in,emu_gpio *gpio)
{
    if(in->firmware) {
        while(in->count || in->lost) {
            uint32_t event; emu_result result;
            if(!in->count) {
                in->lost=false; firmware_releases(in,false);
                if(!in->count) break;
            }
            event=in->packets[in->head]; result=emu_adapter_queue(&gpio->adapter,event);
            if(result==EMU_OVERFLOW) break;
            if(result!=EMU_OK) { gpio->adapter.avr.fault=result; break; }
            if((event&255)==0x80) {
                unsigned scan=(event>>16)&255,flags=event>>24;
                in->transmitted[scan+((flags&2)?256:0)]=(flags&1)!=0;
            }
            in->head=(in->head+1)%EMU_HOST_INPUT_CAPACITY; --in->count;
        }
        return;
    }
    for(;;) {
        if(!in->count && in->lost) {
            unsigned i;
            /* The uncertain backlog drains before marker/replay. A snapshot
             * fits (at most 512 keys plus six state packets), without CHARs
             * that would repeat commands. This is functional recovery only. */
            in->lost=false;
            (void)push(in,0x7f,0,1,0);
            for(i=0;i<512;++i) if(in->held[i] && forwarded_key(i))
                (void)push(in,0x10,0,i&255,i>=256);
            (void)push(in,0x31,5,in->mouse_buttons,0);
            for(i=0;i<4;++i) (void)push(in,0x20,i+1,in->snes[i],in->snes[i]>>8);
        }
        if(!in->count || gpio->input_count>=15) break;
        (void)emu_gpio_queue_input(gpio,in->packets[in->head]);
        in->head=(in->head+1)%EMU_HOST_INPUT_CAPACITY; --in->count;
    }
}
