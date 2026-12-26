#include "../radio/oem_irq.h"
#include "../radio/pnd_session.h"
/* Synchronous mock only. Every test invocation uses a fresh fake controller. */
int test_irq(struct jr_pnd_session *s,const struct jr_irq_owner *owner,jr_oem_receive fn,uint32_t gen,uint32_t packet,
             uint8_t *out,size_t cap){
 struct jr_oem_irq irq={.generation=gen,.memory=JR_FIFO_ONLY,.kind=JR_ACTUAL,
  .device=1,.endpoint=0x83,.packet=packet,.timeout_ms=20,.receive=fn};
 return jr_pnd_interrupt(s,&irq,owner,out,cap);
}

