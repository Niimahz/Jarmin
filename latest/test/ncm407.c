#include "../usb/ncm407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake_sent {
    uint8_t bytes[2048];
    size_t len;
};

struct fake {
    uint32_t now;
    uint8_t rx[32768];
    size_t rx_pos, rx_len;
    size_t chunk;
    int receive_calls, send_calls, wake_calls;
    int fault, send_fail;
    struct fake_sent sent[32];
    unsigned sent_count;
    void (*on_idle)(struct fake *);
    struct jr_ncm407 *owner;
};

static int fake_receive(void *ctx, uint8_t *buf, size_t len, int timeout,
                        size_t *used)
{
    struct fake *f = ctx;
    if (!used) return -1;
    *used = 0;
    f->receive_calls++;
    if (f->fault) return -1;
    if (f->rx_pos < f->rx_len) {
        size_t avail = f->rx_len - f->rx_pos;
        size_t take = avail < len ? avail : len;
        if (f->chunk && take > f->chunk) take = f->chunk;
        memcpy(buf, f->rx + f->rx_pos, take);
        f->rx_pos += take;
        *used = take;
        return 0;
    }
    if (timeout > 0) f->now += (uint32_t)timeout;
    if (f->on_idle) {
        void (*hook)(struct fake *) = f->on_idle;
        f->on_idle = NULL;
        hook(f);
    }
    return 0;
}

static int fake_send(void *ctx, const uint8_t *data, size_t len, size_t *done)
{
    struct fake *f = ctx;
    if (!done) return -1;
    *done = 0;
    f->send_calls++;
    if (f->send_fail || !data || len > 2048) return -1;
    if (f->sent_count < 32) {
        memcpy(f->sent[f->sent_count].bytes, data, len);
        f->sent[f->sent_count].len = len;
    }
    f->sent_count++;
    *done = len;
    return 0;
}

static uint32_t fake_time(void *ctx)
{
    struct fake *f = ctx;
    return f->now;
}

static void fake_wake(void *ctx)
{
    struct fake *f = ctx;
    f->wake_calls++;
}

static void abort_hook(struct fake *f)
{
    if (f->owner) jr_ncm407_abort(f->owner);
}

static void reset_fake(struct fake *f, struct jr_ncm407 *owner)
{
    memset(f, 0, sizeof *f);
    f->now = 1000;
    f->owner = owner;
}

static void clear_sent(struct fake *f)
{
    f->sent_count = 0;
}

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static void put_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void put_be16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

static void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint32_t csum_add(uint32_t sum, const uint8_t *p, size_t n)
{
    size_t i = 0;
    while (i + 1 < n) {
        sum += (uint32_t)(((uint16_t)p[i] << 8) | p[i + 1]);
        i += 2;
    }
    if (i < n) sum += (uint32_t)((uint16_t)p[i] << 8);
    return sum;
}

static uint16_t csum_finish(uint32_t sum)
{
    while (sum >> 16) sum = (sum & 0xffffu) + (sum >> 16);
    return (uint16_t)(~sum & 0xffffu);
}

static uint16_t transport_checksum(const uint8_t src[16],
                                   const uint8_t dst[16], uint8_t next,
                                   const uint8_t *payload, size_t len)
{
    uint8_t ph[40];
    memcpy(ph, src, 16);
    memcpy(ph + 16, dst, 16);
    put_be32(ph + 32, (uint32_t)len);
    ph[36] = ph[37] = ph[38] = 0;
    ph[39] = next;
    uint32_t sum = csum_add(0, ph, 40);
    sum = csum_add(sum, payload, len);
    return csum_finish(sum);
}

static void append_raw(struct fake *f, const uint8_t *bytes, size_t len)
{
    if (f->rx_pos >= f->rx_len) {
        f->rx_pos = 0;
        f->rx_len = 0;
    }
    assert(f->rx_len + len <= sizeof f->rx);
    memcpy(f->rx + f->rx_len, bytes, len);
    f->rx_len += len;
}

static void queue_ntb_raw(struct fake *f, const uint8_t *frames,
                          const size_t *lengths, unsigned count)
{
    uint8_t ntb[2048];
    size_t ndp_len = 8u + 4u * (count + 1u);
    size_t header_end = (12u + ndp_len + 3u) & ~(size_t)3u;
    size_t total = header_end;
    for (unsigned i = 0; i < count; i++)
        total += ((lengths[i] + 3u) & ~(size_t)3u);
    assert(total <= sizeof ntb);
    memset(ntb, 0, total);
    put_le32(ntb, 0x484d434eu);
    put_le16(ntb + 4, 12);
    put_le16(ntb + 6, (uint16_t)(0x100u + count));
    put_le16(ntb + 8, (uint16_t)total);
    put_le16(ntb + 10, 12);
    put_le32(ntb + 12, 0x304d434eu);
    put_le16(ntb + 16, (uint16_t)ndp_len);
    put_le16(ntb + 18, 0);
    size_t dpe = 20;
    size_t pos = header_end;
    size_t base = 0;
    for (unsigned i = 0; i < count; i++) {
        put_le16(ntb + dpe, (uint16_t)pos);
        put_le16(ntb + dpe + 2, (uint16_t)lengths[i]);
        dpe += 4;
        memcpy(ntb + pos, frames + base, lengths[i]);
        pos += (lengths[i] + 3u) & ~(size_t)3u;
        base += lengths[i];
    }
    put_le16(ntb + dpe, 0);
    put_le16(ntb + dpe + 2, 0);
    append_raw(f, ntb, total);
}

