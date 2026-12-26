#include "oem_irq.h"
static int memory_ok(const struct jr_oem_irq *p)
{
    if (p->device_owns) return 0;
    if (p->memory==JR_FIFO_ONLY) return 1;
    const struct jr_dma_rx *m=&p->dma;
    return p->memory==JR_DMA_RX && m->buffer && m->span>=JR_CHUNK &&
        !((uintptr_t)m->buffer & 3u) && !(m->span & 3u) && m->prepare && m->reclaim;
}
static int reclaim(struct jr_oem_irq *p)
{
    if (p->device_owns) {
        if (p->dma.reclaim(p->controller,p->dma.buffer,p->dma.span)) return -1;
        p->device_owns=0;
    }
    return 0;
}
static int valid(const struct jr_oem_irq *p)
{
    return p && memory_ok(p) && !p->blocked && p->receive && p->generation &&
        p->device && p->device<=10 && p->packet && p->packet<=JR_CHUNK &&
        p->endpoint>=0x81 && p->endpoint<=0x8f && p->timeout_ms &&
        p->kind==JR_ACTUAL;
}
static int pending(void *ctx)
{
    struct jr_oem_irq *p=ctx;
    return !p || p->blocked;
}
static int drain(void *ctx)
{
    struct jr_oem_irq *p=ctx;
    if (!p) return -1;
    if (!p->blocked) return 0;
    if (!p->confirm_idle ||
        p->confirm_idle(p->controller,p->generation,p->device,p->endpoint)) return -1;
    /* Keep this context unusable for reads until the provider retires it. */
    if (reclaim(p)) return -1;
    p->receive=NULL;
    p->blocked=0;
    return 0;
}
int jr_attach_irq(struct jr_lease *l,struct jr_oem_irq *p)
{
    if (!l || !valid(p) || l->slot!=1 || l->interrupt_read ||
        l->port.generation!=p->generation || l->interrupt_packet!=p->packet ||
        l->observed_interrupt_in!=p->endpoint) return -1;
    l->irq_ctx=p;
    l->irq_pending=pending;
    l->irq_drain=drain;
    l->interrupt_read=jr_oem_irq_read;
    return 0;
}
int jr_oem_irq_read(void *ctx,uint8_t ep,uint8_t *dst,size_t cap,int ms,size_t *used)
{
    struct jr_oem_irq *p=ctx;
    if (!used) return -1;
    *used=0;
    if (!valid(p) || !dst || ep!=p->endpoint || cap!=p->packet ||
        ms<=0 || (uint32_t)ms!=p->timeout_ms) return -1;
    p->blocked=1;
    p->length=p->packet;
    uint8_t *data=p->data;
    if (p->memory==JR_DMA_RX) {
        data=p->dma.buffer;
        p->device_owns=1;
        if (p->dma.prepare(p->controller,data,p->dma.span)) return -1;
    } else {
        for (size_t i=0;i<cap;i++) data[i]=0;
    }
    p->status=p->receive(p->device,data,&p->length);
    if (p->status || p->length>cap || reclaim(p)) return -1;
    size_t count=p->length;
    for (size_t i=0;i<count;i++) dst[i]=data[i];
    *used=count;
    p->blocked=0;
    return 0;
}

