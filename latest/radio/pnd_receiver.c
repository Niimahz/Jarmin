#include "pnd_receiver.h"
_Static_assert(sizeof(void *)==4,"ARM 32-bit ABI");
_Static_assert(sizeof(struct jr_descriptor)==16,"queue item");
static int room(const struct jr_receiver *r){
 return r->head<JR_RX_DEPTH && r->count<JR_RX_DEPTH &&
        (!r->epoch||r->epoch==r->generation);
}
int jr_space407(const struct jr_receiver *r,uint32_t generation){
 if(!r||!generation||generation!=r->generation||r->head>=JR_RX_DEPTH||
    r->count>JR_RX_DEPTH||(r->epoch&&r->epoch!=generation)||r->outstanding||
    r->last==UINT32_MAX)return -1;
 if(r->dispatching||r->handle)return 0;
 return JR_RX_DEPTH-r->count;
}
int jr_bind407(struct jr_receiver *r,uint32_t h,uint8_t *p,uint32_t n){
 if(!r||!room(r)||r->dispatching||r->outstanding||r->handle||r->pinned||r->span||!r->resolve||!r->drop||
    !h||!p||n<12+JR_HEADER||n>JR_PND_MAX-4)return -1;
 r->handle=h;r->pinned=p;r->span=n;
 return 0;
}
int jr_receive407(struct jr_receiver *r,uint8_t *out,size_t cap){
 if(!r||!room(r)||!r->lookup||!r->pop||!r->generation||r->last==UINT32_MAX||
    !r->drop||!r->handle||!r->resolve||r->outstanding||!out||cap<JR_HEADER+JR_CHUNK||!r->pinned||
    r->span<12+JR_HEADER||r->port>=16)return -1;
 uint8_t *port=r->lookup(r->port);
 if(!port||port[0x5b]!=1)return -2;
 uint32_t *q=(uint32_t *)(void *)(port+48);
 if(!q[1]||q[5]!=sizeof(r->item)||!q[4]||q[6]>q[4]||q[2]>=q[4])return -3;
 int rc=r->pop(q,&r->item);
 if(!rc)return 0;
 /* Never pass an untrusted queue word to the ROM deallocator. */
 r->outstanding=1;
 if(rc!=1||r->item.handle!=r->handle||
    r->resolve(r->handle)!=r->pinned)return -4;
 uint32_t next=r->last;
 int n=r->item.length>r->span ? -4 :
   jr_pnd_accept(r->staged,sizeof r->staged,r->pinned,r->item.length,r->generation,&next);
 /* The stock wrapper clears both slots. A partial return is ambiguous.
  * Leave the context blocked rather than retrying a possible double free. */
 r->outstanding=2;
 r->drop(&r->pinned,&r->handle);
 if(r->handle||r->pinned)return -5;
 r->span=0;
 r->item.handle=r->item.length=r->item.meta0=r->item.meta1=0;
 if(n>0){
  if(out!=r->staged)for(int i=0;i<n;i++)out[i]=r->staged[i];
  r->last=next;
 }
 r->outstanding=0;
 return n;
}

/* Garmin 4.07 LAB only. The stock caller holds the producer mutex and
 * drops the allocation on zero. Never free in this adapter. The platform
 * must serialize producer and receiver and keep live handles stable. */
int jr_enqueue407(uint32_t *queue,const struct jr_rx_pair *pair,struct jr_receiver *r){
 int (*push)(void *,const void *)=(int (*)(void *,const void *))0x8029578bu;
 if((uintptr_t)queue!=0x81b9307cu||!pair||!pair->handle||(pair->handle&7)||
    queue[1]!=0x81b930b4u||queue[4]!=32||queue[5]!=8||queue[6]>32||
    pair->length<8)return 0;
 if(!r||!r->resolve)return 0;
 uint8_t *p=r->resolve(pair->handle);
 if(!p)return 0;
 /* Preserve the OEM path for other type-20 channels. */
 if((p[0]+256u*p[1])!=JR_PND_TEST_ID)return push(queue,pair);
 if(r->count==JR_RX_DEPTH){
  if(r->full!=UINT32_MAX)r->full++;
  return 0;
 }
 if(!r->generation||r->last==UINT32_MAX||!r->lookup||!r->pop||r->port>=16||
    jr_bind407(r,pair->handle,p,pair->length))return 0;
 int queued=push(queue,pair);
 if(!queued){
  r->handle=0;r->pinned=0;r->span=0;
 }
 return queued;
}

/* Serialized 4.07 LAB adapter. The OEM notifier runs under the port
 * mutex. Acknowledge only our dedicated event there. Drain after unlock. */
