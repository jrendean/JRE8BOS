#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "jre8emu/file.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif
bool emu_file_same(FILE *source,const char *destination)
{
#ifdef _WIN32
    BY_HANDLE_FILE_INFORMATION a={0},b={0}; bool same;
    HANDLE other=CreateFileA(destination,0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    if(other==INVALID_HANDLE_VALUE) return GetLastError()!=ERROR_FILE_NOT_FOUND && GetLastError()!=ERROR_PATH_NOT_FOUND;
    same=!GetFileInformationByHandle((HANDLE)_get_osfhandle(_fileno(source)),&a) || !GetFileInformationByHandle(other,&b);
    if(!same) same=a.dwVolumeSerialNumber==b.dwVolumeSerialNumber && a.nFileIndexHigh==b.nFileIndexHigh && a.nFileIndexLow==b.nFileIndexLow;
    CloseHandle(other); return same;
#else
    struct stat a,b;
    if(fstat(fileno(source),&a)) return true;
    if(stat(destination,&b)) return errno!=ENOENT;
    return a.st_dev==b.st_dev && a.st_ino==b.st_ino;
#endif
}
emu_result emu_file_begin(const char *destination,FILE **file,char **temporary)
{
    unsigned attempt; size_t length=strlen(destination);
    *file=NULL; *temporary=NULL;
    if(!length || length>4096) return EMU_INVALID;
    *temporary=malloc(length+32); if(!*temporary) return EMU_IO_ERROR;
    for(attempt=0;attempt<1000;++attempt) {
        snprintf(*temporary,length+32,"%s.jre-tmp-%u",destination,attempt);
        *file=fopen(*temporary,"wbx");
        if(*file) return EMU_OK;
        if(errno!=EEXIST) break;
    }
    free(*temporary); *temporary=NULL; return EMU_IO_ERROR;
}
emu_result emu_file_finish(FILE *file,char *temporary,const char *destination,bool success)
{
    bool ok=success && !ferror(file);
    if(ok && fflush(file)) ok=false;
#ifdef _WIN32
    if(ok && _commit(_fileno(file))) ok=false;
#else
    if(ok && fsync(fileno(file))) ok=false;
#endif
    if(fclose(file)) ok=false;
    if(ok) {
#ifdef _WIN32
        ok=MoveFileExA(temporary,destination,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        ok=rename(temporary,destination)==0;
#endif
    }
    if(!ok) remove(temporary);
    free(temporary); return ok?EMU_OK:EMU_IO_ERROR;
}
