#include "app_common.h"
#include "app_path.h"
#include "app_file_picker.h"
#include <string.h>
/* One page in filesystem order, not an unbounded directory allocation. A scan
 * is reopened and closed for each page, so no OS iterator is held during UI
 * input or after return. The synthetic parent is the first eligible entry. */
#ifdef APP_PICKER_FLAT_WORK
#include "app_overlay.h"
/* EDIT's model runs below $2600 while its UI owns the overlay window. Directory
 * scans/entry resolution do not nest with rendering. Keep temporary path/info
 * work above the UI's $4000..$414F render spans; the page itself stays resident.
 * FPICK/MODPLAY retain their original allocated workspace. */
typedef struct {os_file_info_t info;char absolute[OS_PATH_MAX],joined[OS_PATH_MAX];} picker_work;
typedef char picker_work_fits[(sizeof(picker_work)<=APP_OVERLAY_SCRATCH_BYTES-336)?1:-1];
#define work (*(picker_work*)(APP_OVERLAY_SCRATCH+336))
#define info work.info
#define absolute work.absolute
#define joined work.joined
#else
static os_file_info_t info;
static char absolute[OS_PATH_MAX],joined[OS_PATH_MAX];
#endif
static unsigned char rooted(const char* path,char* out) {
    if(strlen(path)+1>=OS_PATH_MAX) return 0;
    out[0]='/';strcpy(out+1,path);return 1;
}
unsigned char app_picker_start(app_picker_model* m,const char* start,const char* pattern) {
    memset(m,0,sizeof *m);
    if(strlen(pattern)>=sizeof m->pattern ||
       !app_path_resolve(start,m->directory,sizeof m->directory,1)) return 0;
    strcpy(m->pattern,pattern);return app_picker_page(m);
}
unsigned char app_picker_page(app_picker_model* m) {
    unsigned int seen=0;unsigned char found;
    m->count=m->more=m->selected=0;m->error=FAT_OK;
    if(!rooted(m->directory,absolute)) {m->error=FAT_ERR_FORMAT;return 0;}
    m->error=app_dir_open(absolute);
    if(m->error!=FAT_OK) return 0;
    if(m->directory[0]) {
        if(!m->offset) {strcpy(m->entries[0].name,"..");m->entries[0].directory=1;m->count=1;}
        seen=1;
    }
    for(;;) {
        m->error=app_dir_read(&info,&found);
        if(m->error!=FAT_OK || !found) break;
        if(info.filename[0]=='.' || (info.attributes&14) ||
           (!info.is_dir && !m->all && m->pattern[0] && !app_wildcard_match(m->pattern,info.filename))) continue;
        if(seen==65535U) {m->error=FAT_ERR_FORMAT;break;}
        if(seen++<m->offset) continue;
        if(m->count==APP_PICKER_ROWS) {m->more=1;break;}
        strcpy(m->entries[m->count].name,info.filename);
        m->entries[m->count++].directory=info.is_dir;
    }
    app_dir_close();
    if(m->error!=FAT_OK) {m->count=m->more=0;return 0;}
    return 1;
}
unsigned char app_picker_parent(app_picker_model* m) {
    char* p;
    p=strrchr(m->directory,'/');
    if(p) *p=0;else m->directory[0]=0;
    m->offset=0;return app_picker_page(m);
}
unsigned char app_picker_enter(app_picker_model* m,char* output) {
    const app_picker_entry* e;
    if(!m->count || m->selected>=m->count) return 0;
    e=&m->entries[m->selected];
    if(!strcmp(e->name,"..")) {app_picker_parent(m);return 1;}
    if(!app_path_join(joined,sizeof joined,m->directory,e->name) || !rooted(joined,absolute)) {
        m->error=FAT_ERR_FORMAT;return 0;
    }
    if(e->directory) {strcpy(m->directory,joined);m->offset=0;app_picker_page(m);return 1;}
    strcpy(output,absolute);return 2;
}
