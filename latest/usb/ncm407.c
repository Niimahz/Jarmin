#include "ncm407.h"

enum {
    JR_NCM407_SLICE_MS = 20,
    JR_NCM407_RETRY_MS = 250,
    JR_NCM407_RETRY_LIMIT = 5,
    JR_NCM407_WRITE_MS = 1000,
    JR_NCM407_PEER_MSS = 536,
    JR_NCM407_LOCAL_MSS_MAX = 1024
};

enum {
    JR_NCM407_TCP_SYN_RCVD = 1,
    JR_NCM407_TCP_ESTABLISHED = 2,
    JR_NCM407_TCP_CLOSE_WAIT = 3,
    JR_NCM407_TCP_FIN_WAIT = 4,
    JR_NCM407_TCP_CLOSED = 5
};

enum {
    JR_NCM407_TCP_FIN = 0x01,
    JR_NCM407_TCP_SYN = 0x02,
    JR_NCM407_TCP_RST = 0x04,
    JR_NCM407_TCP_PSH = 0x08,
    JR_NCM407_TCP_ACK = 0x10
};

enum {
    JR_NCM407_NTH_SIGNATURE = 0x484D434Eu,
    JR_NCM407_NDP_SIGNATURE = 0x304D434Eu
};

static void tcp_fail_conn(struct jr_ncm407_tcp_conn *);

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void copy_bytes(uint8_t *dst, const uint8_t *src, size_t n)
{
    for (size_t i = 0; i < n; i++) dst[i] = src[i];
}

