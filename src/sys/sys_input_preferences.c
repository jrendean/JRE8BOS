#include "os.h"
#include "sys_input.h"
#include "sys_util.h"

#if defined(_6502) && defined(JRE8BOS_SYSTEM)
#pragma static-locals(on)
#endif
static unsigned char dirty;

void sys_input_preferences_invalidate(void) {dirty=1;}

void sys_input_preferences_reload(void) {
    unsigned char handle,i;unsigned int n;char data[9];fat_status_t status;
    if(!dirty) return;
    dirty=0;sys_input_set_wheel_inverted(0);
    /* Nonreentrant shell-boundary work: 6502 uses small resident static locals
     * to keep code within the kernel region, not a global compiler/ABI change.
     * Read with ordinary resident file services.
     * Mutators invalidate this cache; polling input never touches the card. */
    if(os->file_open_read("/OS/WHEEL.CFG",&handle)!=FAT_OK) return;
    status=os->file_read(handle,(unsigned char*)data,sizeof data,&n);
    os->file_close(handle);
    /* file_read bounds n by the requested nine bytes. Keep the bounded text
     * cursor byte-sized on both targets and reject a truncated long file. */
    i=(unsigned char)n;
    if(status!=FAT_OK || i==sizeof data) return;
    while(i && (data[i-1]=='\r' || data[i-1]=='\n')) --i;
    if(i!=6) return;
    for(i=0;i<6;++i) if(sys_ascii_upper_char(data[i])!="INVERT"[i]) return;
    sys_input_set_wheel_inverted(1);
}