static void queue_frame(struct fake *f, const uint8_t *frame, size_t len)
{
    const size_t lengths[1] = {len};
    queue_ntb_raw(f, frame, lengths, 1);
}

static uint8_t *begin_ipv6_frame(uint8_t *frame, const uint8_t src_mac[6],
                                 const uint8_t dst_mac[6],
                                 const uint8_t src[16], const uint8_t dst[16],
                                 uint8_t next, size_t payload_len)
{
    memcpy(frame, dst_mac, 6);
    memcpy(frame + 6, src_mac, 6);
    put_be16(frame + 12, 0x86dd);
    uint8_t *ip = frame + 14;
    memset(ip, 0, 40);
    ip[0] = 0x60;
    put_be16(ip + 4, (uint16_t)payload_len);
    ip[6] = next;
    ip[7] = 64;
    memcpy(ip + 8, src, 16);
    memcpy(ip + 24, dst, 16);
    return ip + 40;
}

static size_t build_ns_frame(uint8_t *frame, const uint8_t src_mac[6],
                             const uint8_t dst_mac[6], const uint8_t src[16],
                             const uint8_t dst[16], const uint8_t target[16])
{
    uint8_t *p = begin_ipv6_frame(frame, src_mac, dst_mac, src, dst, 58, 32);
    memset(p, 0, 32);
    p[0] = 135;
    memcpy(p + 8, target, 16);
    p[24] = 1;
    p[25] = 1;
    memcpy(p + 26, src_mac, 6);
    uint16_t csum = transport_checksum(src, dst, 58, p, 32);
    put_be16(p + 2, csum);
    return 54 + 32;
}

static size_t build_echo_frame(uint8_t *frame, const uint8_t src_mac[6],
                               const uint8_t dst_mac[6], const uint8_t src[16],
                               const uint8_t dst[16], const uint8_t *data,
                               size_t len)
{
    uint8_t *p = begin_ipv6_frame(frame, src_mac, dst_mac, src, dst, 58, len);
    memset(p, 0, len);
    p[0] = 128;
    p[4] = 0x12;
    p[5] = 0x34;
    p[6] = 0x00;
    p[7] = 0x01;
    if (len > 8) memcpy(p + 8, data, len - 8);
    uint16_t csum = transport_checksum(src, dst, 58, p, len);
    put_be16(p + 2, csum);
    return 54 + len;
}

static size_t build_udp_frame(uint8_t *frame, const uint8_t src_mac[6],
                              const uint8_t dst_mac[6], const uint8_t src[16],
                              const uint8_t dst[16], uint16_t sport,
                              uint16_t dport, const uint8_t *data, size_t len)
{
    uint8_t *p = begin_ipv6_frame(frame, src_mac, dst_mac, src, dst, 17,
                                  8 + len);
    put_be16(p, sport);
    put_be16(p + 2, dport);
    put_be16(p + 4, (uint16_t)(8 + len));
    put_be16(p + 6, 0);
    memcpy(p + 8, data, len);
    uint16_t csum = transport_checksum(src, dst, 17, p, 8 + len);
    if (!csum) csum = 0xffff;
    put_be16(p + 6, csum);
    return 54 + 8 + len;
}

static size_t build_tcp_frame(uint8_t *frame, const uint8_t src_mac[6],
                              const uint8_t dst_mac[6], const uint8_t src[16],
                              const uint8_t dst[16], uint16_t sport,
                              uint16_t dport, uint32_t seq, uint32_t ack,
                              uint8_t flags, uint16_t window,
                              const uint8_t *data, size_t len)
{
    uint8_t *p = begin_ipv6_frame(frame, src_mac, dst_mac, src, dst, 6,
                                  20 + len);
    put_be16(p, sport);
    put_be16(p + 2, dport);
    put_be32(p + 4, seq);
    put_be32(p + 8, ack);
    p[12] = (uint8_t)((20 / 4) << 4);
    p[13] = flags;
    put_be16(p + 14, window);
    put_be16(p + 16, 0);
    put_be16(p + 18, 0);
    if (len) memcpy(p + 20, data, len);
    uint16_t csum = transport_checksum(src, dst, 6, p, 20 + len);
    put_be16(p + 16, csum);
    return 54 + 20 + len;
}