static int same_bytes(const uint8_t *a, const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

static size_t text_length(const char *s)
{
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

static uint16_t get_le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t get_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t get_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | (uint32_t)p[3];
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

static uint32_t now_ms(struct jr_ncm407 *d)
{
    return d->cfg.time_ms ? d->cfg.time_ms(d->cfg.ctx) : 0;
}

/* ---- checksums ---- */

static uint32_t sum_bytes(uint32_t sum, const uint8_t *p, size_t n)
{
    size_t i = 0;
    while (i + 1 < n) {
        sum += (uint32_t)(((uint16_t)p[i] << 8) | p[i + 1]);
        i += 2;
    }
    if (i < n) sum += (uint32_t)((uint16_t)p[i] << 8);
    return sum;
}

static uint16_t sum_finish(uint32_t sum)
{
    while (sum >> 16) sum = (sum & 0xffffu) + (sum >> 16);
    return (uint16_t)(~sum & 0xffffu);
}

static void pseudo_header(uint8_t out[40], const uint8_t src[16],
                          const uint8_t dst[16], uint32_t len, uint8_t next)
{
    copy_bytes(out, src, 16);
    copy_bytes(out + 16, dst, 16);
    out[32] = (uint8_t)(len >> 24);
    out[33] = (uint8_t)(len >> 16);
    out[34] = (uint8_t)(len >> 8);
    out[35] = (uint8_t)len;
    out[36] = 0;
    out[37] = 0;
    out[38] = 0;
    out[39] = next;
}

static uint16_t transport_checksum(const uint8_t src[16],
                                   const uint8_t dst[16], uint8_t next,
                                   const uint8_t *payload, size_t len)
{
    uint8_t ph[40];
    pseudo_header(ph, src, dst, (uint32_t)len, next);
    uint32_t sum = sum_bytes(0, ph, 40);
    sum = sum_bytes(sum, payload, len);
    return sum_finish(sum);
}

static int verify_checksum(const uint8_t src[16], const uint8_t dst[16],
                           uint8_t next, const uint8_t *payload, size_t len)
{
    return transport_checksum(src, dst, next, payload, len) == 0;
}

/* ---- interface addressing and neighbours ---- */

static void mac_to_ipv6(const uint8_t mac[6], uint8_t ip[16])
{
    clear_bytes(ip, 16);
    ip[0] = 0xfe;
    ip[1] = 0x80;
    ip[8] = (uint8_t)(mac[0] ^ 0x02u);
    ip[9] = mac[1];
    ip[10] = mac[2];
    ip[11] = 0xff;
    ip[12] = 0xfe;
    ip[13] = mac[3];
    ip[14] = mac[4];
    ip[15] = mac[5];
}

static int ipv6_unspecified(const uint8_t ip[16])
{
    for (unsigned i = 0; i < 16; i++)
        if (ip[i]) return 0;
    return 1;
}

static int ipv6_multicast(const uint8_t ip[16])
{
    return ip[0] == 0xff;
}

static void multicast_mac(const uint8_t ip[16], uint8_t mac[6])
{
    mac[0] = 0x33;
    mac[1] = 0x33;
    mac[2] = ip[12];
    mac[3] = ip[13];
    mac[4] = ip[14];
    mac[5] = ip[15];
}

static struct jr_ncm407_neighbor *neighbor_find(struct jr_ncm407 *d,
                                                const uint8_t ip[16])
{
    for (unsigned i = 0; i < JR_NCM407_NEIGHBORS; i++) {
        struct jr_ncm407_neighbor *n = &d->neighbors[i];
        if (n->valid && same_bytes(n->ip, ip, 16)) return n;
    }
    return NULL;
}

static void neighbor_learn(struct jr_ncm407 *d, const uint8_t ip[16],
                           const uint8_t mac[6])
{
    if (!d || !ip || !mac || ipv6_unspecified(ip) ||
        ipv6_multicast(ip) || same_bytes(ip, d->ipv6, 16)) return;
    struct jr_ncm407_neighbor *n = neighbor_find(d, ip);
    if (!n) {
        for (unsigned i = 0; i < JR_NCM407_NEIGHBORS; i++) {
            if (!d->neighbors[i].valid) {
                n = &d->neighbors[i];
                break;
            }
        }
        if (!n) {
            n = &d->neighbors[d->neighbor_next &
                               (JR_NCM407_NEIGHBORS - 1u)];
            d->neighbor_next++;
        }
        n->valid = 1;
        copy_bytes(n->ip, ip, 16);
    }
    copy_bytes(n->mac, mac, 6);
}

/* ---- NCM NTB16 transport ---- */

static int ncm_send_frame(struct jr_ncm407 *d, const uint8_t *frame,
                          size_t len)
{
    if (!d || !d->initialized || !d->active || d->aborted ||
        !frame || !len) return 0;
    if (len > JR_NCM407_FRAME_MAX || len > d->max_datagram_size) return 0;
    size_t block = 28u + len;
    if (block > JR_NCM407_NTB_MAX || block > d->ntb_in_size) return 0;
    uint8_t *b = d->tx_ntb;
    put_le32(b, JR_NCM407_NTH_SIGNATURE);
    put_le16(b + 4, 12);
    put_le16(b + 6, d->tx_seq);
    put_le16(b + 8, (uint16_t)block);
    put_le16(b + 10, 12);
    put_le32(b + 12, JR_NCM407_NDP_SIGNATURE);
    put_le16(b + 16, 16);
    put_le16(b + 18, 0);
    put_le16(b + 20, 28);
    put_le16(b + 22, (uint16_t)len);
    put_le16(b + 24, 0);
    put_le16(b + 26, 0);
    copy_bytes(b + 28, frame, len);
    size_t done = 0;
    int rc = d->cfg.stream->send(d->cfg.stream->ctx, b, block, &done);
    if (rc != 0 || done != block) return 0;
    d->tx_seq++;
    d->tx_ntbs++;
    d->tx_frames++;
    return 1;
}

static uint8_t *frame_begin(struct jr_ncm407 *d, const uint8_t dst_ip[16],
                            const uint8_t *dst_mac, uint8_t next,
                            size_t payload_len, uint8_t hop_limit)
{
    if (14u + 40u + payload_len > JR_NCM407_FRAME_MAX) return NULL;
    if (14u + 40u + payload_len > d->max_datagram_size) return NULL;
    uint8_t *f = d->tx_frame;
    uint8_t mapped[6];
    if (dst_mac) {
        copy_bytes(f, dst_mac, 6);
    } else if (ipv6_multicast(dst_ip)) {
        multicast_mac(dst_ip, mapped);
        copy_bytes(f, mapped, 6);
    } else {
        return NULL;
    }
    copy_bytes(f + 6, d->mac, 6);
    put_be16(f + 12, 0x86dd);
    uint8_t *ip = f + 14;
    clear_bytes(ip, 40);
    ip[0] = 0x60;
    put_be16(ip + 4, (uint16_t)payload_len);
    ip[6] = next;
    ip[7] = hop_limit;
    copy_bytes(ip + 8, d->ipv6, 16);
    copy_bytes(ip + 24, dst_ip, 16);
    return f + 54;
}

static int frame_send(struct jr_ncm407 *d, size_t payload_len)
{
    size_t total = 54u + payload_len;
    if (total < 60u) {
        clear_bytes(d->tx_frame + total, 60u - total);
        total = 60u;
    }
    return ncm_send_frame(d, d->tx_frame, total);
}

/* ---- ICMPv6 ---- */

static int send_icmpv6_neighbor_advertisement(struct jr_ncm407 *d,
                                              const uint8_t dst_ip[16],
                                              const uint8_t *dst_mac,
                                              int solicited)
{
    uint8_t *p = frame_begin(d, dst_ip, dst_mac, 58, 32, 255);
    if (!p) return 0;
    clear_bytes(p, 32);
    p[0] = 136;
    p[4] = solicited ? 0x60 : 0;
    copy_bytes(p + 8, d->ipv6, 16);
    p[24] = 2;
    p[25] = 1;
    copy_bytes(p + 26, d->mac, 6);
    uint16_t csum = transport_checksum(d->ipv6, dst_ip, 58, p, 32);
    put_be16(p + 2, csum);
    return frame_send(d, 32);
}

static void icmpv6_input(struct jr_ncm407 *d, const uint8_t src[16],
                         const uint8_t dst[16], const uint8_t src_mac[6],
                         const uint8_t *p, size_t len)
{
    (void)dst;
    if (len < 4 || !verify_checksum(src, dst, 58, p, len)) return;
    uint8_t type = p[0];
    if (type == 135) { /* Neighbor Solicitation */
        if (len < 24) return;
        const uint8_t *target = p + 8;
        if (!same_bytes(target, d->ipv6, 16)) return;
        for (size_t i = 24; i + 2 <= len;) {
            uint8_t opt_len = p[i + 1];
            if (!opt_len) break;
            size_t bytes = (size_t)opt_len * 8u;
            if (i + bytes > len) break;
            if (p[i] == 1 && bytes >= 8)
                neighbor_learn(d, src, p + i + 2);
            i += bytes;
        }
        uint8_t reply_ip[16];
        const uint8_t *reply_mac = src_mac;
        int solicited = !ipv6_unspecified(src);
        if (solicited) {
            copy_bytes(reply_ip, src, 16);
        } else {
            clear_bytes(reply_ip, 16);
            reply_ip[0] = 0xff;
            reply_ip[1] = 0x02;
            reply_ip[15] = 0x01;
            reply_mac = NULL;
        }
        send_icmpv6_neighbor_advertisement(d, reply_ip, reply_mac, solicited);
        return;
    }
    if (type == 136) { /* Neighbor Advertisement */
        if (len < 24) return;
        for (size_t i = 24; i + 2 <= len;) {
            uint8_t opt_len = p[i + 1];
            if (!opt_len) break;
            size_t bytes = (size_t)opt_len * 8u;
            if (i + bytes > len) break;
            if (p[i] == 2 && bytes >= 8) neighbor_learn(d, p + 8, p + i + 2);
            i += bytes;
        }
        return;
    }
    if (type == 128 && len >= 8) { /* Echo Request */
        if (len > JR_NCM407_FRAME_MAX - 54u) return;
        uint8_t *reply = frame_begin(d, src, src_mac, 58, len, 64);
        if (!reply) return;
        copy_bytes(reply, p, len);
        reply[0] = 129;
        reply[2] = 0;
        reply[3] = 0;
        uint16_t csum = transport_checksum(d->ipv6, src, 58, reply, len);
        put_be16(reply + 2, csum);
        frame_send(d, len);
    }
}

/* ---- UDP ---- */

static struct jr_ncm407_udp *udp_for_port(struct jr_ncm407 *d, uint16_t port)
{
    for (unsigned i = 0; i < JR_NCM407_UDP_SOCKETS; i++) {
        struct jr_ncm407_udp *s = &d->udp[i];
        if (s->active && !s->closed && s->port == port) return s;
    }
    return NULL;
}

static void udp_queue_packet(struct jr_ncm407_udp *s, const uint8_t src[16],
                             const uint8_t mac[6], uint16_t src_port,
                             const uint8_t *data, size_t len)
{
    copy_bytes(s->last_src, src, 16);
    copy_bytes(s->last_mac, mac, 6);
    s->last_port = src_port;
    s->have_last = 1;
    if (len > JR_NCM407_UDP_PAYLOAD) len = JR_NCM407_UDP_PAYLOAD;
    if (s->count == JR_NCM407_UDP_QUEUE) {
        s->head = (s->head + 1u) & (JR_NCM407_UDP_QUEUE - 1u);
        s->count--;
    }
    unsigned slot = (s->head + s->count) & (JR_NCM407_UDP_QUEUE - 1u);
    struct jr_ncm407_udp_packet *pkt = &s->queue[slot];
    copy_bytes(pkt->data, data, len);
    pkt->len = (uint16_t)len;
    pkt->src_port = src_port;
    copy_bytes(pkt->src, src, 16);
    copy_bytes(pkt->mac, mac, 6);
    s->count++;
    if (s->count > JR_NCM407_UDP_QUEUE) s->count = JR_NCM407_UDP_QUEUE;
}

static void udp_input(struct jr_ncm407 *d, const uint8_t src[16],
                      const uint8_t dst[16], const uint8_t src_mac[6],
                      const uint8_t *p, size_t len)
{
    if (len < 8) return;
    uint16_t src_port = get_be16(p);
    uint16_t dst_port = get_be16(p + 2);
    uint16_t ulen = get_be16(p + 4);
    uint16_t csum = get_be16(p + 6);
    if (ulen < 8 || ulen > len) return;
    if (csum && !verify_checksum(src, dst, 17, p, ulen)) return;
    struct jr_ncm407_udp *s = udp_for_port(d, dst_port);
    if (!s || s->stopped) return;
    udp_queue_packet(s, src, src_mac, src_port, p + 8, (size_t)ulen - 8u);
    d->udp_rx++;
}

static int udp_send_reply(struct jr_ncm407 *d, struct jr_ncm407_udp *s,
                          const uint8_t *data, size_t len)
{
    if (!s || !s->active || s->closed || s->stopped || !s->have_last ||
        !s->last_port || (!data && len)) return 0;
    size_t total = 8u + len;
    size_t frame_total = 54u + total;
    if (frame_total > JR_NCM407_FRAME_MAX ||
        frame_total > d->max_datagram_size) return 0;
    uint8_t *p = frame_begin(d, s->last_src, s->last_mac, 17, total,
                             s->port == 5353 ? 255 : 64);
    if (!p) return 0;
    put_be16(p, s->port);
    put_be16(p + 2, s->last_port);
    put_be16(p + 4, (uint16_t)total);
    put_be16(p + 6, 0);
    copy_bytes(p + 8, data, len);
    uint16_t csum = transport_checksum(d->ipv6, s->last_src, 17, p, total);
    if (!csum) csum = 0xffff;
    put_be16(p + 6, csum);
    return frame_send(d, total);
}

/* ---- TCP output ---- */

static uint16_t tcp_local_mss(const struct jr_ncm407 *d)
{
    uint16_t mss = JR_NCM407_LOCAL_MSS_MAX;
    if (d->max_datagram_size > 74u) {
        uint16_t candidate = (uint16_t)(d->max_datagram_size - 74u);
        if (candidate < mss) mss = candidate;
    }
    if (mss < 128) mss = 128;
    if (mss > JR_NCM407_TCP_BUFFER) mss = JR_NCM407_TCP_BUFFER;
    return mss;
}

static int send_tcp_packet(struct jr_ncm407 *d, const uint8_t dst_ip[16],
                           const uint8_t dst_mac[6], uint16_t local_port,
                           uint16_t remote_port, uint32_t seq, uint32_t ack,
                           uint8_t flags, uint16_t window,
                           const uint8_t *payload, size_t payload_len,
                           uint16_t mss_option)
{
    size_t header = 20u + (mss_option ? 4u : 0u);
    size_t total = header + payload_len;
    uint8_t *p = frame_begin(d, dst_ip, dst_mac, 6, total, 64);
    if (!p) return 0;
    put_be16(p, local_port);
    put_be16(p + 2, remote_port);
    put_be32(p + 4, seq);
    put_be32(p + 8, ack);
    p[12] = (uint8_t)((header >> 2) << 4);
    p[13] = flags;
    put_be16(p + 14, window);
    put_be16(p + 16, 0);
    put_be16(p + 18, 0);
    if (mss_option) {
        p[20] = 2;
        p[21] = 4;
        put_be16(p + 22, mss_option);
    }
    if (payload_len) copy_bytes(p + header, payload, payload_len);
    uint16_t csum = transport_checksum(d->ipv6, dst_ip, 6, p, total);
    put_be16(p + 16, csum);
    return frame_send(d, total);
}

static uint16_t tcp_window(const struct jr_ncm407_tcp_conn *c)
{
    size_t free_bytes = JR_NCM407_TCP_BUFFER > c->rx_len ?
        JR_NCM407_TCP_BUFFER - c->rx_len : 0;
    if (free_bytes > 65535u) free_bytes = 65535u;
    return (uint16_t)free_bytes;
}

static int tcp_send_ack(struct jr_ncm407 *d, struct jr_ncm407_tcp_conn *c)
{
    return send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                           c->remote_port, c->snd_nxt, c->rcv_nxt,
                           JR_NCM407_TCP_ACK, tcp_window(c), NULL, 0, 0);
}

static int tcp_flush(struct jr_ncm407 *d, struct jr_ncm407_tcp_conn *c)
{
    if (c->state != JR_NCM407_TCP_ESTABLISHED &&
        c->state != JR_NCM407_TCP_CLOSE_WAIT &&
        c->state != JR_NCM407_TCP_FIN_WAIT) return 0;
    uint16_t mss = c->mss ? c->mss : tcp_local_mss(d);
    while (c->tx_sent < c->tx_len) {
        size_t in_flight = c->tx_sent;
        size_t room = c->peer_wnd > in_flight ?
            (size_t)c->peer_wnd - in_flight : 0;
        if (!room) break;
        size_t chunk = c->tx_len - c->tx_sent;
        if (chunk > mss) chunk = mss;
        if (chunk > room) chunk = room;
        uint32_t seq = c->snd_una + (uint32_t)c->tx_sent;
        if (!send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                             c->remote_port, seq, c->rcv_nxt,
                             JR_NCM407_TCP_ACK | JR_NCM407_TCP_PSH,
                             tcp_window(c), c->tx_buf + c->tx_sent, chunk,
                             0)) return 0;
        c->tx_sent += chunk;
        c->snd_nxt = c->snd_una + (uint32_t)c->tx_sent;
        c->last_tx_ms = now_ms(d);
        c->retries = 0;
    }
    if (c->fin_pending && !c->fin_sent && c->tx_sent == c->tx_len) {
        uint32_t seq = c->snd_una + (uint32_t)c->tx_len;
        if (!send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                             c->remote_port, seq, c->rcv_nxt,
                             JR_NCM407_TCP_FIN | JR_NCM407_TCP_ACK,
                             tcp_window(c), NULL, 0, 0)) return 0;
        c->fin_sent = 1;
        c->snd_nxt = seq + 1u;
        c->last_tx_ms = now_ms(d);
        c->retries = 0;
        if (c->state == JR_NCM407_TCP_ESTABLISHED ||
            c->state == JR_NCM407_TCP_CLOSE_WAIT)
            c->state = JR_NCM407_TCP_FIN_WAIT;
    }
    return 1;
}

