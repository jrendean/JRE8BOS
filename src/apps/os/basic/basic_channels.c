#include "basic_channels.h"
void basic_channels_reset(basic* b) {
    basic_runtime* r=(basic_runtime*)b; unsigned char i=BASIC_CHANNELS;
    unsigned char* handle=r->file_handles;
    int* eof=r->values+BASIC_CHANNEL_EOF;
    if(r->output.channel && (b->error || b->request!=BASIC_REQUEST_OUTPUT_CLOSE)) {
        r->output.channel=r->output.printing=0;
    }
    do {
        if(*handle!=OS_INVALID_HANDLE) app_file_close(*handle);
        *handle++=OS_INVALID_HANDLE; *eof++=-1;
    } while(--i);
}
