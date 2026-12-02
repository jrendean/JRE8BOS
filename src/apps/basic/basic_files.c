#include "basic_runtime.h"
#include "app_common.h"

void basic_files(basic* b,const char* path) {
    os_file_info_t entry;
    unsigned char found,error=BASIC_IO;
    if(((basic_runtime*)b)->graphics) { error=BASIC_UNSUPPORTED; goto done; }
    if(app_dir_open(path)!=FAT_OK) goto done;
    for(;;) {
        if(b->host.cancel && b->host.cancel()) { error=BASIC_BREAK; break; }
        if(app_dir_read(&entry,&found)!=FAT_OK) break;
        if(!found) { error=BASIC_OK; break; }
        os->console_puts(entry.filename);
        if(entry.is_dir) b->host.putc('/');
        b->host.putc('\n');
    }
    app_dir_close();
done:
    b->error=error;
}
