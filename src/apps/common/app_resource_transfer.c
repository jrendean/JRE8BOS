#include "app_resource.h"
#include <string.h>
/* Native link/map gates place this private workspace below the bank window.
 * Resident writes require nonbanked sources on both CPUs, including 6502. */
#ifdef _6502
#pragma data-name(push,"BANKDATA")

#endif
unsigned char app_resource_workspace[APP_RESOURCE_WORKSPACE_BYTES]={1};
#ifdef _6502
#pragma data-name(pop)

#endif
static unsigned char transfer(unsigned char object,unsigned int offset,
    unsigned char* data,unsigned int length,unsigned char writing) {
    unsigned int n,done;unsigned char status;
    if(!data && length) return 0;
    if(!length) return 1;
    if((unsigned int)data<0x4000 && length<=0x4000-(unsigned int)data) {
        if(writing) status=app_mem_bank_object_write(object,offset,data,length,&done);
        else status=app_mem_bank_object_read(object,offset,data,length,&done);
        return (unsigned char)(status==MEMORY_BANK_OK && done==length);
    }
    if((unsigned int)app_resource_workspace<0x2D00 ||
       (unsigned int)app_resource_workspace>0x4000-sizeof app_resource_workspace) return 0;
    while(length) {
        n=length>sizeof app_resource_workspace?sizeof app_resource_workspace:length;
        if(writing) {
            memcpy(app_resource_workspace,data,n);
            status=app_mem_bank_object_write(object,offset,app_resource_workspace,n,&done);
        } else status=app_mem_bank_object_read(object,offset,app_resource_workspace,n,&done);
        if(status!=MEMORY_BANK_OK || done!=n) return 0;
        if(!writing) memcpy(data,app_resource_workspace,n);
        data+=n;offset+=n;length-=n;
    }
    return 1;
}
unsigned char app_resource_read(unsigned char object,unsigned int offset,unsigned char* data,unsigned int length) {
    return transfer(object,offset,data,length,0);
}
unsigned char app_resource_write(unsigned char object,unsigned int offset,const unsigned char* data,unsigned int length) {
    return transfer(object,offset,(unsigned char*)data,length,1);
}
