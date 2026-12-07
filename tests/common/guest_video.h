#ifndef GUEST_VIDEO_H
#define GUEST_VIDEO_H
#include "jre8emu/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Shared host-only BMP exporter. The caller supplies its CHECK assertion. */
static void guest_frame_le32(uint8_t* p,uint32_t value) {
    p[0]=(uint8_t)value; p[1]=(uint8_t)(value>>8); p[2]=(uint8_t)(value>>16); p[3]=(uint8_t)(value>>24);
}
static void guest_frame(const emu_vera* vera,const char* path) {
    uint32_t* pixels=malloc(640*480*sizeof *pixels); uint8_t header[54]={0}; unsigned int i; FILE* file;
    CHECK(pixels); emu_vera_render(vera,pixels); file=fopen(path,"wb"); CHECK(file);
    memcpy(header,"BM",2); guest_frame_le32(header+2,54+640*480*4); guest_frame_le32(header+10,54); guest_frame_le32(header+14,40);
    guest_frame_le32(header+18,640); guest_frame_le32(header+22,(uint32_t)-480); header[26]=1; header[28]=32;
    CHECK(fwrite(header,1,sizeof header,file)==sizeof header);
    for(i=0;i<640*480;++i) { uint8_t bytes[4]; guest_frame_le32(bytes,pixels[i]); CHECK(fwrite(bytes,1,4,file)==4); }
    CHECK(fclose(file)==0); free(pixels);
}
#endif
