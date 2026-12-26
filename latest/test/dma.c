#include "../radio/oem_irq.h"
#include "../radio/front_bind.h"
#include <assert.h>
#include <stdio.h>
static _Alignas(64) uint8_t buf[JR_CHUNK];
static unsigned state,fail;
static int prepare(void *ctx,uint8_t *data,size_t n){
    assert(!ctx && !state && data==buf && n==sizeof buf);
    state=1;return fail==1;
}
static int32_t read_irq(uint32_t device,uint8_t *data,uint32_t *n){
    assert(state==1 && data==buf && *n==8 && device==1);
    state=2;data[0]=77;*n=1;return fail==2;
}
static int reclaim(void *ctx,uint8_t *data,size_t n){
    assert(!ctx && data==buf && state && n==sizeof buf);
    if(fail==3){fail=0;return -1;}
    state=0;return 0;
}
static int idle(void *ctx,uint32_t gen,uint32_t device,unsigned ep){
    assert(!ctx && state && gen==7 && device==1 && ep==131);return 0;
}
int main(void){
 for(unsigned i=0;i<4;i++){
    struct jr_lease l={.slot=1,.port={.generation=7},.observed_interrupt_in=131,.interrupt_packet=8};
    struct jr_oem_irq p={.generation=7,.device=1,.endpoint=131,.packet=8,
        .timeout_ms=20,.kind=JR_ACTUAL,.receive=read_irq,.memory=JR_DMA_RX,
        .dma={buf+1,sizeof buf,prepare,reclaim}};
    assert(jr_attach_irq(&l,&p)<0);
    p.dma.buffer=buf;
    assert(!jr_attach_irq(&l,&p));
    fail=i;uint8_t out[8]={99};size_t n;
    int rc=jr_oem_irq_read(&p,131,out,8,20,&n);
    if(i){
        assert(rc<0 && !n && out[0]==99 && state && p.device_owns && p.blocked);
        assert(jr_retire_front(&l)<0 && p.device_owns);
        p.confirm_idle=idle;
    }else assert(!rc && n==1 && out[0]==77 && !state);
    assert(!jr_retire_front(&l) && !state && !p.device_owns);
 }
 puts("PASS simulated DMA ownership, alignment, prepare, read, reclaim, drain");
}