static const uint8_t *sent_frame(struct fake *f, unsigned index, size_t *len)
{
    assert(index < f->sent_count && index < 32);
    const uint8_t *ntb = f->sent[index].bytes;
    size_t nlen = f->sent[index].len;
    assert(nlen >= 28 && le32(ntb) == 0x484d434eu);
    assert(le16(ntb + 4) == 12);
    assert(le16(ntb + 8) == nlen);
    assert(le16(ntb + 10) == 12);
    assert(le32(ntb + 12) == 0x304d434eu);
    assert(le16(ntb + 16) == 16);
    assert(le16(ntb + 18) == 0);
    uint16_t dpe_index = le16(ntb + 20);
    uint16_t dpe_len = le16(ntb + 22);
    assert(dpe_index == 28);
    assert(le16(ntb + 24) == 0 && le16(ntb + 26) == 0);
    assert((size_t)dpe_index + dpe_len <= nlen);
    *len = dpe_len;
    return ntb + dpe_index;
}

struct ipv6_view {
    const uint8_t *src_mac, *dst_mac;
    const uint8_t *src, *dst;
    const uint8_t *upper;
    size_t upper_len;
    uint8_t next;
};

static void parse_sent_ipv6(struct fake *f, unsigned index,
                            struct ipv6_view *v)
{
    size_t flen = 0;
    const uint8_t *frame = sent_frame(f, index, &flen);
    assert(flen >= 54);
    assert(be16(frame + 12) == 0x86dd);
    const uint8_t *ip = frame + 14;
    assert((ip[0] >> 4) == 6);
    size_t plen = be16(ip + 4);
    assert(54 + plen <= flen);
    v->src_mac = frame + 6;
    v->dst_mac = frame;
    v->src = ip + 8;
    v->dst = ip + 24;
    v->next = ip[6];
    v->upper = ip + 40;
    v->upper_len = plen;
    assert(transport_checksum(v->src, v->dst, v->next, v->upper,
                              v->upper_len) == 0);
}

struct tcp_view {
    uint16_t sport, dport, window;
    uint32_t seq, ack;
    uint8_t flags;
    const uint8_t *payload;
    size_t payload_len;
    int mss_option;
    uint16_t mss;
};

static void parse_sent_tcp(struct fake *f, unsigned index,
                           struct tcp_view *t)
{
    struct ipv6_view v;
    parse_sent_ipv6(f, index, &v);
    assert(v.next == 6 && v.upper_len >= 20);
    const uint8_t *p = v.upper;
    unsigned header = (unsigned)(p[12] >> 4) * 4u;
    assert(header >= 20 && header <= v.upper_len);
    t->sport = be16(p);
    t->dport = be16(p + 2);
    t->seq = be32(p + 4);
    t->ack = be32(p + 8);
    t->flags = p[13];
    t->window = be16(p + 14);
    t->payload = p + header;
    t->payload_len = v.upper_len - header;
    t->mss_option = 0;
    t->mss = 0;
    size_t i = 20;
    while (i < header) {
        uint8_t kind = p[i];
        if (kind == 0) break;
        if (kind == 1) {
            i++;
            continue;
        }
        assert(i + 1 < header);
        uint8_t olen = p[i + 1];
        assert(olen >= 2 && i + olen <= header);
        if (kind == 2 && olen == 4) {
            t->mss_option = 1;
            t->mss = be16(p + i + 2);
        }
        i += olen;
    }
}

static void phone(struct rhb_phone *p, const char *serial)
{
    memset(p, 0, sizeof *p);
    p->vid = 0x05ac;
    p->pid = 0x12a8;
    p->bus = 1;
    p->address = 2;
    p->config = 1;
    strcpy(p->serial, serial);
}

static void ipv6_local(uint8_t ip[16], uint8_t last)
{
    memset(ip, 0, 16);
    ip[0] = 0xfe;
    ip[1] = 0x80;
    ip[15] = last;
}

static void put16(uint8_t *p, size_t *n, uint16_t v)
{
    p[(*n)++] = (uint8_t)(v >> 8);
    p[(*n)++] = (uint8_t)v;
}

static void put_name(uint8_t *p, size_t *n, const char *name)
{
    size_t start = 0;
    for (size_t i = 0;; i++) {
        if (name[i] == '.' || name[i] == 0) {
            size_t l = i - start;
            assert(l && l < 64);
            p[(*n)++] = (uint8_t)l;
            memcpy(p + *n, name + start, l);
            *n += l;
            if (!name[i]) break;
            start = i + 1;
        }
    }
    p[(*n)++] = 0;
}

static size_t build_dns_query(uint8_t *p, uint16_t id, uint16_t qtype,
                              const char *name)
{
    memset(p, 0, 512);
    size_t n = 0;
    put16(p, &n, id);
    put16(p, &n, 0);
    put16(p, &n, 1);
    put16(p, &n, 0);
    put16(p, &n, 0);
    put16(p, &n, 0);
    put_name(p, &n, name);
    put16(p, &n, qtype);
    put16(p, &n, 1);
    return n;
}

