#include "packet_link.h"
#include "radio_io_wire.h"
enum { PREFIX=12, BLOCK=255-PREFIX };
static int sendmsg_jr(struct jr_link *l,unsigned dir,const uint8_t *p,size_t n)
{
    uint8_t part[255];
    jr_put(part,l->generation);jr_put(part+4,l->sequence);
    part[8]=dir;part[10]=n>>8;part[11]=n;
    for(unsigned i=0;n;i++){
        size_t len=n>BLOCK?BLOCK:n;
        part[9]=i;
        for(size_t j=0;j<len;j++)part[PREFIX+j]=p[j];
        if(l->send(l->context,part,PREFIX+len))return -1;
        n-=len;p+=len;
    }
    return 0;
}
static int recvmsg_jr(struct jr_link *l,unsigned dir,size_t *used)
{
    uint8_t part[255];
    size_t n=0,total=0;
    for(unsigned i=0;i<3;i++){
        size_t got=0;
        if(l->receive(l->context,part,sizeof part,&got)||got<=PREFIX||got>sizeof part ||
           jr_get(part)!=l->generation || jr_get(part+4)!=l->sequence ||
           part[8]!=dir || part[9]!=i)return -1;
        size_t size=((size_t)part[10]<<8)|part[11];
        if(!i)total=size;
        if(total!=size||total<JR_HEADER||total>sizeof l->scratch||
           got-PREFIX!=(total-n>BLOCK?BLOCK:total-n))return -1;
        for(size_t j=PREFIX;j<got;j++)l->scratch[n++]=part[j];
        if(n==total){
            if(jr_get(l->scratch)!=0x4a494f31||jr_get(l->scratch+8)!=l->generation)return -1;
            *used=n;return 0;
        }
    }
    return -1;
}
static int begin(struct jr_link *l)
{
    if(!l||!l->send||!l->receive||!l->generation||l->fenced||l->sequence==UINT32_MAX)return -1;
    l->fenced=1;++l->sequence;return 0;
}
int jr_packet_exchange(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,size_t *used)
{
    struct jr_link *l=ctx;
    if(!used)return -1;
    *used=0;
    if(!q||!r||n<JR_HEADER||n>JR_HEADER+JR_CHUNK||begin(l))return -1;
    size_t got=0;
    if(jr_get(q+8)!=l->generation||sendmsg_jr(l,0,q,n)||recvmsg_jr(l,1,&got)||got>cap)return -1;
    for(size_t j=0;j<12;j++)if(q[j]!=l->scratch[j])return -1;
    for(size_t j=0;j<got;j++)r[j]=l->scratch[j];
    *used=got;l->fenced=0;return 0;
}
#ifdef JR_RADIO_SERVER
int jr_packet_serve(struct jr_link *l,struct jr_lease *lease)
{
    uint8_t reply[JR_HEADER+JR_CHUNK];
    size_t n=0,got=0;
    if(!lease||begin(l)||lease->port.generation!=l->generation ||
       recvmsg_jr(l,0,&n)||jr_dispatch(lease,l->scratch,n,reply,sizeof reply,&got)||
       sendmsg_jr(l,1,reply,got))return -1;
    l->fenced=0;return 0;
}
#endif

