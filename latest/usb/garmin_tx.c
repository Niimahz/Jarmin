#include "garmin_tx.h"
#include "radio_io_wire.h"
int jr_garmin_send(void *ctx,const uint8_t *data,size_t n){
 struct jr_garmin_link *l=ctx;
 if(!l || !data || n<13 || n>255 || l->busy || l->count || l->next || l->inbox.available ||
    !l->encode || !l->complete || l->port!=2 || l->inbox.command!=0x42 ||
    !l->inbox.generation || jr_get(data)!=l->inbox.generation || data[8])return -1;
 l->busy=1;
 l->encode(l->inbox.command,data,n,l->port);
 if(l->complete(ctx,data,n))return -1;
 l->busy=0;
 return 0;
}
int jr_garmin_next(void *ctx,uint8_t *dst,size_t cap,size_t *used){
 struct jr_garmin_link *l=ctx;
 if(!used)return -1;
 *used=0;
 if(!l||l->busy||!l->count||l->count>3||l->next>=l->count)return -1;
 struct jr_garmin_inbox *q=&l->replies[l->next];
 if(q->generation!=l->inbox.generation||q->command!=l->inbox.command||
    jr_garmin_receive(q,dst,cap,used)){
    l->busy=1;return -1;
 }
 if(++l->next==l->count)l->next=l->count=0;
 return 0;
}

