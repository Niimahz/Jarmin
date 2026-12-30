#include "front_bind.h"
#include <string.h>
int jr_bind_front_slot(const struct jr_manual_usb *m,uint32_t key,unsigned slot,
                       const struct jarmin_phone_port *p,struct jr_lease *out)
{
    if (!m || !p || !out || slot>1 || out->port.generation || out->claimed ||
        out->interrupt_read || out->role || out->stream || out->irq_ctx ||
        !key || !m->armed || m->attachment!=key || m->returning ||
        m->route!=JR_FRONT_NEGOTIATE || m->sender.source.keys[slot]!=key ||
        !p->generation || p->generation!=m->sender.source.state.generation[slot] ||
        m->sender.acknowledged!=m->sender.source.state.serial ||
        !p->ops || !p->ops->session.claim || !p->ops->session.release ||
        !p->ops->session.bulk || !p->ops->bulk_read) return -1;
    struct jarmin_usb_candidate a[32];
    const uint8_t *d=p->configuration;
    int n=jarmin_usb_candidates(d,p->length,a,32);
    if (n<1 || !d[5] || p->iface>=d[4]) return -1;
    unsigned matches=0;
    for (size_t i=9;i<p->length;i+=d[i]) {
        if (d[i+1]==4 && d[i+2]==p->iface && d[i+3]==p->alternate) {
            if (d[i+5]!=255 || ++matches!=1) return -1;
        }
    }
    for (int i=0;i<n;i++) {
        if (a[i].interface_number!=p->iface || a[i].alternate!=p->alternate) continue;
        struct jr_channels channels;
        if (jr_channel_profile(d,p->length,&channels)==0) {
            out->observed_interrupt_in=channels.irq;
            out->interrupt_packet=channels.irq_packet;
        }
        out->slot=(uint8_t)slot; out->ep_in=a[i].bulk_in; out->ep_out=a[i].bulk_out;
        out->port.generation=p->generation; out->port.ops=p->ops;
        out->port.ctx=p->ctx; out->port.configuration=d; out->port.length=p->length;
        out->port.handle=p->handle; out->port.iface=p->iface; out->port.alternate=p->alternate;
        return 0;
    }
    return -1;
}

int jr_bind_front(const struct jr_manual_usb *m,uint32_t key,
                  const struct jarmin_phone_port *p,struct jr_lease *out)
{
    return jr_bind_front_slot(m,key,1,p,out);
}

int jr_retire_front(struct jr_lease *l)
{
    if (!l || l->slot>1 || (l->role && l->role->owned)) return -1;
    l->port.generation=0;
    l->route_generation=0;
    l->route=JR_UNKNOWN;
    if (l->irq_pending && l->irq_pending(l->irq_ctx)) {
        if (!l->irq_drain || l->irq_drain(l->irq_ctx) || l->irq_pending(l->irq_ctx)) return -1;
    }
    if (l->claimed) {
        if (!l->port.ops || !l->port.ops->session.release ||
            l->port.ops->session.release(l->port.ctx,l->port.iface)) return -1;
        l->claimed=0;
    }
    l->port.ops=NULL;
    l->port.ctx=NULL;
    l->port.configuration=NULL;
    l->port.length=0;
    l->port.handle=NULL;
    l->role=NULL;
    l->stream=NULL;
    l->observed_interrupt_in=0; l->interrupt_packet=0; l->interrupt_read=NULL; l->irq_ctx=NULL;
    l->irq_pending=NULL; l->irq_drain=NULL;
    l->slot=l->ep_in=l->ep_out=0;
    return 0;
}

int jr_front_recover(struct jr_manual_usb *mode, struct jr_lease *lease)
{
    if (!mode && !lease) return -1;
    if (lease) {
        if (lease->slot<=1) (void)jr_retire_front(lease);
        memset(lease,0,sizeof *lease);
    }
    if (mode) jr_front_reset(mode);
    return 0;
}