static void tcp_send_rst(struct jr_ncm407 *d, const uint8_t dst_ip[16],
                         const uint8_t dst_mac[6], uint16_t local_port,
                         uint16_t remote_port, uint32_t seq, uint32_t ack,
                         int with_ack)
{
    uint8_t flags = with_ack ? (uint8_t)(JR_NCM407_TCP_RST | JR_NCM407_TCP_ACK) :
        (uint8_t)JR_NCM407_TCP_RST;
    send_tcp_packet(d, dst_ip, dst_mac, local_port, remote_port, seq, ack,
                    flags, 0, NULL, 0, 0);
}

/* ---- TCP input ---- */

static uint16_t parse_mss_option(const uint8_t *p, size_t start, size_t len)
{
    size_t i = start;
    while (i < len) {
        uint8_t kind = p[i];
        if (kind == 0) break;
        if (kind == 1) {
            i++;
            continue;
        }
        if (i + 1 >= len) break;
        uint8_t olen = p[i + 1];
        if (olen < 2 || i + olen > len) break;
        if (kind == 2 && olen == 4) {
            uint16_t mss = get_be16(p + i + 2);
            return mss ? mss : JR_NCM407_PEER_MSS;
        }
        i += olen;
    }
    return JR_NCM407_PEER_MSS;
}

static struct jr_ncm407_tcp_conn *conn_for_tuple(
    struct jr_ncm407 *d, const uint8_t remote[16], uint16_t local_port,
    uint16_t remote_port)
{
    for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
        struct jr_ncm407_tcp_conn *c = &d->conns[i];
        if (!c->active) continue;
        if (c->local_port != local_port || c->remote_port != remote_port)
            continue;
        if (!same_bytes(c->remote, remote, 16)) continue;
        return c;
    }
    return NULL;
}

static struct jr_ncm407_tcp_listener *listener_for_port(
    struct jr_ncm407 *d, uint16_t port)
{
    for (unsigned i = 0; i < JR_NCM407_TCP_LISTENERS; i++) {
        struct jr_ncm407_tcp_listener *l = &d->listeners[i];
        if (l->active && !l->stopped && l->port == port) return l;
    }
    return NULL;
}

static uint32_t next_iss(struct jr_ncm407 *d)
{
    d->iss_counter += 0x00100001u;
    if (!d->iss_counter) d->iss_counter = 0x10203041u;
    return d->iss_counter;
}

