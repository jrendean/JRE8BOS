#include "basic_overlay.h"
void basic_guest_init(basic*,const basic_host*);
const basic_overlay_api app_overlay_api={basic_guest_init,basic_submit,basic_load,basic_report,basic_resume};
