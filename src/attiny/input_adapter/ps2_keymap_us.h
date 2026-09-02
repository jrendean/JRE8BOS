#ifndef PS2_KEYMAP_US_H
#define PS2_KEYMAP_US_H

unsigned char ps2_keymap_us_translate_set2(unsigned char scan_code,
                                           unsigned char extended,
                                           unsigned char shift,
                                           unsigned char ctrl,
                                           unsigned char caps_lock);
unsigned char ps2_keymap_us_navigation_set2(unsigned char scan_code,
                                             unsigned char extended);

#endif
