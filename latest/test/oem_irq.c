#include "../radio/oem_irq.h"
#include "../radio/front_bind.h"
#include <assert.h>
#include <string.h>
static int carrier(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,size_t *used)
{
    uint8_t req[JR_HEADER+JR_CHUNK];
    assert(n<=sizeof req);
    memcpy(req,q,n);
    return jr_dispatch(ctx,req,n,r,cap,used);
}
static unsigned checks,releases;
static int confirm(void *ctx,uint32_t gen,uint32_t dev,unsigned ep)
{
    assert(!ctx && gen==7 && dev==1 && ep==131);
    return ++checks==1 ? -1 : 0;
}
static int release(void *ctx,uint8_t iface)
{
    assert(!ctx && !iface && checks==2);
    return ++releases==1 ? -1 : 0;
}
int exercise(jr_oem_receive fn,int kind,uint8_t *out)
{
    checks=releases=0;
    const struct jarmin_usb_port_ops ops={.session={.release=release}};
    struct jr_lease l={.slot=1,.claimed=1,.port={.generation=7,.ops=&ops},
                       .observed_interrupt_in=131,.interrupt_packet=8};
    struct jr_proxy proxy={.slot=1,.generation=7,.channel=&l,.exchange=carrier};
    struct jr_oem_irq p={.generation=7,.device=1,.endpoint=131,.packet=8,
                         .timeout_ms=20,.receive=fn};
    assert(jr_attach_irq(&l,&p)<0);
    p.kind=JR_REMAINING;assert(jr_attach_irq(&l,&p)<0);
    p.kind=kind;assert(jr_attach_irq(&l,&p)<0);p.memory=JR_FIFO_ONLY;
    p.device=11;assert(jr_attach_irq(&l,&p)<0);p.device=1;
    p.generation=8;assert(jr_attach_irq(&l,&p)<0);p.generation=7;
    assert(!jr_attach_irq(&l,&p));
    size_t n;
    assert(jr_interrupt_read(&proxy,out,8,19,&n)<0 && !n);
    if (jr_interrupt_read(&proxy,out,8,20,&n)) {
        assert(p.blocked && !n);
        assert(jr_interrupt_read(&proxy,out,8,20,&n)<0 && !n);
        assert(jr_proxy_ops.session.release(&proxy,0)<0 && !releases);
        assert(jr_retire_front(&l)<0 && l.claimed && !l.port.generation && l.irq_ctx==&p);
        assert(!releases && !checks && p.blocked);
        p.confirm_idle=confirm;
        assert(jr_retire_front(&l)<0 && !releases && checks==1 && p.blocked);
        assert(jr_retire_front(&l)<0 && releases==1 && checks==2 && !p.blocked);
        assert(!p.receive && l.claimed && l.irq_ctx==&p);
        assert(!jr_retire_front(&l) && releases==2 && checks==2 && !l.irq_ctx);
        return -1;
    }
    assert(!p.blocked);
    return (int)n;
}

