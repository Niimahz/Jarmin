#include "ep0_descriptor.h"
#include <assert.h>
int main(void)
{
    uint8_t device[18]={18,1};
    uint8_t config[16]={9,2,16,0,0,1,0,0x80,10,7,0x24};
    struct jr_descriptor entries[]={{device,18,0,0},{config,16,0,0}};
    struct jr_descriptor_set set={entries,2};
    struct jr_descriptor_reply reply;
    uint8_t q[]={0x80,6,0,1,0,0,8,0};
    assert(jr_ep0_descriptor(&set,q,8,&reply)==1 && reply.length==8);
    q[3]=2;q[6]=64;
    assert(jr_ep0_descriptor(&set,q,8,&reply)==1 && reply.length==16 && reply.trailing_zlp);
    q[6]=16;
    assert(jr_ep0_descriptor(&set,q,8,&reply)==1 && !reply.trailing_zlp);
    config[9]=0;
    assert(jr_ep0_descriptor(&set,q,8,&reply)==-1 && !reply.bytes);
    q[0]=0x21;
    assert(jr_ep0_descriptor(&set,q,8,&reply)==0);
}

