#include "../radio/bulk.h"
#include <assert.h>
#include <stdio.h>
static struct jr_lease l;
static unsigned mode,calls;
static int notice(void*c,uint8_t e,uint8_t*p,size_t n,int t,size_t*u){
 (void)c;(void)e;(void)p;(void)n;(void)t;(void)u;return -1;
}
static int fifo(uint32_t gen,uint8_t ep,uint8_t*p,size_t n,int t,size_t*u,uint32_t serial,struct jr_bulk_result*r){
 assert(gen==7 && n==64 && (ep==2||ep==129) && t==(ep==2?0:20));
 calls++;
 assert(serial==calls);
 *r=(struct jr_bulk_result){gen,serial,ep,1};
 if(mode==6)r->serial--;
 if(mode==7)r->generation--;
 if(mode==8)r->endpoint^=128;
 if(mode==9)r->drained=0;
 if(mode==10)*r=(struct jr_bulk_result){0};
 p[0]=77;
 if(mode==1)l.port.generation++;
 *u=mode==2?n+1:mode==3?n-1:n;
 return mode==5?-3:mode==4?-1:0;
}
int main(void){
 size_t n=999;
 assert(jr_bulk_completion(129,2,3,UINT32_MAX,512,&n)<0&&!n);
 assert(jr_bulk_completion(129,2,4,3,512,&n)<0&&!n);
 assert(jr_bulk_completion(129,1,2,3,512,&n)<0&&!n);
 assert(jr_bulk_completion(2,1,0,511,512,&n)<0&&!n);
 assert(jr_bulk_completion(129,2,2,513,512,&n)<0&&!n);
 assert(!jr_bulk_completion(129,2,2,3,512,&n)&&n==3);
 assert(!jr_bulk_completion(2,1,0,512,512,&n)&&n==512);
 puts("PASS seven CPU0 completion translations");
 for(mode=0;mode<11;mode++)for(int in=0;in<2;in++){
  struct jr_bulk b={.generation=7,.lease=&l,.transfer=fifo};
  l=(struct jr_lease){.slot=1,.ep_in=129,.ep_out=2,.claimed=1,.interrupt_read=notice,
                       .port={.ctx=&b,.generation=7}};
  calls=0;
  uint8_t p[64]={42};size_t got;
  assert(jr_bulk_write(&b,3,p,64,&got)<0 && !got);
  assert(jr_bulk_read(&b,129,p,64,0,&got)<0 && !got);
  assert(!calls);
  int rc=in?jr_bulk_read(&b,129,p,64,20,&got):jr_bulk_write(&b,2,p,64,&got);
  if(!mode||(in&&mode==3)){
   assert(!rc && got==(mode==3?63:64) && p[0]==(in?77:42));
  }else{
   assert(rc<0 && !got && p[0]==42 && b.failed);
   l.port.generation=7;
   assert(jr_bulk_write(&b,2,p,64,&got)<0);
  }
  assert(calls==1 && !b.busy);
 }
 puts("PASS 22 bulk cases including stale, absent and undrained results");
}

