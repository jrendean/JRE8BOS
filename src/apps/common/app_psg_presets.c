#include "app_psg_presets.h"
static const app_psg_step presets[3][APP_PSG_PRESET_STEPS]={
    {{1181,12,24,63,0xC0},{2362,12,24,63,0xC0}},
    {{2048,8,24,0xC0,0xC0},{1024,4,12,0xC0,0xC0}},
    {{1181,24,24,63,0x40},{1772,24,24,63,0x80}}
};
const app_psg_step* app_psg_preset(unsigned char id) {
    return id>=1 && id<=3?presets[id-1]:0;
}
