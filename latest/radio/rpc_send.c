#include "rpc_send.h"
enum { AVAILABLE, SENDING, UNCERTAIN, RETIRED };
int jr_rpc_send(void *ctx,const uint8_t *p,size_t n)
{
 struct jr_rpc_tx *s=ctx;
 if(!s || s->state!=AVAILABLE || !s->channel || !s->submit ||
    !s->command || !s->generation || !p || n<13 || n>255)return -1;
 uint32_t g=((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
 if(g!=s->generation || p[8]!=1)return -1;
 s->state=SENDING;
 s->frame[0]=s->command;
 s->frame[1]=(uint8_t)n;
 for(size_t i=0;i<n;i++)s->frame[i+2]=p[i];
 if(s->submit(s->channel,s->frame,n+2)!=1){
  s->state=UNCERTAIN;
  return -1;
 }
 s->state=AVAILABLE;
 return 0;
}
int jr_rpc_retire(struct jr_rpc_tx *s)
{
 if(!s || s->state==RETIRED || s->state==SENDING)return -1;
 if(s->state==UNCERTAIN && (!s->idle || s->idle(s->channel,s->generation)!=1))return -1;
 s->state=RETIRED;
 s->submit=NULL;
 return 0;
}

