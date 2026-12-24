#include "app_editor.h"
#include "app_common.h"
#include <string.h>
static unsigned char input_buffer[512];
typedef char absolute_read_name_fits[(sizeof input_buffer>OS_PATH_MAX)?1:-1];
unsigned char app_editor_load(app_editor_state* v) {
    unsigned char handle,previous_cr=0,c,staged=0;
    unsigned int got,i;fat_status_t status;
    if(!v->path[0]) return 1;
    /* OS read services accept user paths, while buffer names are canonical.
     * Borrow the read buffer until open completes; preserve the full 31-byte
     * canonical limit without adding another persistent path allocation. */
    input_buffer[0]='/';strcpy((char*)input_buffer+1,v->path);
    status=app_file_open_read((char*)input_buffer,&handle);
    if(status==FAT_ERR_NOTFOUND) {strcpy(v->message,"New file");return 1;}
    if(status!=FAT_OK) return 0;
    do {
        status=app_file_read(handle,input_buffer,sizeof input_buffer,&got);if(status!=FAT_OK) break;
        for(i=0;i<got;++i) {
            c=input_buffer[i];if(c=='\n' && previous_cr){previous_cr=0;continue;}
            previous_cr=(unsigned char)(c=='\r');if(c=='\r') c='\n';
            if(c!='\n' && c!='\t' && (c<32 || c>126)){status=FAT_ERR_FORMAT;break;}
            if(app_text_length(&v->text)+staged==v->text.capacity){status=FAT_ERR_FORMAT;break;}
            v->text.scratch[staged++]=c;
            if(staged==APP_TEXT_CHUNK) {if(!app_text_insert_scratch(&v->text,staged)){status=FAT_ERR_READ;break;}staged=0;}
        }
        if(status!=FAT_OK || (v->checkpoint && v->checkpoint(v))){status=FAT_ERR_READ;break;}
    }while(got);
    if(status==FAT_OK && staged && !app_text_insert_scratch(&v->text,staged)) status=FAT_ERR_READ;
    app_file_close(handle);v->text.cache_size=0;return (unsigned char)(status==FAT_OK);
}