_Static_assert(sizeof(struct jr_receiver)==3848,"receiver ABI");
int jr_notify407(const uint8_t *event,uint32_t wait,struct jr_receiver *r){
 int (*notify)(const uint8_t *,uint32_t)=(void *)0x80643565u;
 if(!event)return 0;
 if(!r||!r->dispatching)return notify(event,wait);
 if(wait||event[0]||event[2]+256u*event[3]!=r->port||
    r->notified||r->outstanding||!room(r)||r->generation!=r->epoch)return 0;
 r->notified=1;
 return 1;
}
int jr_forward407(const uint16_t *port,uint32_t handle,uint32_t length,struct jr_receiver *r){
 int (*forward)(const uint16_t *,uint32_t,uint32_t)=(void *)0x805698fdu;
 if(!port||!r||r->dispatching)return 0;
 if(!r->handle||r->handle!=handle)return forward(port,handle,length);
 if(*port!=r->port||length!=r->span||!room(r)||r->outstanding||!r->generation)return 0;
 r->dispatching=1;r->notified=0;r->epoch=r->generation;
 int ok=forward(port,handle,length);
 /* The original task retries a failed post. Never retry a committed post,
  * including when the payload fails validation. */
 if(ok){
  if(r->notified && r->generation==r->epoch){
   uint32_t tail=r->head+r->count;
   if(tail>=JR_RX_DEPTH)tail-=JR_RX_DEPTH;
   struct jr_frame407 *slot=&r->fifo[tail];
   int n=jr_receive407(r,slot->data,sizeof slot->data);
   r->result=n;
   if(n>0){slot->length=(uint32_t)n;r->count++;}
  }else{r->outstanding=1;r->result=-6;}
 }
 r->notified=0;r->dispatching=0;
 return ok;
}
int jr_take407(struct jr_receiver *r,uint8_t *out,size_t cap,uint32_t generation){
 if(!r||!generation||generation!=r->generation||r->dispatching||r->outstanding)return -1;
 if(r->head>=JR_RX_DEPTH||r->count>JR_RX_DEPTH)return -1;
 if(!r->count){
  if(r->tx_status==-2||r->tx_status==-3)r->tx_status=jr_flush407(r,generation,0);
  return 0;
 }
 struct jr_frame407 *slot=&r->fifo[r->head];
 uint32_t n=slot->length;
 if(!out||generation!=r->epoch||n<JR_HEADER||n>sizeof slot->data||n>cap)return -1;
 for(uint32_t i=0;i<n;i++)out[i]=slot->data[i];
 slot->length=0;
 if(++r->head==JR_RX_DEPTH)r->head=0;
 r->count--;
 if(r->tx_generation)r->tx_status=jr_flush407(r,generation,0);
 return (int)n;
}

#include "radio_io_wire.h"
/* The 4.07 transmitter prepends type 20. Re-emitting this local cumulative
 * receipt is safe. No grant is issued for unconsumed or uncommitted data. */
int jr_credit407(const struct jr_receiver *r,uint8_t *q,size_t cap){
 if(!r||!q||cap<32||!r->generation||r->generation!=r->epoch||
    r->dispatching||r->outstanding||r->count>JR_RX_DEPTH||
    r->head>=JR_RX_DEPTH||r->count>r->last)return -1;
 uint32_t done=r->last-r->count;
 if(!done)return 0;
 for(unsigned i=0;i<32;i++)q[i]=0;
 q[0]=JR_PND_TEST_ID&255;q[1]=JR_PND_TEST_ID>>8;q[4]=24;
 jr_put(q+8,done);jr_put(q+12,0x4a494f31);
 q[16]=JR_RX_ACK;q[17]=1;jr_put(q+20,r->generation);
 return 32;
}

/* Dedicated, serialized task only. Publication transfers ownership to the
 * stock TX ring. Signal only after releasing its lock. */
int jr_enable_tx407(struct jr_receiver *r,uint32_t gen){
 if(!r||!gen||gen!=r->generation||r->epoch||r->last||r->handle||
    r->tx_generation||r->outstanding||r->count||r->dispatching)return -1;
 r->tx_generation=gen;
 return 0;
}
static int publish407(struct jr_receiver *r,uint32_t gen,const uint8_t *src,uint32_t size,uint32_t seq){
 volatile uint32_t *q=(void *)0x81b93098u;
 void *lock=(void *)0x81b932ccu;
 int (*alloc)(uint32_t,uint8_t **,uint32_t *)=(void *)0x80566805u;
 void (*unmap)(uint32_t)=(void *)0x8028a471u;
 void (*acquire)(void *)=(void *)0x801b0231u;
 void (*release)(void *)=(void *)0x801b0141u;
 int (*push)(volatile uint32_t *,struct jr_rx_pair *)=(void *)0x8029578bu;
 void (*discard)(uint32_t *)=(void *)0x8028a1b5u;
 if(!gen||r->tx_generation!=gen||r->epoch!=gen||
    *(volatile uint32_t *)0x811110a8u!=0x81179ad8u||
    *(volatile uint8_t *)0x811110a5u||*(volatile uint8_t *)0x8111106du||
    *(volatile uint8_t *)0x81120802u!=1||r->count>r->last||r->count>JR_RX_DEPTH||r->outstanding||r->dispatching||
    r->handle||q[1]!=0x81b931b4u||q[4]!=32||q[5]!=8)return -1;
 struct jr_rx_pair pair={0,size};
 uint8_t *p=0;
 if(!alloc(size,&p,&pair.handle))return -2;
 int n=src?jr_pnd_request(p,size,src,size-32,gen,seq):jr_credit407(r,p,size);
 unmap(pair.handle);
 acquire(lock);
 int ok=n==(int)size&&!q[6]&&push(q,&pair)==1;
 if(!ok)discard(&pair.handle);
 release(lock);
 if(!ok)return -3;
 /* USB endpoint task event 0x400. The notification path uses 0x200. */
 void (*signal_tx)(void)=(void *)0x802013f5u;
 signal_tx();
 return 1;
}

int jr_send407(struct jr_receiver *r,const uint8_t *src,uint32_t n,uint32_t seq){
 if(!r||!src||!n||n>JR_CHUNK||!seq)return -1;
 return publish407(r,r->generation,src,n+32,seq);
}
int jr_flush407(struct jr_receiver *r,uint32_t gen,int retry){
 if(!r||!gen||r->generation!=gen||r->count>r->last)return -1;
 uint32_t done=r->last-r->count;
 if(done<r->queued)return -1;
 if(!done||(!retry&&done-r->queued<JR_RX_DEPTH/2))return 0;
 int rc=publish407(r,gen,0,32,0);
 if(rc==1)r->queued=done;
 return rc;
}

