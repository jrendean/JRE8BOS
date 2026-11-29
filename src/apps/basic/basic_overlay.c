#include "basic_overlay.h"
void basic_guest_init(basic*,const basic_host*);
unsigned char basic_guest_resume(basic*);
unsigned char basic_guest_submit(basic*,const char*);
const basic_overlay_api app_overlay_api={{app_overlay_store},basic_guest_init,basic_guest_submit,basic_load,basic_guest_resume};
