/* Shell-only completion. Scan names once and retain just their common prefix.
 * Nothing is printed or executed here. SYSTEM owns echo and cursor movement. */
#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_path.h"

static char directory[OS_PATH_MAX];
static char common[FAT_MAX_FILENAME+1];
static os_file_info_t info;
static char prefix[FAT_MAX_FILENAME];
static unsigned char matches;

static char upper(char c) {
    return c>='a' && c<='z' ? (char)(c-'a'+'A') : c;
}

static unsigned char starts_with(const char* name,const char* part) {
    while(*part) {
        if(upper(*name++)!=upper(*part++)) return 0;
    }
    return 1;
}

static void consider(const char* name) {
    unsigned char i=0;
    if(!starts_with(name,prefix)) return;
    if(!matches) {
        app_strcopy(common,name,sizeof common);
        matches=1;
        return;
    }
    while(common[i] && upper(common[i])==upper(name[i])) ++i;
    if(common[i] || name[i]) matches=2;
    common[i]=0;
}

/* All lookup directories share one OS iterator. A read error invalidates
 * the entire result, since a later entry might have made it ambiguous. */
static unsigned char scan(const char* path,unsigned char command,unsigned char folders) {
    unsigned char found,i;
    fat_status_t status=app_dir_open(path);
    if(status!=FAT_OK) return status==FAT_ERR_NOTFOUND;
    for(;;) {
        status=app_dir_read(&info,&found);
        if(status!=FAT_OK || !found) break;
        if(info.filename[0]=='.' || (info.attributes & (FAT_ATTR_VOLUME|FAT_ATTR_HIDDEN))) continue;
        i=(unsigned char)app_strlen(info.filename);
        if(info.is_dir) {
            if(!folders || i>=sizeof info.filename-1) continue;
            info.filename[i++]='/';
            info.filename[i]=0;
        } else if(command) {
            if(i<=4) continue;
            i-=4;
            if(app_strcmp(info.filename+i,".COM")) continue;
            info.filename[i]=0;
            if(!app_strcmp(info.filename,"TAB")) continue;
        }
        consider(info.filename);
    }
    app_dir_close();
    return status==FAT_OK;
}

static unsigned char complete(char* line,unsigned char cursor) {
    static const char* const words[]={"CD","MEDIA","STATUS","LS","CAT","RM"};
    static const char* const search[]={"/OS","/DIAG","/UTILS"};
    char* token=line;
    char* first;
    char* part;
    char* end=line+cursor;
    unsigned char i,command,search_path,extra;
    unsigned int length=app_strlen(line);
    if(cursor>length || (*end && *end!=' ' && *end!='\t')) return 0;
    while(*token==' ' || *token=='\t') ++token;
    if(token>=end) return 0;
    first=token;
    part=token;
    for(;part<end;++part) if(*part==' ' || *part=='\t') token=part+1;
    command=(unsigned char)(token==first);
    if(token==end || !app_path_is_current_drive(token)) return 0;
    token=(char*)app_path_strip_current_drive(token);
    part=token;
    for(first=token;first<end;++first) {
        if(*first=='/' || *first=='\\') part=first+1;
        else if(*first=='*' || *first=='?' || *first==':') return 0;
    }
    if(part==end || part-token>=OS_PATH_MAX || end-part>=sizeof prefix) return 0;
    app_strcopy(prefix,part,(unsigned int)(end-part)+1);
    matches=0;
    search_path=(unsigned char)(command && part==token);
    if(search_path) {
        for(i=0;i<sizeof words/sizeof words[0];++i) consider(words[i]);
    }
    for(i=0;token+i<part;++i) directory[i]=token[i];
    directory[i]=0;
    if(!scan(directory,command,1)) return 0;
    if(search_path) {
        for(i=0;i<sizeof search/sizeof search[0];++i) {
            if(!scan(search[i],1,0)) return 0;
        }
    }
    if(!matches) return 0;
    i=(unsigned char)app_strlen(common);
    extra=(unsigned char)(i-(end-part));
    if(matches==1 && !*end && common[i-1]!='/' && length+extra+1<TRANSIENT_CMDLINE_MAX) {
        /* Append a separator only at the physical end of the line. */
        common[i]=' ';
        ++extra;
    }
    if(!extra || length+extra>=TRANSIENT_CMDLINE_MAX) return 0;
    for(i=(unsigned char)length;;--i) {
        line[i+extra]=line[i];
        if(i==cursor) break;
    }
    for(i=0;i<extra;++i) end[i]=common[(end-part)+i];
    return cursor+extra;
}

void transient_main(void) {
    unsigned char cursor=shell_tab_cursor;
    if(transient_cache->valid) { app_exit_success(); return; }
    app_exit(complete(transient_command_line,cursor));
}
