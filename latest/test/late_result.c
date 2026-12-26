#include "../radio/bulk.h"
#include <assert.h>
static int notice(void*c,uint8_t ep,uint8_t*p,size_t n,int t,size_t*u){
 (void)c;(void)ep;(void)p;(void)n;(void)t;(void)u;return -1;
}
void check_result(jr_fifo_fn fn,unsigned gen,unsigned serial,int valid){
 struct jr_lease l={.slot=1,.claimed=1,.ep_in=129,.interrupt_read=notice};
 struct jr_bulk b={.lease=&l,.generation=gen,.transfer=fn,.serial=serial};
 l.port.ctx=&b;l.port.generation=gen;
 uint8_t data[4]={8,8,8,8};size_t n=99;
 int rc=jr_bulk_read(&b,129,data,4,20,&n);
 assert(!b.busy);
 if(valid){
  assert(!rc && !b.failed && n==4 && data[0]==99);
 }else{
  assert(rc<0 && b.failed && !n);
  for(unsigned i=0;i<4;i++)assert(data[i]==8);
  assert(jr_bulk_read(&b,129,data,4,20,&n)<0 && !n);
 }
}