static void tcp_input(struct jr_ncm407 *d, const uint8_t src[16],
                      const uint8_t dst[16], const uint8_t src_mac[6],
                      const uint8_t *p, size_t len)
{
    if (len < 20 || !verify_checksum(src, dst, 6, p, len)) return;
    uint8_t data_offset = (uint8_t)((p[12] >> 4) * 4u);
    if (data_offset < 20 || data_offset > len) return;
    uint16_t src_port = get_be16(p);
    uint16_t dst_port = get_be16(p + 2);
    uint32_t seq = get_be32(p + 4);
    uint32_t ack = get_be32(p + 8);
    uint8_t flags = p[13];
    uint16_t window = get_be16(p + 14);
    size_t payload_len = len - data_offset;
    const uint8_t *payload = p + data_offset;
    uint32_t now = now_ms(d);

    struct jr_ncm407_tcp_conn *c =
        conn_for_tuple(d, src, dst_port, src_port);
    if (!c) {
        if ((flags & JR_NCM407_TCP_SYN) && !(flags & JR_NCM407_TCP_ACK)) {
            struct jr_ncm407_tcp_listener *l =
                listener_for_port(d, dst_port);
            if (!l) {
                tcp_send_rst(d, src, src_mac, dst_port, src_port, 0,
                             seq + 1u, 1);
                return;
            }
            struct jr_ncm407_tcp_conn *slot = NULL;
            for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
                if (!d->conns[i].active) {
                    slot = &d->conns[i];
                    break;
                }
            }
            if (!slot) {
                tcp_send_rst(d, src, src_mac, dst_port, src_port, 0,
                             seq + 1u, 1);
                return;
            }
            clear_bytes(slot, sizeof *slot);
            slot->active = 1;
            slot->state = JR_NCM407_TCP_SYN_RCVD;
            slot->local_port = dst_port;
            slot->remote_port = src_port;
            copy_bytes(slot->remote, src, 16);
            copy_bytes(slot->remote_mac, src_mac, 6);
            slot->owner = l;
            slot->rcv_nxt = seq + 1u;
            uint16_t peer_mss = parse_mss_option(p, 20, data_offset);
            if (peer_mss < 128) peer_mss = 128;
            uint16_t local_mss = tcp_local_mss(d);
            slot->mss = peer_mss < local_mss ? peer_mss : local_mss;
            slot->peer_wnd = window ? window : 65535;
            uint32_t iss = next_iss(d);
            slot->snd_una = iss;
            slot->snd_nxt = iss + 1u;
            slot->last_tx_ms = now;
            send_tcp_packet(d, slot->remote, slot->remote_mac,
                            slot->local_port, slot->remote_port, iss,
                            slot->rcv_nxt,
                            JR_NCM407_TCP_SYN | JR_NCM407_TCP_ACK,
                            tcp_window(slot), NULL, 0, local_mss);
            return;
        }
        if (!(flags & JR_NCM407_TCP_RST)) {
            if (flags & JR_NCM407_TCP_ACK)
                tcp_send_rst(d, src, src_mac, dst_port, src_port, ack, 0,
                             0);
            else
                tcp_send_rst(d, src, src_mac, dst_port, src_port, 0,
                             seq + (uint32_t)payload_len +
                             ((flags & JR_NCM407_TCP_SYN) ? 1u : 0u) +
                             ((flags & JR_NCM407_TCP_FIN) ? 1u : 0u), 1);
        }
        return;
    }

    if (flags & JR_NCM407_TCP_RST) {
        tcp_fail_conn(c);
        return;
    }

    if (c->state == JR_NCM407_TCP_SYN_RCVD) {
        if ((flags & JR_NCM407_TCP_SYN) && !(flags & JR_NCM407_TCP_ACK)) {
            send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                            c->remote_port, c->snd_una, c->rcv_nxt,
                            JR_NCM407_TCP_SYN | JR_NCM407_TCP_ACK,
                            tcp_window(c), NULL, 0, tcp_local_mss(d));
            return;
        }
        if (!(flags & JR_NCM407_TCP_ACK) || ack != c->snd_nxt ||
            seq != c->rcv_nxt) return;
        c->state = JR_NCM407_TCP_ESTABLISHED;
        c->snd_una = ack;
        c->snd_nxt = ack;
        c->peer_wnd = window ? window : 65535;
        c->retries = 0;
        c->last_tx_ms = now;
    } else if (c->state == JR_NCM407_TCP_ESTABLISHED ||
               c->state == JR_NCM407_TCP_CLOSE_WAIT ||
               c->state == JR_NCM407_TCP_FIN_WAIT) {
        if (flags & JR_NCM407_TCP_ACK) {
            uint32_t max_ack = c->snd_una + (uint32_t)c->tx_len +
                (c->fin_sent ? 1u : 0u);
            if (ack > c->snd_una && ack <= max_ack) {
                uint32_t delta = ack - c->snd_una;
                size_t data_delta = delta;
                if (data_delta > c->tx_len) data_delta = c->tx_len;
                for (size_t i = data_delta; i < c->tx_len; i++)
                    c->tx_buf[i - data_delta] = c->tx_buf[i];
                c->tx_len -= data_delta;
                c->tx_sent = c->tx_sent > data_delta ?
                    c->tx_sent - data_delta : 0;
                c->snd_una += data_delta;
                if (delta > data_delta && c->fin_sent) {
                    c->fin_sent = 0;
                    c->fin_pending = 0;
                    c->state = JR_NCM407_TCP_CLOSED;
                }
                c->snd_nxt = c->snd_una + (uint32_t)c->tx_sent +
                    (c->fin_sent ? 1u : 0u);
                c->retries = 0;
                c->last_tx_ms = now;
            }
            c->peer_wnd = window;
        }
        if (c->state == JR_NCM407_TCP_CLOSED) return;
    } else {
        return;
    }

    int need_ack = 0;
    if ((c->state == JR_NCM407_TCP_ESTABLISHED ||
         c->state == JR_NCM407_TCP_CLOSE_WAIT ||
         c->state == JR_NCM407_TCP_FIN_WAIT) && payload_len) {
        if (seq == c->rcv_nxt) {
            size_t free_bytes = JR_NCM407_TCP_BUFFER - c->rx_len;
            size_t take = payload_len < free_bytes ? payload_len : free_bytes;
            if (take) {
                copy_bytes(c->rx_buf + c->rx_len, payload, take);
                c->rx_len += take;
                c->rcv_nxt += (uint32_t)take;
            }
            need_ack = 1;
        } else if (seq < c->rcv_nxt) {
            uint32_t overlap = c->rcv_nxt - seq;
            if (overlap < payload_len) {
                size_t rest = payload_len - overlap;
                size_t free_bytes = JR_NCM407_TCP_BUFFER - c->rx_len;
                size_t take = rest < free_bytes ? rest : free_bytes;
                if (take) {
                    copy_bytes(c->rx_buf + c->rx_len,
                               payload + overlap, take);
                    c->rx_len += take;
                    c->rcv_nxt += (uint32_t)take;
                }
            }
            need_ack = 1;
        } else {
            need_ack = 1;
        }
    }
    if (flags & JR_NCM407_TCP_FIN) {
        uint32_t end_seq = seq + (uint32_t)payload_len;
        if (end_seq == c->rcv_nxt) {
            c->rcv_nxt++;
            c->peer_closed = 1;
            if (c->state == JR_NCM407_TCP_ESTABLISHED)
                c->state = JR_NCM407_TCP_CLOSE_WAIT;
            else if (c->state == JR_NCM407_TCP_FIN_WAIT)
                c->state = JR_NCM407_TCP_CLOSED;
            need_ack = 1;
        }
    }
    if (need_ack) tcp_send_ack(d, c);
    if (c->state == JR_NCM407_TCP_ESTABLISHED ||
        c->state == JR_NCM407_TCP_CLOSE_WAIT)
        tcp_flush(d, c);
    d->tcp_rx++;
}

/* ---- receiver demux ---- */

static void ipv6_input(struct jr_ncm407 *d, const uint8_t src_mac[6],
                       const uint8_t *p, size_t len)
{
    if (len < 40 || (p[0] >> 4) != 6) return;
    size_t payload_len = get_be16(p + 4);
    if (40u + payload_len > len) return;
    uint8_t next = p[6];
    const uint8_t *src = p + 8;
    const uint8_t *dst = p + 24;
    const uint8_t *upper = p + 40;
    size_t upper_len = payload_len;
    for (unsigned guard = 0; guard < 4; guard++) {
        if (next != 0 && next != 43 && next != 60) break;
        if (upper_len < 2) return;
        size_t ext_len = (size_t)(upper[1] + 1u) * 8u;
        if (ext_len > upper_len) return;
        next = upper[0];
        upper += ext_len;
        upper_len -= ext_len;
    }
    if (next == 44) return;
    if (!ipv6_unspecified(src) && !ipv6_multicast(src))
        neighbor_learn(d, src, src_mac);
    if (!ipv6_multicast(dst) && !same_bytes(dst, d->ipv6, 16)) return;
    if (next == 58) {
        icmpv6_input(d, src, dst, src_mac, upper, upper_len);
    } else if (next == 17) {
        udp_input(d, src, dst, src_mac, upper, upper_len);
    } else if (next == 6) {
        if (!ipv6_multicast(dst) && same_bytes(dst, d->ipv6, 16))
            tcp_input(d, src, dst, src_mac, upper, upper_len);
    }
}

