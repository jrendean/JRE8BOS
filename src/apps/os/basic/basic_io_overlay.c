#include "basic_io.h"
#include "basic_string.h"
#if !defined(BASIC_STRING_MODULE) && !defined(BASIC_MEMORY_MODULE)
#include "platform.h"
static unsigned char led(unsigned int index,unsigned int on) {
    platform_led_set((unsigned char)index,(unsigned char)on); return 1;
}
#endif
static void execute(basic* b) {
#ifdef BASIC_STRING_MODULE
#ifdef BASIC_EXT_MODULE
    if(basic_clock_needed(b,b->request)) return;
#else
    if((b->request!=BASIC_REQUEST_PRINT || basic_string_message.mid!=BASIC_STRING_DISPLAY_READY) &&
       basic_clock_needed(b,b->request)) return;
#endif
#endif
    b->host.read=basic_store_read;
#ifndef BASIC_STRING_MODULE
    b->host.write=basic_store_write;
#ifndef BASIC_IO_MODULE
    b->host.create=basic_store_create; b->host.release=basic_store_release;
#endif
#endif
#ifdef BASIC_EXT_MODULE
    b->request=0;
    basic_input_cache_reset(b->cursor);
    basic_prepare(b);
#elif defined(BASIC_MEMORY_MODULE)
    basic_memory_execute(b);
#elif defined(BASIC_STRING_MODULE)
    basic_string_execute(b);
#else
    if(b->request==BASIC_REQUEST_LED) { platform_led_init(); b->host.led=led; }
    basic_io_execute(b,basic_store_read);
#endif
}
const basic_io_api app_overlay_api={{app_overlay_store},execute};
