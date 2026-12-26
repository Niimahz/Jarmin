#include "radio_io_wire.h"
#include "dual_role.h"

/* Wire header: JIO1, operation, socket, endpoint/interface, alternate,
 * generation, timeout, byte count. Reply echoes first 12 bytes, then status
 * and actual count. Only writes carry request data; only reads return data. */
static int exchange(struct jr_proxy *p, uint8_t op, uint8_t addr, uint8_t alt,
                    void *buf, size_t size, int timeout, size_t *done)
{
    *done = 0;
    if (!p || p->fenced || !p->exchange || p->slot > 1 || !p->generation ||
        timeout < 0 || (size && !buf)) return -1;
    uint8_t *q = p->request, *r = p->reply, *data = buf;
    size_t count = size > JR_CHUNK ? JR_CHUNK : size;
    jr_put(q, 0x4a494f31);
    q[4] = op; q[5] = p->slot; q[6] = addr; q[7] = alt;
    jr_put(q+8, p->generation);
    jr_put(q+12, (uint32_t)timeout);
    jr_put(q+16, (uint32_t)count);
    size_t request_size = JR_HEADER, received = 0;
    if (jr_writes(op))
        for (size_t i=0; i<count; ++i) q[request_size++] = data[i];
    if (p->exchange(p->channel, q, request_size, r, sizeof(p->reply), &received) ||
        received < JR_HEADER || received > sizeof(p->reply)) goto broken;
    for (unsigned i=0; i<12; ++i) if (q[i] != r[i]) goto broken;
    size_t actual = jr_get(r+16);
    if (actual > count ||
        received != JR_HEADER + (jr_reads(op) ? actual : 0)) goto broken;
    uint32_t status = jr_get(r+12);
    if (op == JR_ROLE_POLL && status == 2) return 1;
    if (status) return -1;
    if (jr_reads(op))
        for (size_t i=0; i<actual; ++i) data[i] = r[JR_HEADER+i];
    *done = actual;
    return 0;
broken:
    p->fenced = 1;
    return -1;
}
int jr_interrupt_read(struct jr_proxy *p,uint8_t *buf,size_t cap,int timeout,size_t *used)
{
    if (!used) return -1;
    *used=0;
    if (!p || p->slot!=1 || !buf || !cap || timeout<=0) return -1;
    return exchange(p,JR_INTERRUPT_IN,0,0,buf,cap,timeout,used);
}
static int claim(void *p,uint8_t iface,uint8_t alt)
{
    size_t n;
    return exchange(p,JR_CLAIM,iface,alt,0,0,0,&n);
}
static int release(void *p,uint8_t iface)
{
    size_t n;
    return exchange(p,JR_RELEASE,iface,0,0,0,0,&n);
}
static int write_bulk(void *p,uint8_t ep,void *buf,size_t n,size_t *done)
{
    if (ep & 128) { *done = 0; return -1; }
    return exchange(p,JR_WRITE,ep,0,buf,n,0,done);
}
static int read_bulk(void *p,uint8_t ep,void *buf,size_t n,int timeout,size_t *done)
{
    return exchange(p,JR_READ,ep,0,buf,n,timeout,done);
}
const struct jarmin_usb_port_ops jr_proxy_ops = {{claim,release,write_bulk},read_bulk};

static int role_request(struct jr_remote_role *remote, uint8_t op,
                        unsigned slot, uint32_t generation)
{
    if (!remote || slot > 1) return -1;
    struct jr_proxy *proxy = remote->ports[slot];
    if (!proxy || proxy->slot != slot || proxy->generation != generation)
        return -1;
    size_t done;
    return exchange(proxy, op, 0, 0, NULL, 0, 0, &done);
}
static int remote_begin(void *ctx, unsigned slot, uint32_t gen)
{
    return role_request(ctx, JR_ROLE_BEGIN, slot, gen);
}
static int remote_poll(void *ctx, unsigned slot, uint32_t gen,
                       const struct rhb_bridge_v1 **out)
{
    if (!out) return -1;
    *out = NULL;
    int rc = role_request(ctx, JR_ROLE_POLL, slot, gen);
    if (rc != 1) return rc;
    struct jr_remote_role *remote = ctx;
    *out = remote->bridges[slot];
    return *out ? 1 : 0;
}
static int remote_restore(void *ctx, unsigned slot, uint32_t gen)
{
    return role_request(ctx, JR_ROLE_RESTORE, slot, gen);
}
const struct jr_role_ops jr_remote_roles = {remote_begin, remote_poll, remote_restore};

int jr_stream_read(void *ctx, void *handle, uint8_t *data, size_t len, int timeout)
{
    (void)ctx;
    size_t count;
    if (!len || exchange(handle, JR_STREAM_READ, 0, 0, data, len, timeout, &count))
        return -1;
    return (int)count;
}
int jr_stream_write(void *ctx, void *handle, const uint8_t *data, size_t len)
{
    (void)ctx;
    while (len) {
        size_t count;
        if (exchange(handle, JR_STREAM_WRITE, 0, 0, (void *)data, len, 0, &count) || !count)
            return 0;
        data += count;
        len -= count;
    }
    return 1;
}

