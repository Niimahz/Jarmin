#include "pnd_session.h"
#include "radio_io_wire.h"
#include "oem_irq.h"
enum { IRQ_IN=6, WAITING=1, READY=2, CLOSED=3, PHONE_OUT=4, PND_OUT=5, PND_ACKED=7 };
static int stop(struct jr_pnd_session *s){
 if(s)s->state=CLOSED;
 return -1;
}
void jr_pnd_stop(struct jr_pnd_session *s){(void)stop(s);}
static int owned(const struct jr_irq_owner *o,uint32_t gen,uint32_t epoch){
 /* Conservative: reject any hub, including unknown topology (all bits set).
  * The two stock hub templates share the same buffer field. */
 return o&&epoch&&o->epoch==epoch&&o->generation==gen&&o->exclusive==1&&
        o->pipe==7&&o->device==1&&!o->hub_mask;
}
int jr_pnd_begin(struct jr_pnd_session *s,uint32_t gen,const struct jr_irq_owner *o,const uint16_t *rows,
                 size_t count,uint8_t *out,size_t cap){
 /* PND OUT, interrupt IN, bulk IN, then phone IN, OUT and IRQ. No other pipes
  * allowed by this profile. Match exact tuples, not just pipe numbers. */
 static const uint16_t tested[]={
  4,0x4311,0x1c28,0x2200, 6,0x8382,4,0x2040,
  3,0x4383,0x1c28,0x2200, 2,0x4781,0x3c08,0x1200, 1,0x4312,0x3c08,0x1200,
  7,0x8083,5};
 if(!s||s->consumed||s->epoch||!o||!owned(o,gen,o->epoch)||s->state||s->sequence||s->generation||!gen||!rows||count!=24||s->irq_packet||s->tx||s->pending||!out||cap<12)
  return stop(s);
 for(unsigned i=0;i<23;i++)if(rows[i]!=tested[i])return stop(s);
 if(rows[23]!=0x1004&&rows[23]!=0x1008)return stop(s);
 if(jr_pnd_manager(o,rows[23]&2047,1))return stop(s);
 s->epoch=o->epoch;
 s->irq_packet=rows[23]&2047;
 for(unsigned i=0;i<12;i++)out[i]=0;
 out[4]=5;s->generation=gen;s->state=WAITING;return 12;
}
int jr_pnd_confirm(struct jr_pnd_session *s,uint32_t gen,const uint8_t *p,size_t n){
 if(!s||s->state!=WAITING||s->generation!=gen||!p||n!=16)return stop(s);
 for(unsigned i=0;i<12;i++)if(p[i]!=(i==4?6:i==8?4:0))return stop(s);
 /* Last four bytes are opaque device data. */
 s->state=READY;return 0;
}
int jr_pnd_forward(struct jr_pnd_session *s,uint32_t gen,uint8_t *out,size_t cap,
                   const uint8_t *msg,size_t n){
 if(!s||s->state!=READY||gen!=s->generation||s->sequence==UINT32_MAX||
    !msg||n<JR_HEADER||msg[4]!=JR_READ||msg[6]!=0x81)return stop(s);
 if(s->sequence-s->consumed>=JR_RX_DEPTH)return 0;
 int k=jr_pnd_reply(out,cap,msg,n,gen,s->sequence+1);
 if(k<0)return stop(s);
 s->sequence++;s->pending=(uint32_t)k;s->state=PND_OUT;return k;
}

int jr_pnd_take_write(struct jr_pnd_session *s,uint32_t gen,uint8_t *dst,size_t cap,
                       const uint8_t *w,size_t len){
 /* A receipt consumes no phone write and cannot advance the TX sequence. */
 if(s&&w&&len==36&&w[20]==JR_RX_ACK&&gen!=s->generation)return -1;
 if(s&&w&&len==36&&w[20]==JR_RX_ACK)
  return jr_pnd_credit(s,w,len)<0?-1:0;
 if(!s||s->state!=READY||gen!=s->generation||s->tx==UINT32_MAX||
    !w||!dst||len<=36||len>36+JR_CHUNK||len-36>cap)return stop(s);
 if(w[0]!=20||w[1]||w[2]||w[3]||w[4]+256u*w[5]!=JR_PND_TEST_ID||
    w[6]||w[7]||w[8]+256u*w[9]!=len-12||w[10]||w[11]||
    jr_get(w+12)!=s->tx+1||jr_get(w+16)!=0x4a494f31||
    w[20]!=JR_WRITE||w[21]!=1||w[22]!=2||w[23]||
    jr_get(w+24)!=gen||jr_get(w+28)||jr_get(w+32)!=len-36)return stop(s);
 s->pending=(uint32_t)len-36;s->state=PHONE_OUT;s->tx++;
 for(size_t i=0;i<s->pending;i++)dst[i]=w[i+36];
 return (int)s->pending;
}
int jr_pnd_written(struct jr_pnd_session *s,uint32_t gen,uint32_t seq,size_t bytes,int drained){
 if(!s||s->state!=PHONE_OUT||gen!=s->generation||seq!=s->tx||
    drained!=1||bytes!=s->pending)return stop(s);
 s->pending=0;s->state=READY;
 return 0;
}