static void ethernet_input(struct jr_ncm407 *d, const uint8_t *frame,
                           size_t len)
{
    if (len < 14) return;
    const uint8_t *dst = frame;
    if (!(dst[0] & 1u) && !same_bytes(dst, d->mac, 6)) return;
    if (get_be16(frame + 12) != 0x86dd) return;
    ipv6_input(d, frame + 6, frame + 14, len - 14);
}

static int process_ntb(struct jr_ncm407 *d, size_t block_len)
{
    const uint8_t *b = d->rx_ntb;
    if (block_len < 12 || block_len > JR_NCM407_NTB_MAX) return 0;
    if (get_le32(b) != JR_NCM407_NTH_SIGNATURE) {
        d->rx_errors++;
        return 0;
    }
    uint16_t header_len = get_le16(b + 4);
    uint16_t declared = get_le16(b + 8);
    uint16_t ndp_index = get_le16(b + 10);
    if (header_len < 12 || header_len > block_len) {
        d->rx_errors++;
        return 0;
    }
    if (declared < header_len || declared > block_len) {
        d->rx_errors++;
        return 0;
    }
    for (unsigned ndp_guard = 0; ndp_guard < 4; ndp_guard++) {
        if ((size_t)ndp_index + 8u > declared) break;
        const uint8_t *ndp = b + ndp_index;
        uint32_t sig = get_le32(ndp);
        if (sig != JR_NCM407_NDP_SIGNATURE &&
            sig != (JR_NCM407_NDP_SIGNATURE | 0x01000000u)) {
            d->rx_errors++;
            break;
        }
        uint16_t ndp_len = get_le16(ndp + 4);
        uint16_t next_ndp = get_le16(ndp + 6);
        if (ndp_len < 12 || (size_t)ndp_index + ndp_len > declared) {
            d->rx_errors++;
            break;
        }
        size_t dpe = (size_t)ndp_index + 8u;
        size_t dpe_end = (size_t)ndp_index + ndp_len;
        while (dpe + 4u <= dpe_end) {
            uint16_t index = get_le16(b + dpe);
            uint16_t dlen = get_le16(b + dpe + 2);
            dpe += 4u;
            if (!index && !dlen) break;
            if (!dlen) continue;
            if (index < header_len || (size_t)index + dlen > declared)
                continue;
            if (dlen > JR_NCM407_FRAME_MAX) continue;
            ethernet_input(d, b + index, dlen);
            d->rx_frames++;
        }
        if (!next_ndp || next_ndp <= ndp_index || next_ndp >= declared)
            break;
        ndp_index = next_ndp;
    }
    return 0;
}

/* ---- retransmission and pump ---- */

static void tcp_fail_conn(struct jr_ncm407_tcp_conn *c)
{
    if (!c->accepted) {
        clear_bytes(c, sizeof *c);
        return;
    }
    c->reset = 1;
    c->stopped = 1;
    c->state = JR_NCM407_TCP_CLOSED;
    c->rx_len = 0;
    c->tx_len = 0;
    c->tx_sent = 0;
}

static void tcp_tick(struct jr_ncm407 *d, uint32_t now)
{
    for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
        struct jr_ncm407_tcp_conn *c = &d->conns[i];
        if (!c->active || c->state == JR_NCM407_TCP_CLOSED) continue;
        if (c->state == JR_NCM407_TCP_SYN_RCVD) {
            if ((uint32_t)(now - c->last_tx_ms) < JR_NCM407_RETRY_MS)
                continue;
            if (c->retries >= JR_NCM407_RETRY_LIMIT) {
                tcp_fail_conn(c);
                continue;
            }
            send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                            c->remote_port, c->snd_una, c->rcv_nxt,
                            JR_NCM407_TCP_SYN | JR_NCM407_TCP_ACK,
                            tcp_window(c), NULL, 0, tcp_local_mss(d));
            c->retries++;
            c->last_tx_ms = now;
            continue;
        }
        if (c->state != JR_NCM407_TCP_ESTABLISHED &&
            c->state != JR_NCM407_TCP_CLOSE_WAIT &&
            c->state != JR_NCM407_TCP_FIN_WAIT) continue;
        if (c->fin_pending && !c->fin_sent &&
            c->tx_sent == c->tx_len) {
            tcp_flush(d, c);
            continue;
        }
        if (!c->tx_sent && !c->fin_sent) continue;
        if ((uint32_t)(now - c->last_tx_ms) < JR_NCM407_RETRY_MS)
            continue;
        if (c->retries >= JR_NCM407_RETRY_LIMIT) {
            tcp_fail_conn(c);
            continue;
        }
        uint16_t mss = c->mss ? c->mss : tcp_local_mss(d);
        size_t offset = 0;
        while (offset < c->tx_sent) {
            size_t chunk = c->tx_sent - offset;
            if (chunk > mss) chunk = mss;
            uint32_t seq = c->snd_una + (uint32_t)offset;
            send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                            c->remote_port, seq, c->rcv_nxt,
                            JR_NCM407_TCP_ACK | JR_NCM407_TCP_PSH,
                            tcp_window(c), c->tx_buf + offset, chunk, 0);
            offset += chunk;
        }
        if (c->fin_sent) {
            uint32_t seq = c->snd_una + (uint32_t)c->tx_len;
            send_tcp_packet(d, c->remote, c->remote_mac, c->local_port,
                            c->remote_port, seq, c->rcv_nxt,
                            JR_NCM407_TCP_FIN | JR_NCM407_TCP_ACK,
                            tcp_window(c), NULL, 0, 0);
        }
        c->retries++;
        c->last_tx_ms = now;
    }
}

static int ncm_pump(struct jr_ncm407 *d, int timeout_ms)
{
    if (!d || !d->initialized || !d->active || d->aborted ||
        timeout_ms < 0 || !d->cfg.stream || !d->cfg.stream->receive)
        return -1;
    uint32_t start = now_ms(d);
    for (;;) {
        if (d->aborted) return -1;
        tcp_tick(d, now_ms(d));
        int wait = timeout_ms;
        if (timeout_ms > 0) {
            uint32_t elapsed = (uint32_t)(now_ms(d) - start);
            if (elapsed >= (uint32_t)timeout_ms) return 0;
            wait = (int)((uint32_t)timeout_ms - elapsed);
            if (wait > JR_NCM407_SLICE_MS) wait = JR_NCM407_SLICE_MS;
        }
        size_t capacity = JR_NCM407_NTB_MAX - d->rx_len;
        if (!capacity) {
            d->rx_len = 0;
            d->rx_expected = 0;
            d->rx_errors++;
            return -1;
        }
        size_t got = 0;
        int rc = d->cfg.stream->receive(d->cfg.stream->ctx,
                                        d->rx_ntb + d->rx_len, capacity,
                                        wait, &got);
        if (rc != 0) {
            d->rx_len = 0;
            d->rx_expected = 0;
            return -1;
        }
        if (d->aborted) return -1;
        if (got > capacity) return -1;
        if (got) {
            d->rx_len += got;
            if (!d->rx_expected && d->rx_len >= 12) {
                const uint8_t *b = d->rx_ntb;
                uint32_t sig = get_le32(b);
                uint16_t header_len = get_le16(b + 4);
                uint16_t block_len = get_le16(b + 8);
                if (sig != JR_NCM407_NTH_SIGNATURE ||
                    header_len < 12 || block_len < header_len ||
                    block_len > JR_NCM407_NTB_MAX) {
                    d->rx_errors++;
                    d->rx_len = 0;
                    d->rx_expected = 0;
                    if (!timeout_ms) return 0;
                    continue;
                }
                d->rx_expected = block_len;
            }
            if (d->rx_expected && d->rx_len >= d->rx_expected) {
                size_t expected = d->rx_expected;
                d->rx_len = 0;
                d->rx_expected = 0;
                process_ntb(d, expected);
                d->rx_ntbs++;
                return 1;
            }
            continue;
        }
        if (!timeout_ms) return 0;
    }
}