static int contains(const uint8_t *hay, size_t hlen, const void *needle,
                    size_t nlen)
{
    const uint8_t *n = needle;
    if (!nlen || nlen > hlen) return 0;
    for (size_t i = 0; i + nlen <= hlen; i++)
        if (!memcmp(hay + i, n, nlen)) return 1;
    return 0;
}

static struct jr_ncm407 ncm;
static struct jr_net407 net;
static struct fake link;

static struct jr_ncm407_tcp_conn *conn_for_port(uint16_t remote_port)
{
    for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++)
        if (ncm.conns[i].active &&
            ncm.conns[i].remote_port == remote_port)
            return &ncm.conns[i];
    return NULL;
}

int main(void)
{
    struct jr_device_stream stream;
    memset(&stream, 0, sizeof stream);
    stream.ctx = &link;
    stream.receive = fake_receive;
    stream.send = fake_send;
    struct jr_ncm407_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.ctx = &link;
    cfg.stream = &stream;
    cfg.wake = fake_wake;
    assert(jr_ncm407_init(NULL, &cfg) < 0);
    assert(jr_ncm407_init(&ncm, NULL) < 0);
    cfg.time_ms = NULL;
    assert(jr_ncm407_init(&ncm, &cfg) < 0);
    cfg.time_ms = fake_time;
    struct jr_ncm407_config bad = cfg;
    bad.stream = NULL;
    assert(jr_ncm407_init(&ncm, &bad) < 0);
    bad = cfg;
    bad.time_ms = NULL;
    assert(jr_ncm407_init(&ncm, &bad) < 0);
    reset_fake(&link, &ncm);
    assert(jr_ncm407_init(&ncm, &cfg) == 0);
    assert(jr_ncm407_backend(&ncm) != NULL);
    assert(!jr_ncm407_active(&ncm) && ncm.mac[0] == 0);

    const struct jr_net407_backend *backend = jr_ncm407_backend(&ncm);
    assert(jr_net407_init(&net, backend) == 0);
    struct rhb_phone p;
    phone(&p, "ncm-iphone");
    struct rhb_ncm info;
    assert(jr_net407_ncm_prepare(&net, &p, "ncm0", &info) == 1);
    assert(jr_ncm407_active(&ncm));
    assert(!strcmp(info.ifname, "ncm0"));
    assert(!strcmp(ncm.ifname, "ncm0"));
    assert(ncm.mac[0] == 0x02 && !memcmp(ncm.mac, jr_net407_mac(&net), 6));

    /* CDC NCM control requests. */
    uint8_t setup[8] = {0xa1, 0x80, 0, 0, 0, 0, 28, 0};
    uint8_t reply[64];
    size_t used = 99;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1);
    assert(used == 28 && le16(reply) == 28);
    assert(le16(reply + 2) == 1);
    assert(le32(reply + 4) == 2048);
    assert(le32(reply + 16) == 2048);
    assert(le16(reply + 8) == 4 && le16(reply + 12) == 4);
    assert(le16(reply + 20) == 4 && le16(reply + 24) == 4);
    assert(le16(reply + 26) == 1);
    memset(setup, 0, sizeof setup);
    setup[0] = 0xa1; setup[1] = 0x85; setup[6] = 4;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1);
    assert(used == 4 && le32(reply) == 2048);
    setup[1] = 0x87; setup[6] = 2;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1);
    assert(used == 2 && le16(reply) == 1514);
    setup[1] = 0x89;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1);
    assert(used == 2 && le16(reply) == 0);
    memset(setup, 0, sizeof setup);
    setup[0] = 0x21; setup[1] = 0x84;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 1);
    setup[2] = 1;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == -1);
    memset(setup, 0, sizeof setup);
    setup[0] = 0x21; setup[1] = 0x86; setup[6] = 4;
    uint8_t size_data[4] = {0x0a, 0x06, 0x00, 0x00};
    assert(jr_ncm407_control(&ncm, setup, size_data, 4, NULL, 0,
                             &used) == 1);
    setup[0] = 0xa1; setup[1] = 0x85; setup[6] = 4;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1 && le32(reply) == 1546);
    setup[0] = 0x21; setup[1] = 0x86; setup[2] = 0x00; setup[3] = 0x08;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 1);
    setup[2] = 0x20; setup[3] = 0;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == -1);
    setup[2] = 0x00; setup[3] = 0x08;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 1);
    memset(setup, 0, sizeof setup);
    setup[0] = 0x21; setup[1] = 0x88; setup[6] = 2;
    uint8_t dgram[2] = {0xea, 0x05};
    assert(jr_ncm407_control(&ncm, setup, dgram, 2, NULL, 0, &used) == 1);
    setup[2] = 0xd0; setup[3] = 0x07;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == -1);
    memset(setup, 0, sizeof setup);
    setup[0] = 0x21; setup[1] = 0x8a;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 1);
    setup[2] = 1;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == -1);
    memset(setup, 0, sizeof setup);
    setup[0] = 0x21; setup[1] = 0x43; setup[2] = 0x0e;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 1);
    setup[0] = 0x01; setup[1] = 0x0b;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, NULL, 0, &used) == 0);

    /* NCM descriptors. */
    uint8_t desc[128];
    const uint8_t function_expected[76] = {
        8, 0x0b, 2, 2, 0x02, 0x0d, 0x01, 0,
        5, 0x24, 0x00, 0x10, 0x01,
        5, 0x24, 0x06, 2, 3,
        13, 0x24, 0x0f, 0, 0, 0, 0, 0, 0xea, 0x05, 0, 0, 0,
        6, 0x24, 0x1a, 0x00, 0x01, 0x00,
        9, 4, 2, 0, 1, 0x02, 0x0d, 0x01, 0,
        7, 5, 0x81, 0x03, 16, 0, 10,
        9, 4, 3, 0, 2, 0x0a, 0, 0, 0,
        7, 5, 0x82, 0x02, 0x00, 0x02, 0,
        7, 5, 0x02, 0x02, 0x00, 0x02, 0
    };
    assert(jr_ncm407_function_descriptor(desc, sizeof desc, 2, 3, 0x81,
                                         0x82, 0x02, 512) == 76);
    assert(!memcmp(desc, function_expected, 76));
    assert(jr_ncm407_function_descriptor(desc, 40, 2, 3, 0x81, 0x82,
                                         0x02, 512) == 0);
    assert(jr_ncm407_config_descriptor(desc, sizeof desc, 1, 2, 3, 0x81,
                                       0x82, 0x02, 512) == 85);
    assert(desc[0] == 9 && desc[1] == 2 && le16(desc + 2) == 85 &&
           desc[4] == 2 && desc[5] == 1 && desc[7] == 0x80);
    assert(!memcmp(desc + 9, function_expected, 76));
    assert(jr_ncm407_config_descriptor(desc, 80, 1, 2, 3, 0x81, 0x82,
                                       0x02, 512) == 0);

    /* ICMPv6 neighbour solicitation and echo reply through NCM NTB16. */
    const uint8_t peer_mac[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x11};
    uint8_t peer_ip[16];
    ipv6_local(peer_ip, 0x11);
    uint8_t frame[1536];
    clear_sent(&link);
    size_t flen = build_ns_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                                 ncm.ipv6);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) == 1);
    assert(link.sent_count == 1);
    struct ipv6_view v;
    parse_sent_ipv6(&link, 0, &v);
    assert(v.next == 58 && v.upper_len == 32);
    assert(!memcmp(v.dst_mac, peer_mac, 6));
    assert(!memcmp(v.src_mac, ncm.mac, 6));
    assert(!memcmp(v.dst, peer_ip, 16) && !memcmp(v.src, ncm.ipv6, 16));
    assert(v.upper[0] == 136 && v.upper[4] == 0x60);
    assert(!memcmp(v.upper + 8, ncm.ipv6, 16));
    assert(v.upper[24] == 2 && v.upper[25] == 1);
    assert(!memcmp(v.upper + 26, ncm.mac, 6));

    clear_sent(&link);
    const uint8_t echo_data[4] = {'P', 'I', 'N', 'G'};
    flen = build_echo_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                            echo_data, 8);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) == 1 && link.sent_count == 1);
    parse_sent_ipv6(&link, 0, &v);
    assert(v.next == 58 && v.upper_len == 8 && v.upper[0] == 129);
    assert(v.upper[4] == 0x12 && v.upper[5] == 0x34 &&
           v.upper[6] == 0x00 && v.upper[7] == 0x01);

    /* Partial NTB reassembly. */
    clear_sent(&link);
    link.chunk = 64;
    flen = build_ns_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                          ncm.ipv6);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) == 1 && link.sent_count == 1);
    link.chunk = 0;

    /* Multiple datagrams in one NTB. */
    clear_sent(&link);
    uint8_t two[3000];
    size_t l1 = build_ns_frame(two, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                               ncm.ipv6);
    size_t l2 = build_echo_frame(two + l1, peer_mac, ncm.mac, peer_ip,
                                 ncm.ipv6, echo_data, 8);
    const size_t two_lengths[2] = {l1, l2};
    queue_ntb_raw(&link, two, two_lengths, 2);
    assert(jr_ncm407_poll(&ncm, 0) == 1 && link.sent_count == 2);

    /* mDNS over UDP/5353 through the real backend. */
    const struct rhb_net *rhb = jr_net407_net(&net);
    const char *records[2] = {"model=Jarmin", "fw=4.07"};
    void *mdns = jr_net407_mdns_start(&net, "Jarmin", 8080, records, 2);
    assert(mdns);
    uint8_t dns_query[512];
    size_t qlen = build_dns_query(dns_query, 0x4142, 12,
                                  "_allplay._tcp.local");
    uint8_t mdns_mac[6] = {0x33, 0x33, 0, 0, 0, 0xfb};
    uint8_t mdns_ip[16];
    memset(mdns_ip, 0, 16);
    mdns_ip[0] = 0xff; mdns_ip[1] = 0x02; mdns_ip[15] = 0xfb;
    clear_sent(&link);
    flen = build_udp_frame(frame, peer_mac, mdns_mac, peer_ip, mdns_ip,
                           5353, 5353, dns_query, qlen);
    queue_frame(&link, frame, flen);
    assert(jr_net407_mdns_poll(&net, 10) == 1);
    assert(link.sent_count == 1);
    parse_sent_ipv6(&link, 0, &v);
    assert(v.next == 17 && v.upper_len > 12);
    assert(!memcmp(v.dst_mac, peer_mac, 6));
    assert(!memcmp(v.dst, peer_ip, 16));
    assert(be16(v.upper) == 5353 && be16(v.upper + 2) == 5353);
    assert(v.upper[8] == 0x41 && v.upper[9] == 0x42);
    assert(v.upper[10] == 0x84 && v.upper[11] == 0x00);
    assert(contains(v.upper + 8, v.upper_len - 8,
                    "\x06Jarmin\x08_allplay\x04_tcp\x05local", 27));

    /* Direct UDP socket receive/reply and timeout. */
    uint16_t bound = 0;
    void *udp = rhb->udp_bind(rhb->ctx, 9000, &bound);
    assert(udp && bound == 9000);
    assert(rhb->udp_bind(rhb->ctx, 9000, &bound) == NULL);
    clear_sent(&link);
    flen = build_udp_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                           40000, 9000, (const uint8_t *)"PING", 4);
    queue_frame(&link, frame, flen);
    uint8_t ubuf[64];
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 25) == 4 &&
           !memcmp(ubuf, "PING", 4));
    assert(rhb->udp_reply(rhb->ctx, udp, (const uint8_t *)"PONG", 4) == 1);
    assert(link.sent_count == 1);
    parse_sent_ipv6(&link, 0, &v);
    assert(v.next == 17 && be16(v.upper) == 9000 && be16(v.upper + 2) == 40000);
    assert(be16(v.upper + 4) == 12);
    assert(!memcmp(v.upper + 8, "PONG", 4));
    assert(!memcmp(v.dst_mac, peer_mac, 6) && !memcmp(v.dst, peer_ip, 16));
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 10) == 0);
    rhb->udp_close(rhb->ctx, udp);
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 0) == -1);
    rhb->udp_close(rhb->ctx, udp);

    /* TCP handshake, data, ACK and retransmission. */
    void *listener = rhb->tcp_listen(rhb->ctx, "::", 8080, &bound);
    assert(listener && bound == 8080);
    uint8_t peer2_mac[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x22};
    uint8_t peer2_ip[16];
    ipv6_local(peer2_ip, 0x22);
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40001, 8080, 1000, 0, 0x02, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    assert(link.sent_count == 1);
    struct tcp_view t;
    parse_sent_tcp(&link, 0, &t);
    assert(t.sport == 8080 && t.dport == 40001);
    assert(t.flags == 0x12 && t.ack == 1001);
    assert(t.mss_option && t.mss == 1024);
    uint32_t server_iss = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40001, 8080, 1001, server_iss + 1, 0x10, 4096,
                           NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn && link.sent_count == 0);
    uint8_t tbuf[64];
    assert(rhb->tcp_read(rhb->ctx, conn, tbuf, sizeof tbuf, 0) == 0);
    const uint8_t hello[5] = {'H', 'E', 'L', 'L', 'O'};
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40001, 8080, 1001, server_iss + 1, 0x18, 4096,
                           hello, 5);
    queue_frame(&link, frame, flen);
    clear_sent(&link);
    assert(rhb->tcp_read(rhb->ctx, conn, tbuf, sizeof tbuf, 25) == 5 &&
           !memcmp(tbuf, "HELLO", 5));
    assert(link.sent_count >= 1);
    parse_sent_tcp(&link, link.sent_count - 1, &t);
    assert(t.flags & 0x10 && t.ack == 1006 && t.payload_len == 0);
    assert(t.seq == server_iss + 1);

    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn, (const uint8_t *)"WORLD", 5) == 1);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.flags == 0x18 && t.seq == server_iss + 1 && t.ack == 1006);
    assert(t.payload_len == 5 && !memcmp(t.payload, "WORLD", 5));
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40001, 8080, 1006, server_iss + 6, 0x10, 4096,
                           NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);

    /* Unacknowledged data retransmits and then gives up boundedly. */
    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn, (const uint8_t *)"RETRY", 5) == 1);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.seq == server_iss + 6 && t.payload_len == 5 &&
           !memcmp(t.payload, "RETRY", 5));
    clear_sent(&link);
    link.now += 300;
    assert(jr_ncm407_poll(&ncm, 0) == 0);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.seq == server_iss + 6 && t.payload_len == 5);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40001, 8080, 1006, server_iss + 11, 0x10, 4096,
                           NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) == 1);
    clear_sent(&link);
    link.now += 300;
    assert(jr_ncm407_poll(&ncm, 0) == 0 && link.sent_count == 0);

    /* Bounded retransmission failure marks the connection closed. */
    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn, (const uint8_t *)"X", 1) == 1);
    clear_sent(&link);
    for (unsigned i = 0; i < 8; i++) {
        link.now += 300;
        (void)jr_ncm407_poll(&ncm, 0);
    }
    assert(link.sent_count <= 6);
    assert(rhb->tcp_read(rhb->ctx, conn, tbuf, sizeof tbuf, 0) == -1);
    rhb->tcp_close(rhb->ctx, conn);

    /* Graceful stop emits FIN and close is idempotent. */
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40002, 8080, 2000, 0, 0x02, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    parse_sent_tcp(&link, 0, &t);
    uint32_t iss2 = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40002, 8080, 2001, iss2 + 1, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn2 = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn2);
    rhb->tcp_stop(rhb->ctx, conn2);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.flags == 0x11 && t.seq == iss2 + 1 && t.ack == 2001);
    rhb->tcp_close(rhb->ctx, conn2);
    rhb->tcp_close(rhb->ctx, conn2);

    /* Peer FIN closes the read side after delivering data. */
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40003, 8080, 3000, 0, 0x02, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    parse_sent_tcp(&link, 0, &t);
    uint32_t iss3 = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40003, 8080, 3001, iss3 + 1, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn3 = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn3);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40003, 8080, 3001, iss3 + 1, 0x11, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    clear_sent(&link);
    assert(rhb->tcp_read(rhb->ctx, conn3, tbuf, sizeof tbuf, 25) == -1);
    assert(link.sent_count >= 1);
    parse_sent_tcp(&link, link.sent_count - 1, &t);
    assert((t.flags & 0x10) && t.ack == 3002);
    rhb->tcp_close(rhb->ctx, conn3);

    /* Zero advertised window pauses sending; a window update reopens it. */
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40004, 8080, 4000, 0, 0x02, 0, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    parse_sent_tcp(&link, 0, &t);
    uint32_t iss4 = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40004, 8080, 4001, iss4 + 1, 0x10, 0, NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn4 = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn4 && link.sent_count == 0);
    struct jr_ncm407_tcp_conn *c4 = conn_for_port(40004);
    assert(c4 && c4->peer_wnd == 0);
    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn4, (const uint8_t *)"PAUSED", 6) == 1);
    assert(link.sent_count == 0 && c4->tx_len == 6 && c4->tx_sent == 0);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40004, 8080, 4001, iss4 + 1, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);
    assert(link.sent_count >= 1 && c4->tx_sent == 6);
    parse_sent_tcp(&link, link.sent_count - 1, &t);
    assert(t.seq == iss4 + 1 && t.payload_len == 6 &&
           !memcmp(t.payload, "PAUSED", 6));
    rhb->tcp_close(rhb->ctx, conn4);

    /* Partial window send, reject an ACK beyond transmitted bytes, keep
     * queued data and send it after the valid partial ACK. */
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40005, 8080, 5000, 0, 0x02, 3, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    parse_sent_tcp(&link, 0, &t);
    uint32_t iss5 = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40005, 8080, 5001, iss5 + 1, 0x10, 3, NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn5 = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn5);
    struct jr_ncm407_tcp_conn *c5 = conn_for_port(40005);
    assert(c5 && c5->peer_wnd == 3);
    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn5, (const uint8_t *)"ABCDEF", 6) == 1);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.seq == iss5 + 1 && t.payload_len == 3 &&
           !memcmp(t.payload, "ABC", 3));
    assert(c5->tx_len == 6 && c5->tx_sent == 3);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40005, 8080, 5001, iss5 + 7, 0x10, 3, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);
    assert(c5->tx_len == 6 && c5->tx_sent == 3);
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40005, 8080, 5001, iss5 + 4, 0x10, 3, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);
    assert(link.sent_count == 1 && c5->tx_len == 3);
    parse_sent_tcp(&link, 0, &t);
    assert(t.seq == iss5 + 4 && t.payload_len == 3 &&
           !memcmp(t.payload, "DEF", 3));
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40005, 8080, 5001, iss5 + 7, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);
    assert(c5->tx_len == 0 && c5->tx_sent == 0);
    rhb->tcp_close(rhb->ctx, conn5);

    /* ACK sequence comparison handles 32-bit wraparound. */
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40006, 8080, 6000, 0, 0x02, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(rhb->tcp_accept(rhb->ctx, listener, 0) == NULL);
    parse_sent_tcp(&link, 0, &t);
    uint32_t iss6 = t.seq;
    clear_sent(&link);
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40006, 8080, 6001, iss6 + 1, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    void *conn6 = rhb->tcp_accept(rhb->ctx, listener, 10);
    assert(conn6);
    struct jr_ncm407_tcp_conn *c6 = conn_for_port(40006);
    assert(c6);
    c6->snd_una = 0xfffffffeu;
    c6->snd_nxt = 0xfffffffeu;
    c6->tx_len = 0;
    c6->tx_sent = 0;
    clear_sent(&link);
    assert(rhb->tcp_write(rhb->ctx, conn6, (const uint8_t *)"WRAP", 4) == 1);
    assert(link.sent_count == 1);
    parse_sent_tcp(&link, 0, &t);
    assert(t.seq == 0xfffffffeu && t.payload_len == 4 &&
           !memcmp(t.payload, "WRAP", 4));
    flen = build_tcp_frame(frame, peer2_mac, ncm.mac, peer2_ip, ncm.ipv6,
                           40006, 8080, 6001, 2u, 0x10, 4096, NULL, 0);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) >= 0);
    assert(c6->tx_len == 0 && c6->tx_sent == 0 && c6->snd_una == 2u);
    rhb->tcp_close(rhb->ctx, conn6);

    /* Abort wakes a blocked accept instead of waiting for its timeout. */
    int wakes = link.wake_calls;
    link.now = 5000;
    link.on_idle = abort_hook;
    assert(rhb->tcp_accept(rhb->ctx, listener, 5000) == NULL);
    assert(link.wake_calls > wakes);
    assert(link.now <= 5025);
    assert(!jr_ncm407_active(&ncm));
    assert(rhb->udp_bind(rhb->ctx, 9100, &bound) == NULL);
    rhb->tcp_close(rhb->ctx, listener);

    /* Faulted stream recovers and safe rebind has no stale socket data. */
    link.on_idle = NULL;
    assert(jr_net407_ncm_prepare(&net, &p, "ncm1", &info) == 1);
    assert(strcmp(info.ifname, "ncm1") == 0);
    assert(jr_ncm407_active(&ncm) && ncm.aborted == 0);
    link.fault = 1;
    assert(jr_ncm407_poll(&ncm, 0) == -1);
    link.fault = 0;
    assert(jr_ncm407_poll(&ncm, 0) == 0);
    udp = rhb->udp_bind(rhb->ctx, 9000, &bound);
    assert(udp);
    clear_sent(&link);
    flen = build_udp_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                           40000, 9000, (const uint8_t *)"STALE", 5);
    queue_frame(&link, frame, flen);
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 25) == 5 &&
           !memcmp(ubuf, "STALE", 5));
    clear_sent(&link);
    flen = build_udp_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                           40000, 9000, (const uint8_t *)"OLD!!", 5);
    queue_frame(&link, frame, flen);
    assert(jr_ncm407_poll(&ncm, 0) == 1);
    assert(jr_net407_ncm_prepare(&net, &p, "ncm2", &info) == 1);
    udp = rhb->udp_bind(rhb->ctx, 9000, &bound);
    assert(udp);
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 10) == 0);

    /* Send failure and mDNS cleanup during shutdown. */
    clear_sent(&link);
    flen = build_udp_frame(frame, peer_mac, ncm.mac, peer_ip, ncm.ipv6,
                           40000, 9000, (const uint8_t *)"PING", 4);
    queue_frame(&link, frame, flen);
    assert(rhb->udp_recv(rhb->ctx, udp, ubuf, sizeof ubuf, 25) == 4);
    link.send_fail = 1;
    assert(rhb->udp_reply(rhb->ctx, udp, (const uint8_t *)"PONG", 4) == 0);
    link.send_fail = 0;
    const char *records2[1] = {"model=Jarmin"};
    mdns = jr_net407_mdns_start(&net, "Jarmin", 8080, records2, 1);
    assert(mdns);
    jr_net407_shutdown(&net);
    assert(!net.active && !jr_ncm407_active(&ncm));
    assert(!strcmp(ncm.ifname, "") && ncm.aborted == 1);
    jr_net407_shutdown(&net);
    assert(jr_net407_mdns_start(&net, "Jarmin", 8080, records2, 1) == NULL);
    memset(setup, 0, sizeof setup);
    setup[0] = 0xa1; setup[1] = 0x80; setup[6] = 28;
    assert(jr_ncm407_control(&ncm, setup, NULL, 0, reply, sizeof reply,
                             &used) == 1 && le16(reply) == 28);

    puts("PASS ncm407: NTB16, control/descriptors, IPv6/NDP, UDP/mDNS, "
         "TCP, abort/wake and safe shutdown");
    return 0;
}