int jr_pnd_forward_done(struct jr_pnd_session *s,uint32_t gen,uint32_t seq,size_t bytes,int drained){
 if(!s||(s->state!=PND_OUT&&s->state!=PND_ACKED)||gen!=s->generation||seq!=s->sequence||
    drained!=1||bytes!=s->pending)return stop(s);
 if(s->state==PND_ACKED)s->consumed=seq;
 s->pending=0;s->state=READY;
 return 0;
}

/* Lab profile only. Caller owns the pipe and keeps irq pinned across errors. */
int jr_pnd_interrupt(struct jr_pnd_session *s,struct jr_oem_irq *irq,const struct jr_irq_owner *o,uint8_t *out,size_t cap){
 if(!s||s->state!=READY||s->sequence==UINT32_MAX||!irq||!out||
    !owned(o,s->generation,s->epoch)||!s->generation||irq->generation!=s->generation||irq->endpoint!=0x83||
    irq->device!=1||irq->packet!=s->irq_packet||
    (irq->packet!=4&&irq->packet!=8)||cap<36+irq->packet||jr_pnd_manager(o,s->irq_packet,1))return stop(s);
 if(s->sequence-s->consumed>=JR_RX_DEPTH)return 0;
 uint8_t msg[JR_HEADER+8];
 uint32_t gen=s->generation,seq=s->sequence;
 size_t used=0;
 s->state=IRQ_IN;
 if(jr_oem_irq_read(irq,0x83,msg+JR_HEADER,s->irq_packet,20,&used)||
    !owned(o,gen,s->epoch)||s->state!=IRQ_IN||s->generation!=gen||irq->generation!=gen||
    s->sequence!=seq||used>s->irq_packet||used>8||jr_pnd_manager(o,s->irq_packet,1))return stop(s);
 jr_put(msg,0x4a494f31);
 msg[4]=JR_INTERRUPT_IN;msg[5]=1;msg[6]=0;msg[7]=0;
 jr_put(msg+8,gen);jr_put(msg+12,0);jr_put(msg+16,(uint32_t)used);
 int k=jr_pnd_reply(out,cap,msg,JR_HEADER+used,gen,seq+1);
 if(k<0)return stop(s);
 s->sequence++;s->pending=(uint32_t)k;s->state=PND_OUT;
 return k;
}

/* Dedicated lab control record. Never forward it to the phone endpoint. */
int jr_pnd_credit(struct jr_pnd_session *s,const uint8_t *w,size_t n){
 if(!s||!w||n!=36||!s->generation||
    (s->state!=READY&&s->state!=PHONE_OUT&&s->state!=PND_OUT&&s->state!=PND_ACKED)||
    w[0]!=20||w[1]||w[2]||w[3]||w[4]+256u*w[5]!=JR_PND_TEST_ID||
    w[6]||w[7]||w[8]!=24||w[9]||w[10]||w[11]||
    jr_get(w+16)!=0x4a494f31||w[20]!=JR_RX_ACK||w[21]!=1||w[22]||w[23]||
    jr_get(w+24)!=s->generation||jr_get(w+28)||jr_get(w+32))return -1;
 uint32_t done=jr_get(w+12);
 if(!done||done>s->sequence||done<s->consumed)return -1;
 if(done==s->consumed)return 0;
 /* An early receipt cannot prove local completion or release a buffer.
  * Keep the same ABI. Only the current sequence can be provisional. */
 if(done==s->sequence){
  if(s->state==PND_ACKED)return 0;
  if(s->state==PND_OUT){s->state=PND_ACKED;return 1;}
 }
 s->consumed=done;
 return 1;
}