/* ---- socket backend callbacks ---- */

static int valid_name(const char *name)
{
    size_t len = text_length(name);
    if (!len || len >= 64) return 0;
    return 1;
}

static void clear_session(struct jr_ncm407 *d)
{
    clear_bytes(d->udp, sizeof d->udp);
    clear_bytes(d->listeners, sizeof d->listeners);
    clear_bytes(d->conns, sizeof d->conns);
    clear_bytes(d->neighbors, sizeof d->neighbors);
    d->neighbor_next = 0;
    d->rx_len = 0;
    d->rx_expected = 0;
    d->tx_seq = 0;
}

static int backend_bind(void *ctx, const char *name, const uint8_t mac[6])
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !valid_name(name) || !mac) return 0;
    if (d->active) jr_ncm407_abort(d);
    clear_session(d);
    clear_bytes(d->ifname, sizeof d->ifname);
    size_t n = text_length(name);
    for (size_t i = 0; i <= n; i++) d->ifname[i] = name[i];
    copy_bytes(d->mac, mac, 6);
    mac_to_ipv6(mac, d->ipv6);
    d->iss_counter = 0x10203040u ^
        ((uint32_t)mac[2] << 24) ^ ((uint32_t)mac[3] << 16) ^
        ((uint32_t)mac[4] << 8) ^ (uint32_t)mac[5];
    d->active = 1;
    d->aborted = 0;
    d->rx_ntbs = 0;
    d->tx_ntbs = 0;
    d->rx_frames = 0;
    d->tx_frames = 0;
    d->rx_errors = 0;
    d->udp_rx = 0;
    d->tcp_rx = 0;
    return 1;
}

static void backend_unbind(void *ctx, const char *name)
{
    (void)name;
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized) return;
    if (d->active) jr_ncm407_abort(d);
    clear_session(d);
    clear_bytes(d->ifname, sizeof d->ifname);
    clear_bytes(d->mac, sizeof d->mac);
    clear_bytes(d->ipv6, sizeof d->ipv6);
    d->active = 0;
    d->aborted = 1;
}

static void *backend_tcp_listen(void *ctx, const char *host, uint16_t port,
                                uint16_t *bound)
{
    (void)host;
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !d->active || d->aborted ||
        !port || !bound) return NULL;
    for (unsigned i = 0; i < JR_NCM407_TCP_LISTENERS; i++) {
        struct jr_ncm407_tcp_listener *l = &d->listeners[i];
        if (!l->active) {
            clear_bytes(l, sizeof *l);
            l->active = 1;
            l->port = port;
            *bound = port;
            return l;
        }
    }
    return NULL;
}

static struct jr_ncm407_tcp_listener *listener_for(struct jr_ncm407 *d,
                                                   void *handle)
{
    if (!d || !handle) return NULL;
    struct jr_ncm407_tcp_listener *l =
        (struct jr_ncm407_tcp_listener *)handle;
    if (l < d->listeners || l >= d->listeners + JR_NCM407_TCP_LISTENERS)
        return NULL;
    return l->active ? l : NULL;
}

static struct jr_ncm407_tcp_conn *pending_for(
    struct jr_ncm407 *d, struct jr_ncm407_tcp_listener *l)
{
    for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
        struct jr_ncm407_tcp_conn *c = &d->conns[i];
        if (!c->active || c->accepted || c->owner != l) continue;
        if (c->state == JR_NCM407_TCP_ESTABLISHED ||
            c->state == JR_NCM407_TCP_CLOSE_WAIT) return c;
    }
    return NULL;
}

static void *backend_tcp_accept(void *ctx, void *listener, int timeout)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || timeout < 0) return NULL;
    struct jr_ncm407_tcp_listener *l = listener_for(d, listener);
    if (!l || l->stopped) return NULL;
    uint32_t start = now_ms(d);
    int first = 1;
    for (;;) {
        struct jr_ncm407_tcp_conn *c = pending_for(d, l);
        if (c) {
            c->accepted = 1;
            c->owner = NULL;
            return c;
        }
        if (d->aborted || l->stopped) return NULL;
        if (!first && timeout == 0) return NULL;
        int wait = timeout;
        if (timeout > 0) {
            uint32_t elapsed = (uint32_t)(now_ms(d) - start);
            if (elapsed >= (uint32_t)timeout) return NULL;
            wait = (int)((uint32_t)timeout - elapsed);
            if (wait > JR_NCM407_SLICE_MS) wait = JR_NCM407_SLICE_MS;
        }
        int rc = ncm_pump(d, wait);
        first = 0;
        if (rc < 0) return NULL;
        if (timeout == 0 && rc == 0) return NULL;
    }
}

static struct jr_ncm407_tcp_conn *conn_for(struct jr_ncm407 *d, void *handle)
{
    if (!d || !handle) return NULL;
    struct jr_ncm407_tcp_conn *c = (struct jr_ncm407_tcp_conn *)handle;
    if (c < d->conns || c >= d->conns + JR_NCM407_TCP_CONNECTIONS)
        return NULL;
    return c->active ? c : NULL;
}

static int backend_tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                            int timeout)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !buf || !n || timeout < 0) return -1;
    struct jr_ncm407_tcp_conn *c = conn_for(d, handle);
    if (!c || c->stopped) return -1;
    uint32_t start = now_ms(d);
    int first = 1;
    for (;;) {
        if (c->rx_len) {
            size_t take = n < c->rx_len ? n : c->rx_len;
            copy_bytes(buf, c->rx_buf, take);
            for (size_t i = take; i < c->rx_len; i++)
                c->rx_buf[i - take] = c->rx_buf[i];
            c->rx_len -= take;
            if (c->state == JR_NCM407_TCP_ESTABLISHED ||
                c->state == JR_NCM407_TCP_CLOSE_WAIT)
                tcp_send_ack(d, c);
            return (int)take;
        }
        if (c->stopped || c->reset || c->peer_closed ||
            c->state == JR_NCM407_TCP_CLOSED || d->aborted) return -1;
        if (!first && timeout == 0) return 0;
        int wait = timeout;
        if (timeout > 0) {
            uint32_t elapsed = (uint32_t)(now_ms(d) - start);
            if (elapsed >= (uint32_t)timeout) return 0;
            wait = (int)((uint32_t)timeout - elapsed);
            if (wait > JR_NCM407_SLICE_MS) wait = JR_NCM407_SLICE_MS;
        }
        int rc = ncm_pump(d, wait);
        first = 0;
        if (rc < 0) return -1;
        if (timeout == 0 && rc == 0) return 0;
    }
}

