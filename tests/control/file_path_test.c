#include "app_file_path.h"
#include "app_common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef FILE_PATH_Z80_TEST
volatile unsigned int file_path_failure;
volatile unsigned char file_path_finished;
void file_path_stop(void) { for(;;) {} }
#undef assert
#define assert(e) do { if(!(e)) { file_path_failure=__LINE__;file_path_stop(); } } while(0)
#endif
static const char* canonical;
/* Lexical normalization has its own independent fixtures. Here its published
 * result is controlled, so these tests isolate exact-file splitting policy. */
static unsigned char normalize(const char* in,char* out,unsigned int max) {
    (void)in;assert(max==OS_PATH_MAX);
    if(!canonical) return 0;
    strcpy(out,canonical);return 1;
}
static unsigned char wildcard(const char* s) { return strchr(s,'*')!=0 || strchr(s,'?')!=0; }
static const char* strip(const char* s) { return s[0] && s[1]==':'?s+2:s; }
static unsigned int length(const char* s) { return (unsigned int)strlen(s); }
static void copy(char* out,const char* in,unsigned int max) { assert(strlen(in)<max);strcpy(out,in); }
static void run(void) {
    char dir[32],leaf[13];
    os->path_normalize=normalize;os->path_strip_current_drive=strip;
    os->has_wildcard=wildcard;os->strlen=length;os->strcopy=copy;
    canonical="FILE.TXT";
    assert(app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
    assert(!dir[0]);assert(!strcmp(leaf,"FILE.TXT"));
    canonical="FILE.TXT";
    assert(app_file_path_split("A:/FILE.TXT",dir,sizeof dir,leaf,sizeof leaf));
    assert(!strcmp(dir,"/"));assert(!strcmp(leaf,"FILE.TXT"));
    assert(!app_file_path_split("/FILE.TXT",dir,1,leaf,sizeof leaf));
    canonical="SUB/FILE.TXT";
    assert(app_file_path_split("\\SUB\\FILE.TXT",dir,sizeof dir,leaf,sizeof leaf));
    assert(!strcmp(dir,"/SUB"));assert(!strcmp(leaf,"FILE.TXT"));
    canonical="SUB\\FILE.TXT";
    assert(app_file_path_split("unused",dir,4,leaf,9));
    assert(!strcmp(dir,"SUB"));assert(!strcmp(leaf,"FILE.TXT"));
    assert(!app_file_path_split("unused",dir,3,leaf,sizeof leaf));
    assert(!app_file_path_split("unused",dir,sizeof dir,leaf,8));
    canonical="LONGFILENAME.TXT";assert(!app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
    canonical="*.TXT";assert(!app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
    canonical="SUB/";assert(!app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
    canonical="";assert(!app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
    canonical=0;assert(!app_file_path_split("unused",dir,sizeof dir,leaf,sizeof leaf));
}
#ifdef FILE_PATH_Z80_TEST
void system_main(void) { run();file_path_finished=1;file_path_stop(); }
#else
int main(void) { run();puts("PASS: exact file paths, root preservation, wildcards and output bounds");return 0; }
#endif
