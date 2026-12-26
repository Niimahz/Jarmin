#include "../usb/radio_io_wire.h"
#include <limits.h>
#include "r8_role.h"

int jr_dispatch(struct jr_lease *l, uint8_t *q, size_t len,
                uint8_t *r, size_t cap, size_t *used)
{
    if (!used) return -1;
    *used = 0;
    if (!q || !r || !l || len < JR_HEADER || cap < JR_HEADER ||
        jr_get(q) != 0x4a494f31) return -1;
    const struct jarmin_usb_port_ops *ops = l->port.ops;
    unsigned op=q[4], addr=q[6], alt=q[7];
    uint32_t count=jr_get(q+16), timeout=jr_get(q+12);
    if (count > JR_CHUNK || len != JR_HEADER+(jr_writes(op) ? count : 0) ||
        (jr_reads(op) && cap-JR_HEADER < count)) return -1;
    int rc = -1;
    size_t actual = 0;
    int pending=l->irq_pending && l->irq_pending(l->irq_ctx);
    if (!pending && q[5]==1 && l->slot==1 && l->port.generation && jr_get(q+8)==l->port.generation) {
        void *ctx = l->port.ctx;
        if (op >= JR_ROLE_BEGIN && op <= JR_ROLE_RESTORE) {
            if (l->role && !l->claimed && !addr && !alt && !count && !timeout) {
                unsigned slot = l->slot;
                uint32_t gen = l->port.generation;
                if (op == JR_ROLE_BEGIN && l->route == JR_PORT0_INDEPENDENT &&
                    l->route_generation == gen && l->stream && l->stream->receive &&
                    l->stream->send && l->role->host && l->role->arm_ep0 && l->role->descriptors)
                    rc = jr_r8_begin_local(l->role, slot, gen);
                if (op == JR_ROLE_POLL) rc = jr_r8_poll_local(l->role, slot, gen);
                if (op == JR_ROLE_RESTORE) rc = jr_r8_restore_local(l->role, slot, gen);
            }
        } else if (op == JR_STREAM_READ || op == JR_STREAM_WRITE) {
            struct jr_r8 *role = l->role;
            const struct jr_device_stream *stream = l->stream;
            if (role && stream && role->owned && role->attached && !role->phase &&
                !l->claimed && !addr && !alt && count && timeout <= INT_MAX &&
                jr_r8_poll_local(role, l->slot, l->port.generation) == 1) {
                if (op == JR_STREAM_READ && stream->receive)
                    rc = stream->receive(stream->ctx, r+JR_HEADER, count, (int)timeout, &actual);
                if (op == JR_STREAM_WRITE && !timeout && stream->send)
                    rc = stream->send(stream->ctx, q+JR_HEADER, count, &actual);
            }
        } else if (ops && (!l->role || !l->role->owned)) switch (op) {
        case JR_CLAIM:
            if (!l->claimed && !count && !timeout && addr==l->port.iface &&
                alt==l->port.alternate && ops->session.claim) {
                rc = ops->session.claim(ctx,addr,alt);
                if (!rc) l->claimed=1;
            }
            break;
        case JR_RELEASE:
            if (l->claimed && !count && !timeout && !alt &&
                addr==l->port.iface && ops->session.release) {
                rc = ops->session.release(ctx,addr);
                if (!rc) l->claimed=0;
            }
            break;
        case JR_INTERRUPT_IN:
            if (l->claimed && !addr && !alt && timeout && timeout<=INT_MAX &&
                l->interrupt_read && l->interrupt_packet && count>=l->interrupt_packet &&
                (l->observed_interrupt_in & 0xf0)==0x80 && (l->observed_interrupt_in & 15)) {
                rc=l->interrupt_read(l->irq_ctx ? l->irq_ctx : ctx,l->observed_interrupt_in,r+JR_HEADER,
                                     l->interrupt_packet,(int)timeout,&actual);
                if (actual>l->interrupt_packet) rc=-1;
            }
            break;
        case JR_READ:
            if (l->claimed && count && !alt && addr==l->ep_in && (addr&128) &&
                timeout<=INT_MAX && ops->bulk_read)
                rc = ops->bulk_read(ctx,addr,r+JR_HEADER,count,(int)timeout,&actual);
            break;
        case JR_WRITE:
            if (l->claimed && count && !alt && !timeout && addr==l->ep_out &&
                !(addr&128) && ops->session.bulk)
                rc = ops->session.bulk(ctx,addr,q+JR_HEADER,count,&actual);
            break;
        }
    }
    if (actual > count) rc = -1;
    if (rc) actual = 0;
    for (unsigned i=0;i<12;++i) r[i]=q[i];
    jr_put(r+12,(op == JR_ROLE_POLL && rc == 1) ? 2 : (rc ? 1 : 0));
    jr_put(r+16,(uint32_t)actual);
    *used=JR_HEADER+(jr_reads(op) ? actual : 0);
    return 0;
}