static int backend_tcp_write(void *ctx, void *handle, const uint8_t *data,
                             size_t n)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !data || !n) return 0;
    struct jr_ncm407_tcp_conn *c = conn_for(d, handle);
    if (!c || c->stopped || c->reset ||
        (c->state != JR_NCM407_TCP_ESTABLISHED &&
         c->state != JR_NCM407_TCP_CLOSE_WAIT)) return 0;
    uint32_t start = now_ms(d);
    size_t offset = 0;
    while (offset < n) {
        if (d->aborted || c->stopped || c->reset ||
            c->state == JR_NCM407_TCP_CLOSED) return 0;
        size_t space = JR_NCM407_TCP_BUFFER - c->tx_len;
        if (space) {
            size_t take = n - offset < space ? n - offset : space;
            copy_bytes(c->tx_buf + c->tx_len, data + offset, take);
            c->tx_len += take;
            offset += take;
            if (!tcp_flush(d, c)) return 0;
        }
        if (offset >= n) break;
        uint32_t elapsed = (uint32_t)(now_ms(d) - start);
        if (elapsed >= JR_NCM407_WRITE_MS) return 0;
        int wait = (int)(JR_NCM407_WRITE_MS - elapsed);
        if (wait > JR_NCM407_SLICE_MS) wait = JR_NCM407_SLICE_MS;
        int rc = ncm_pump(d, wait);
        if (rc < 0) return 0;
    }
    return 1;
}

static void backend_tcp_stop(void *ctx, void *handle)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized) return;
    struct jr_ncm407_tcp_listener *l = listener_for(d, handle);
    if (l) {
        l->stopped = 1;
        if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
        return;
    }
    struct jr_ncm407_tcp_conn *c = conn_for(d, handle);
    if (!c || c->stopped) return;
    c->stopped = 1;
    if (c->state == JR_NCM407_TCP_ESTABLISHED ||
        c->state == JR_NCM407_TCP_CLOSE_WAIT) {
        c->fin_pending = 1;
        tcp_flush(d, c);
    } else if (c->state == JR_NCM407_TCP_SYN_RCVD) {
        tcp_send_rst(d, c->remote, c->remote_mac, c->local_port,
                     c->remote_port, c->snd_nxt, c->rcv_nxt, 1);
        c->state = JR_NCM407_TCP_CLOSED;
    }
    if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
}

static void backend_tcp_close(void *ctx, void *handle)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized) return;
    struct jr_ncm407_tcp_listener *l = listener_for(d, handle);
    if (l) {
        for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
            struct jr_ncm407_tcp_conn *c = &d->conns[i];
            if (!c->active || c->accepted || c->owner != l) continue;
            clear_bytes(c, sizeof *c);
        }
        clear_bytes(l, sizeof *l);
        if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
        return;
    }
    struct jr_ncm407_tcp_conn *c = conn_for(d, handle);
    if (!c) return;
    if (!c->stopped && !c->reset &&
        (c->state == JR_NCM407_TCP_ESTABLISHED ||
         c->state == JR_NCM407_TCP_CLOSE_WAIT))
        tcp_send_rst(d, c->remote, c->remote_mac, c->local_port,
                     c->remote_port, c->snd_nxt, c->rcv_nxt, 1);
    clear_bytes(c, sizeof *c);
    if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
}

static void *backend_udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !d->active || d->aborted || !bound)
        return NULL;
    if (!port) port = 49152;
    if (udp_for_port(d, port)) return NULL;
    for (unsigned i = 0; i < JR_NCM407_UDP_SOCKETS; i++) {
        struct jr_ncm407_udp *s = &d->udp[i];
        if (!s->active) {
            clear_bytes(s, sizeof *s);
            s->active = 1;
            s->port = port;
            *bound = port;
            return s;
        }
    }
    return NULL;
}

static struct jr_ncm407_udp *udp_for(struct jr_ncm407 *d, void *handle)
{
    if (!d || !handle) return NULL;
    struct jr_ncm407_udp *s = (struct jr_ncm407_udp *)handle;
    if (s < d->udp || s >= d->udp + JR_NCM407_UDP_SOCKETS) return NULL;
    return s->active ? s : NULL;
}

static int backend_udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                            int timeout)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !buf || !n || timeout < 0) return -1;
    struct jr_ncm407_udp *s = udp_for(d, handle);
    if (!s || s->stopped || s->closed) return -1;
    uint32_t start = now_ms(d);
    int first = 1;
    for (;;) {
        if (s->count) {
            struct jr_ncm407_udp_packet *pkt = &s->queue[s->head];
            size_t take = pkt->len < n ? pkt->len : n;
            copy_bytes(buf, pkt->data, take);
            copy_bytes(s->last_src, pkt->src, 16);
            copy_bytes(s->last_mac, pkt->mac, 6);
            s->last_port = pkt->src_port;
            s->have_last = 1;
            s->head = (s->head + 1u) & (JR_NCM407_UDP_QUEUE - 1u);
            s->count--;
            return (int)take;
        }
        if (s->stopped || s->closed || d->aborted) return -1;
        if (!first && timeout == 0) return 0;
        int wait = timeout;
        if (timeout > 0) {
            uint32_t elapsed = (uint32_t)(now_ms(d) - start);
            if (elapsed >= (uint32_t)timeout) return 0;
            wait = (int)((uint32_t)timeout - elapsed);
            if (wait > JR_NCM407_SLICE_MS) wait = JR_NCM407_SLICE_MS;
        }
        int rc = ncm_pump(d, wait);
        first = 0;
        if (rc < 0) return -1;
        if (timeout == 0 && rc == 0) return 0;
    }
}

static int backend_udp_reply(void *ctx, void *handle, const uint8_t *data,
                             size_t n)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized || !data || !n) return 0;
    struct jr_ncm407_udp *s = udp_for(d, handle);
    if (!s || s->stopped || s->closed || d->aborted) return 0;
    return udp_send_reply(d, s, data, n) ? 1 : 0;
}

static void backend_udp_close(void *ctx, void *handle)
{
    struct jr_ncm407 *d = ctx;
    if (!d || !d->initialized) return;
    struct jr_ncm407_udp *s = udp_for(d, handle);
    if (!s) return;
    clear_bytes(s, sizeof *s);
    if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
}

/* ---- public lifecycle and polling ---- */

int jr_ncm407_init(struct jr_ncm407 *d, const struct jr_ncm407_config *cfg)
{
    if (!d || !cfg || !cfg->time_ms || !cfg->stream ||
        !cfg->stream->receive || !cfg->stream->send) return -1;
    clear_bytes(d, sizeof *d);
    d->cfg = *cfg;
    d->ntb_in_size = JR_NCM407_NTB_MAX;
    d->max_datagram_size = JR_NCM407_MAX_DATAGRAM;
    d->backend.ctx = d;
    d->backend.ncm_bind = backend_bind;
    d->backend.ncm_unbind = backend_unbind;
    d->backend.tcp_listen = backend_tcp_listen;
    d->backend.tcp_accept = backend_tcp_accept;
    d->backend.tcp_read = backend_tcp_read;
    d->backend.tcp_write = backend_tcp_write;
    d->backend.tcp_stop = backend_tcp_stop;
    d->backend.tcp_close = backend_tcp_close;
    d->backend.udp_bind = backend_udp_bind;
    d->backend.udp_recv = backend_udp_recv;
    d->backend.udp_reply = backend_udp_reply;
    d->backend.udp_close = backend_udp_close;
    d->initialized = 1;
    return 0;
}

const struct jr_net407_backend *jr_ncm407_backend(struct jr_ncm407 *d)
{
    return d && d->initialized ? &d->backend : NULL;
}

int jr_ncm407_active(const struct jr_ncm407 *d)
{
    return d && d->initialized && d->active && !d->aborted;
}

void jr_ncm407_abort(struct jr_ncm407 *d)
{
    if (!d || !d->initialized || !d->active) return;
    d->aborted = 1;
    d->rx_len = 0;
    d->rx_expected = 0;
    for (unsigned i = 0; i < JR_NCM407_UDP_SOCKETS; i++) {
        struct jr_ncm407_udp *s = &d->udp[i];
        if (!s->active) continue;
        s->stopped = 1;
        s->closed = 1;
        s->count = 0;
        s->have_last = 0;
    }
    for (unsigned i = 0; i < JR_NCM407_TCP_LISTENERS; i++) {
        if (d->listeners[i].active) d->listeners[i].stopped = 1;
    }
    for (unsigned i = 0; i < JR_NCM407_TCP_CONNECTIONS; i++) {
        struct jr_ncm407_tcp_conn *c = &d->conns[i];
        if (!c->active) continue;
        c->stopped = 1;
        c->reset = 1;
        c->state = JR_NCM407_TCP_CLOSED;
        c->rx_len = 0;
        c->tx_len = 0;
        c->tx_sent = 0;
    }
    if (d->cfg.wake) d->cfg.wake(d->cfg.ctx);
}

