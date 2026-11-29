#include "basic_string.h"
#include <string.h>
#ifndef JRE8BOS_APP
basic_string_mail basic_string_message;
#endif
void basic_string_stage(basic* b,const basic_string_target* t,unsigned int length,
                        unsigned int start,unsigned int count,unsigned char mid) {
    basic_string_message.target=*t; basic_string_message.length=length;
    basic_string_message.start=start; basic_string_message.count=count;
    basic_string_message.mid=mid;
#ifndef JRE8BOS_APP
    memcpy(basic_string_message.value,basic_string_buffer,length);
#endif
    b->request=BASIC_REQUEST_COMMIT;
}
