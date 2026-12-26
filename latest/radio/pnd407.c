#include "pnd407.h"
#include "radio_io_wire.h"
/* Input is an existing JIO1 read reply. Buffers must not overlap.
 * Keep a separate last sequence per attachment. No shared mutable state. */
static int valid(const uint8_t *p,size_t n,uint32_t gen){
 return p&&gen&&n>=JR_HEADER&&n<=JR_HEADER+JR_CHUNK&&
    jr_get(p)==0x4a494f31&&p[5]==1&&
    ((p[4]==JR_READ&&(p[6]&0xf0)==0x80&&(p[6]&15))||
     (p[4]==JR_INTERRUPT_IN&&!p[6]&&n<=JR_HEADER+8))&&!p[7]&&jr_get(p+8)==gen&&
    !jr_get(p+12)&&jr_get(p+16)==n-JR_HEADER;
}
int jr_pnd_reply(uint8_t *out,size_t cap,const uint8_t *p,size_t n,uint32_t gen,uint32_t seq){
 if(!out||!seq||!valid(p,n,gen)||cap<16+n)return -1;
 for(unsigned i=0;i<12;i++)out[i]=0;
 out[0]=20;out[4]=JR_PND_TEST_ID&255;out[5]=JR_PND_TEST_ID>>8;
 out[8]=(uint8_t)(n+4);out[9]=(uint8_t)((n+4)>>8);
 jr_put(out+12,seq);
 for(size_t i=0;i<n;i++)out[16+i]=p[i];
 return (int)(n+16);
}
/* ARM queue record has an 8-byte header after native unpacking. */
int jr_pnd_accept(uint8_t *out,size_t cap,const uint8_t *q,size_t len,uint32_t gen,uint32_t *last){
 if(!q||!out||!last||len<12+JR_HEADER||len>JR_PND_MAX-4||
    cap<len-12||*last==UINT32_MAX||
    (q[0]+256u*q[1])!=JR_PND_TEST_ID||q[6]||q[7]||
    q[4]+256u*q[5]!=len-8||jr_get(q+8)!=*last+1||
    !valid(q+12,len-12,gen))return -1;
 for(size_t i=12;i<len;i++)out[i-12]=q[i];
 ++*last;
 return (int)(len-12);
}

/* Queue record for the 4.07 device sender. It adds the type-20 envelope. */
int jr_pnd_request(uint8_t *q,size_t cap,const uint8_t *data,size_t n,
                   uint32_t gen,uint32_t seq){
 if(!q||!data||!gen||!seq||!n||n>JR_CHUNK||cap<n+32)return -1;
 for(unsigned i=0;i<32;i++)q[i]=0;
 q[0]=JR_PND_TEST_ID&255;q[1]=JR_PND_TEST_ID>>8;
 q[4]=(uint8_t)(n+24);q[5]=(uint8_t)((n+24)>>8);
 jr_put(q+8,seq);jr_put(q+12,0x4a494f31);
 q[16]=JR_WRITE;q[17]=1;q[18]=2;
 jr_put(q+20,gen);jr_put(q+28,(uint32_t)n);
 for(size_t i=0;i<n;i++)q[32+i]=data[i];
 return (int)n+32;
}

