#include "pnd_claim.h"
enum { FREE, POLLING, HELD, CHECKING, INFLIGHT, RETIRING, UNCERTAIN, RETURNING };
static int same(const struct jr_claim *c,uint32_t gen,uint32_t epoch){
 return c&&gen&&epoch&&c->owner.generation==gen&&c->owner.epoch==epoch;
}
int jr_claim_start(struct jr_claim *c,jr_token_io io,void *q,uint32_t token,
                   const struct jr_irq_owner *o,unsigned m){
 if(!c||c->state||!io||!token||!o||o->exclusive||!o->read||!o->epoch||
    !o->generation||o->device!=1||o->pipe!=7||o->hub_mask||o->epoch<=c->owner.epoch||(m!=4&&m!=8))return -1;
 c->state=POLLING;
 uint32_t got=0;
 int rc=io(q,272,&got);
 if(rc==-50&&!got){c->state=FREE;return 1;}
 if(rc||got!=token){c->state=UNCERTAIN;return -1;}
 c->window.active=1;c->window.ticket=0;
 c->io=io;c->queue=q;c->token=token;c->packet=m;
 c->owner.generation=o->generation;c->owner.epoch=o->epoch;
 c->owner.device=o->device;c->owner.pipe=o->pipe;c->owner.hub_mask=o->hub_mask;
 c->owner.context=o->context;c->owner.read=o->read;c->owner.exclusive=1;
 if(jr_pnd_manager(&c->owner,m,0)){
  c->owner.exclusive=0;c->state=RETIRING;return -1;
 }
 c->state=HELD;return 0;
}
int jr_claim_submit(struct jr_claim *c,uint32_t gen,uint32_t epoch,
                    unsigned dev,unsigned pipe,uint32_t worker,uint32_t address,uint32_t *ticket){
 if(!same(c,gen,epoch)||c->state!=HELD||!ticket||!worker||!address||c->next==UINT32_MAX||
    !((dev==1&&(pipe==1||pipe==2||pipe==7))||
      (dev==2&&(pipe==3||pipe==4||pipe==6))))return -1;
 c->state=CHECKING;
 if(jr_pnd_manager(&c->owner,c->packet,1)){
  c->owner.exclusive=0;c->state=RETIRING;return -1;
 }
 c->window.worker=worker;c->window.epoch=epoch;c->window.address=address;
 c->window.device=dev;c->window.pipe=pipe;
 *ticket=c->pending=++c->next;c->state=INFLIGHT;
 c->window.ticket=*ticket;return 0;
}
int jr_claim_complete(struct jr_claim *c,uint32_t gen,uint32_t epoch,uint32_t ticket,int ok){
 if(!same(c,gen,epoch)||c->state!=INFLIGHT||!ticket||ticket!=c->pending)return -1;
 if(c->window.ticket)ok=0;
 c->window.ticket=0;c->pending=0;
 c->state=CHECKING;
 if(ok!=1||jr_pnd_manager(&c->owner,c->packet,1)){
  c->owner.exclusive=0;c->state=RETIRING;return -1;
 }
 c->state=HELD;return 0;
}
int jr_claim_release(struct jr_claim *c,uint32_t gen,uint32_t epoch,int drained){
 if(!same(c,gen,epoch)||(c->state!=HELD&&c->state!=RETIRING)||c->pending||drained!=1)return -1;
 c->state=RETURNING;
 struct jr_irq_owner check={gen,c->owner.pipe,c->owner.device,1,c->owner.hub_mask,epoch,c->owner.read,c->owner.context};
 c->owner.exclusive=0;
 if(jr_pnd_manager(&check,c->packet,0)){c->state=RETIRING;return -1;}
 uint32_t t=c->token;
 if(c->io(c->queue,264,&t)){c->state=UNCERTAIN;return -1;}
 c->window.active=0;c->state=FREE;return 0;
}

