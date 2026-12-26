#include "pipe_bind.h"
#include "front_bind.h"
#include "usb_probe.h"
int jr_bind_channels(struct jr_lease *l,struct jr_oem_irq *irq,const struct jr_pipe_set *set)
{
    struct jr_channels c;
    struct jarmin_usb_candidate a;
    if(!l || !irq || !set || !set->generation || set->generation!=l->port.generation ||
       set->generation!=irq->generation || set->device!=irq->device ||
       l->slot!=1 || l->claimed || l->port.iface || l->port.alternate ||
       l->interrupt_read || l->irq_ctx || irq->endpoint || irq->packet) return -1;
    const uint8_t *d=l->port.configuration;
    size_t n=l->port.length;
    if(jr_channel_profile(d,n,&c) || jarmin_usb_candidates(d,n,&a,1)!=1 ||
       c.tx!=l->ep_out || c.rx!=l->ep_in || c.irq!=l->observed_interrupt_in ||
       c.irq_packet!=l->interrupt_packet) return -1;
    const unsigned cfg[]={0x4010u|c.tx,0x8080u|(c.irq&15u),0x4080u|(c.rx&15u)};
    const unsigned bytes[]={a.out_packet,c.irq_packet,a.in_packet};
    for(unsigned i=0;i<3;i++){
        const struct jr_pipe_result *p=&set->channel[i];
        if(p->status || p->config!=cfg[i] || p->packet!=bytes[i])return -1;
    }
    irq->endpoint=c.irq;
    irq->packet=c.irq_packet;
    if(!jr_attach_irq(l,irq))return 0;
    irq->endpoint=irq->packet=0;
    return -1;
}

