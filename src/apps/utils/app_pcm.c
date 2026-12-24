#include "app_pcm.h"
#include "app_platform_vera.h"
static unsigned char saved,owned;
unsigned char app_pcm_begin(unsigned char volume) {
    if(owned || volume>15 || app_platform_vera_read_reg(0x1C)) return 0;
    saved=app_platform_vera_read_reg(0x1B)&63;
    app_platform_vera_write_reg(0x1B,(unsigned char)(128|((APP_PCM_CHANNELS-1)<<4)|volume));owned=1;return 1;
}
void app_pcm_rate(unsigned char rate) {if(owned) app_platform_vera_write_reg(0x1C,rate<=128?rate:0);}
unsigned char app_pcm_volume(unsigned char volume) {
    if(!owned || volume>15) return 0;
    app_platform_vera_write_reg(0x1B,(unsigned char)(((APP_PCM_CHANNELS-1)<<4)|volume));return 1;
}
unsigned char app_pcm_low(void) {return app_platform_vera_read_reg(7)&8;}
unsigned char app_pcm_empty(void) {return app_platform_vera_read_reg(0x1B)&64;}
void app_pcm_stop(void) {
    if(owned) {
        app_platform_vera_write_reg(0x1C,0);
        app_platform_vera_write_reg(0x1B,(unsigned char)(128|saved));owned=0;
    }
}
