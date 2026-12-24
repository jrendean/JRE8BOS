#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../src/apps/os/basic/basic_channels.h"
static os_vector_table_t test_os;
#undef os
#define os (&test_os)
#include "../../src/apps/common/app_text_read.c"
#include "../../src/apps/os/basic/basic_channels.c"

static const unsigned char* source;
static unsigned int source_size,at,reads,fail_read,checks,cancel_at;
static unsigned char chunk=64,closes,owned[4];
static app_text_reader reader;
static basic_runtime runtime;
static unsigned char result[258],data[300];
static unsigned int length;
static fat_status_t read_mock(unsigned char handle,unsigned char* dst,unsigned int limit,unsigned int* got) {
    unsigned int n;
    assert(handle==1 && limit==64); ++reads;
    if(reads==fail_read) return FAT_ERR_READ;
    n=source_size-at; if(n>chunk) n=chunk;
    memcpy(dst,source+at,n); at+=n; *got=n; return FAT_OK;
}
static void close_mock(unsigned char handle) { assert(handle<4 && owned[handle]); owned[handle]=0; ++closes; }
static unsigned char cancel_mock(void) { return (unsigned char)(++checks==cancel_at); }
static void reset(const unsigned char* text,unsigned int bytes) {
    source=text; source_size=bytes; at=reads=fail_read=checks=cancel_at=0;
    memset(&reader,0,sizeof reader); memset(result,0x5A,sizeof result); length=999;
}
static void record(const char* expected) {
    unsigned int n=(unsigned int)strlen(expected);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,cancel_mock)==APP_TEXT_OK);
    assert(length==n && !memcmp(result+1,expected,n));
    assert(result[0]==0x5A && result[256]==0x5A && result[257]==0x5A);
}
int main(void) {
    unsigned int i; unsigned char sizes[4]={1,2,7,64};
    test_os.file_read=read_mock; test_os.file_close=close_mock;
    for(i=0;i<4;++i) {
        chunk=sizes[i]; reset((const unsigned char*)"a\r\n\rB\nC",7);
        record("a"); record(""); record("B"); record("C");
        assert(reader.eof && app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_EOF);
    }
    chunk=64; reset((const unsigned char*)"",0);
    assert(app_text_peek(1,&reader,0)==-APP_TEXT_EOF && reads==1);
    assert(app_text_peek(1,&reader,0)==-APP_TEXT_EOF && reads==1);
    reset((const unsigned char*)"\n",1); record(""); assert(reader.eof);
    memset(data,'x',63); memcpy(data+63,"\r\nZ",3); reset(data,66);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_OK && length==63);
    assert(!reader.eof); record("Z"); assert(reader.eof);
    memset(data,'y',256); data[255]='\n'; reset(data,256);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_OK && length==255 && reader.eof);
    reset(data,255);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_OK && length==255 && reader.eof);
    memset(data,'z',256); reset(data,256);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_LONG && !length);
    assert(result[0]==0x5A && result[256]==0x5A && result[257]==0x5A);
    data[0]=0; data[1]=128; data[2]=255; data[3]='\n'; reset(data,4);
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_OK && length==3);
    assert(result[1]==0 && result[2]==128 && result[3]==255);
    reset(data,4); fail_read=1;
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_IO && !length);
    reset((const unsigned char*)"hello\n",6); fail_read=2;
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_IO && !length);
    memset(data,'k',200); reset(data,200); fail_read=2;
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,0)==APP_TEXT_IO && !length);
    reset(data,200); cancel_at=1;
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,cancel_mock)==APP_TEXT_BREAK && !reads);
    reset(data,200); cancel_at=2;
    assert(app_text_read_line(1,&reader,(char*)result+1,255,&length,cancel_mock)==APP_TEXT_BREAK && reads==1);
    reset(data,200); reader.count=65; assert(app_text_peek(1,&reader,0)==-APP_TEXT_IO && !reads);
    reset(data,200); reader.position=1; assert(app_text_peek(1,&reader,0)==-APP_TEXT_IO && !reads);
    reset(data,200); reader.eof=2; assert(app_text_peek(1,&reader,0)==-APP_TEXT_IO && !reads);
    memset(&runtime,0,sizeof runtime); runtime.values[0]=123; runtime.values[12]=-99;
    runtime.file_handles[0]=0; runtime.file_handles[1]=1; owned[0]=owned[1]=1;
    basic_channels_reset(&runtime.interpreter);
    assert(closes==2 && runtime.file_handles[0]==OS_INVALID_HANDLE && runtime.file_handles[1]==OS_INVALID_HANDLE);
    assert(runtime.values[13]==-1 && runtime.values[14]==-1 && runtime.values[0]==123 && runtime.values[12]==-99);
    basic_channels_reset(&runtime.interpreter); assert(closes==2);
    puts("PASS: shared text records, boundaries, EOF, faults, cancellation and channel cleanup"); return 0;
}
