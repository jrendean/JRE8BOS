#include "app_file_path.h"
#include "app_path.h"

unsigned char app_file_path_split(const char* path,char* directory,unsigned int directory_max,
                                  char* filename,unsigned int filename_max) {
    char normalized[OS_PATH_MAX];
    const char* scan;
    const char* separator=0;
    const char* leaf;
    unsigned int prefix=0;
    unsigned char absolute;
    if(!directory_max || !filename_max) return 0;
    directory[0]=filename[0]=0;
    /* The lexical OS normalizer removes separators at the root. Remember the
     * caller's root policy before normalization, rather than inferring it from
     * a normalized string that no longer carries that information. */
    scan=app_path_strip_current_drive(path);
    absolute=(unsigned char)(scan[0]=='/' || scan[0]=='\\');
    if(!app_path_normalize(path,normalized,sizeof normalized)) return 0;
    for(scan=normalized;*scan;++scan) if(*scan=='/' || *scan=='\\') separator=scan;
    leaf=separator?separator+1:normalized;
    if(!*leaf || app_has_wildcard(leaf) || app_strlen(leaf)>=filename_max) return 0;
    if(separator) prefix=(unsigned int)(separator-normalized);
    if(prefix+absolute>=directory_max) return 0;
    if(absolute) *directory++='/';
    for(scan=normalized;prefix;--prefix) *directory++=*scan++;
    *directory=0;
    app_strcopy(filename,leaf,filename_max);
    return 1;
}