int jr_ncm407_poll(struct jr_ncm407 *d, int timeout_ms)
{
    return ncm_pump(d, timeout_ms);
}

/* ---- CDC NCM control requests and descriptors ---- */

int jr_ncm407_control(struct jr_ncm407 *d, const uint8_t setup[8],
                      const uint8_t *data, size_t data_len,
                      uint8_t *reply, size_t cap, size_t *used)
{
    if (!d || !d->initialized || !setup || !used) return -1;
    *used = 0;
    uint8_t type = setup[0];
    uint8_t request = setup[1];
    if ((type & 0x60u) != 0x20u || (type & 0x1fu) != 1u) return 0;
    uint16_t value = get_le16(setup + 2);
    uint16_t length = get_le16(setup + 6);
    if (type & 0x80u) {
        if (!reply) return -1;
        if (request == 0x80) { /* GET_NTB_PARAMETERS */
            if (cap < 28) return -1;
            clear_bytes(reply, 28);
            put_le16(reply, 28);
            put_le16(reply + 2, 0x0001); /* NTB16 only */
            put_le32(reply + 4, d->ntb_in_size);
            put_le16(reply + 8, 4);
            put_le16(reply + 10, 0);
            put_le16(reply + 12, 4);
            put_le16(reply + 14, 0);
            put_le32(reply + 16, JR_NCM407_NTB_MAX);
            put_le16(reply + 20, 4);
            put_le16(reply + 22, 0);
            put_le16(reply + 24, 4);
            put_le16(reply + 26, 1);
            *used = length && length < 28 ? length : 28;
            return 1;
        }
        if (request == 0x85) { /* GET_NTB_INPUT_SIZE */
            if (cap < 4) return -1;
            put_le32(reply, d->ntb_in_size);
            *used = length && length < 4 ? length : 4;
            return 1;
        }
        if (request == 0x87) { /* GET_MAX_DATAGRAM_SIZE */
            if (cap < 2) return -1;
            put_le16(reply, d->max_datagram_size);
            *used = length && length < 2 ? length : 2;
            return 1;
        }
        if (request == 0x89) { /* GET_CRC_MODE */
            if (cap < 2) return -1;
            put_le16(reply, 0);
            *used = length && length < 2 ? length : 2;
            return 1;
        }
        return 0;
    }
    if (request == 0x84) { /* SET_NTB_FORMAT */
        if (value != 0) return -1;
        return 1;
    }
    if (request == 0x86) { /* SET_NTB_INPUT_SIZE */
        uint32_t size = data && data_len >= 4 ? get_le32(data) : value;
        if (size < JR_NCM407_NTB_MIN || size > JR_NCM407_NTB_INPUT_MAX)
            return -1;
        d->ntb_in_size = (uint16_t)size;
        return 1;
    }
    if (request == 0x88) { /* SET_MAX_DATAGRAM_SIZE */
        uint16_t size = data && data_len >= 2 ? get_le16(data) : value;
        if (size < 128 || size > JR_NCM407_MAX_DATAGRAM) return -1;
        d->max_datagram_size = size;
        return 1;
    }
    if (request == 0x8a) { /* SET_CRC_MODE */
        uint16_t mode = data && data_len >= 2 ? get_le16(data) : value;
        if (mode != 0) return -1;
        return 1;
    }
    if (request == 0x43) { /* SET_ETHERNET_PACKET_FILTER */
        d->packet_filter = value;
        return 1;
    }
    if (request == 0x40) return 1; /* multicast filters */
    return 0;
}

size_t jr_ncm407_function_descriptor(uint8_t *out, size_t cap,
                                     uint8_t control_if, uint8_t data_if,
                                     uint8_t notify_ep, uint8_t in_ep,
                                     uint8_t out_ep, uint16_t max_packet)
{
    enum { LEN = 76 };
    if (!out || cap < LEN) return 0;
    uint8_t f[LEN];
    clear_bytes(f, sizeof f);
    size_t p = 0;
    /* Interface association */
    f[p++] = 8;
    f[p++] = 0x0b;
    f[p++] = control_if;
    f[p++] = 2;
    f[p++] = 0x02;
    f[p++] = 0x0d;
    f[p++] = 0x01;
    f[p++] = 0;
    /* CDC header */
    f[p++] = 5;
    f[p++] = 0x24;
    f[p++] = 0x00;
    f[p++] = 0x10;
    f[p++] = 0x01;
    /* CDC union */
    f[p++] = 5;
    f[p++] = 0x24;
    f[p++] = 0x06;
    f[p++] = control_if;
    f[p++] = data_if;
    /* Ethernet networking */
    f[p++] = 13;
    f[p++] = 0x24;
    f[p++] = 0x0f;
    f[p++] = 0;
    f[p++] = 0;
    f[p++] = 0;
    f[p++] = 0;
    f[p++] = 0;
    put_le16(f + p, JR_NCM407_MAX_DATAGRAM);
    p += 2;
    put_le16(f + p, 0);
    p += 2;
    f[p++] = 0;
    /* NCM functional */
    f[p++] = 6;
    f[p++] = 0x24;
    f[p++] = 0x1a;
    f[p++] = 0x00;
    f[p++] = 0x01;
    f[p++] = 0x00;
    /* Control interface */
    f[p++] = 9;
    f[p++] = 4;
    f[p++] = control_if;
    f[p++] = 0;
    f[p++] = 1;
    f[p++] = 0x02;
    f[p++] = 0x0d;
    f[p++] = 0x01;
    f[p++] = 0;
    /* Notification endpoint */
    f[p++] = 7;
    f[p++] = 5;
    f[p++] = notify_ep;
    f[p++] = 0x03;
    put_le16(f + p, 16);
    p += 2;
    f[p++] = 10;
    /* Data interface */
    f[p++] = 9;
    f[p++] = 4;
    f[p++] = data_if;
    f[p++] = 0;
    f[p++] = 2;
    f[p++] = 0x0a;
    f[p++] = 0;
    f[p++] = 0;
    f[p++] = 0;
    /* Bulk IN */
    f[p++] = 7;
    f[p++] = 5;
    f[p++] = in_ep;
    f[p++] = 0x02;
    put_le16(f + p, max_packet);
    p += 2;
    f[p++] = 0;
    /* Bulk OUT */
    f[p++] = 7;
    f[p++] = 5;
    f[p++] = out_ep;
    f[p++] = 0x02;
    put_le16(f + p, max_packet);
    p += 2;
    f[p++] = 0;
    if (p != LEN) return 0;
    copy_bytes(out, f, LEN);
    return LEN;
}

size_t jr_ncm407_config_descriptor(uint8_t *out, size_t cap,
                                   uint8_t config_value, uint8_t control_if,
                                   uint8_t data_if, uint8_t notify_ep,
                                   uint8_t in_ep, uint8_t out_ep,
                                   uint16_t max_packet)
{
    enum { TOTAL = 9 + 76 };
    if (!out || cap < TOTAL) return 0;
    uint8_t h[9];
    h[0] = 9;
    h[1] = 2;
    put_le16(h + 2, TOTAL);
    h[4] = 2;
    h[5] = config_value;
    h[6] = 0;
    h[7] = 0x80;
    h[8] = 50;
    copy_bytes(out, h, 9);
    if (jr_ncm407_function_descriptor(out + 9, cap - 9, control_if,
                                      data_if, notify_ep, in_ep, out_ep,
                                      max_packet) != 76) return 0;
    return TOTAL;
}
