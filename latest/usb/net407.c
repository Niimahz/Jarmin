#include "net407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static size_t text_length(const char *s)
{
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

static int copy_limited(char *dst, size_t cap, const char *src)
{
    size_t n = text_length(src);
    if (!dst || !cap || n >= cap) return 0;
    for (size_t i = 0; i <= n; i++) dst[i] = src[i];
    return 1;
}

static int same_text(const char *a, const char *b)
{
    if (!a || !b) return 0;
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static char lower_ascii(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

static int valid_ifname(const char *s, size_t n)
{
    if (!n || n >= 64) return 0;
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

static int valid_dns_label(const char *s, size_t n)
{
    if (!n || n >= JR_NET407_MDNS_LABEL) return 0;
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-'))
            return 0;
    }
    return 1;
}

static void sanitize_label(char *dst, size_t cap, const char *src)
{
    size_t n = 0;
    for (size_t i = 0; src && src[i] && n + 1 < cap; i++) {
        char c = src[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-') dst[n++] = c;
        else if (c == ' ' || c == '_') dst[n++] = '-';
    }
    dst[n] = 0;
}

static char hex_digit(unsigned v)
{
    return (char)(v < 10 ? '0' + v : 'a' + (v - 10));
}

static void format_mac(const uint8_t mac[6], char *out, size_t cap)
{
    static const char digits[] = "0123456789abcdef";
    size_t p = 0;
    for (unsigned i = 0; i < 6 && p + 3 < cap; i++) {
        out[p++] = digits[mac[i] >> 4];
        out[p++] = digits[mac[i] & 15];
        if (i != 5 && p < cap) out[p++] = ':';
    }
    if (cap) out[p < cap ? p : cap - 1] = 0;
}

static void hex16(char *out, uint16_t value)
{
    out[0] = hex_digit((value >> 12) & 15);
    out[1] = hex_digit((value >> 8) & 15);
    out[2] = hex_digit((value >> 4) & 15);
    out[3] = hex_digit(value & 15);
}

static void format_link_local(const uint8_t mac[6], char *out, size_t cap)
{
    const char prefix[] = "fe80::";
    if (!out || cap < 27) {
        if (out && cap) out[0] = 0;
        return;
    }
    size_t p = 0;
    for (size_t i = 0; i < sizeof prefix - 1; i++) out[p++] = prefix[i];
    uint8_t eui[8] = {
        (uint8_t)(mac[0] ^ 0x02u), mac[1], mac[2], 0xff,
        0xfe, mac[3], mac[4], mac[5]
    };
    uint16_t groups[4] = {
        (uint16_t)((eui[0] << 8) | eui[1]),
        (uint16_t)((eui[2] << 8) | eui[3]),
        (uint16_t)((eui[4] << 8) | eui[5]),
        (uint16_t)((eui[6] << 8) | eui[7])
    };
    for (unsigned i = 0; i < 4; i++) {
        hex16(out + p, groups[i]);
        p += 4;
        if (i != 3) out[p++] = ':';
    }
    out[p] = 0;
}

static void derive_mac(const struct rhb_phone *phone, uint8_t mac[6])
{
    uint32_t h = 2166136261u;
    const unsigned char *serial = (const unsigned char *)phone->serial;
    for (unsigned i = 0; i < sizeof phone->serial && serial[i]; i++) {
        h ^= serial[i];
        h *= 16777619u;
    }
    const uint32_t extra[4] = {
        phone->vid, phone->pid,
        (uint32_t)(phone->bus | ((uint32_t)phone->address << 8) |
                   ((uint32_t)phone->mux << 16)),
        (uint32_t)phone->config
    };
    for (unsigned i = 0; i < 4; i++) {
        uint32_t v = extra[i];
        for (unsigned j = 0; j < 4; j++) {
            h ^= (uint8_t)(v >> (j * 8));
            h *= 16777619u;
        }
    }
    mac[0] = 0x02; /* locally administered unicast */
    mac[1] = (uint8_t)(h >> 24);
    mac[2] = (uint8_t)(h >> 16);
    mac[3] = (uint8_t)(h >> 8);
    mac[4] = (uint8_t)h;
    h ^= 0x9e3779b9u;
    h *= 16777619u;
    mac[5] = (uint8_t)(h >> 13);
}

static struct jr_net407_handle *take_handle(struct jr_net407 *d, int type)
{
    for (unsigned i = 0; i < JR_NET407_HANDLES; i++) {
        struct jr_net407_handle *h = &d->handles[i];
        if (h->active) continue;
        clear_bytes(h, sizeof *h);
        h->active = 1;
        h->type = type;
        return h;
    }
    return NULL;
}

static struct jr_net407_handle *handle_for(struct jr_net407 *d, void *p,
                                           int type)
{
    if (!d || !p) return NULL;
    struct jr_net407_handle *h = (struct jr_net407_handle *)p;
    if (h < d->handles || h >= d->handles + JR_NET407_HANDLES) return NULL;
    if (!h->active || h->type != type) return NULL;
    return h;
}

static void *net_tcp_listen(void *, const char *, uint16_t, uint16_t *);
static void *net_tcp_accept(void *, void *, int);
static int net_tcp_read(void *, void *, uint8_t *, size_t, int);
static int net_tcp_write(void *, void *, const uint8_t *, size_t);
static void net_tcp_stop(void *, void *);
static void net_tcp_close(void *, void *);
static void *net_udp_bind(void *, uint16_t, uint16_t *);
static int net_udp_recv(void *, void *, uint8_t *, size_t, int);
static int net_udp_reply(void *, void *, const uint8_t *, size_t);
static void net_udp_close(void *, void *);
static void close_net_handles(struct jr_net407 *);

int jr_net407_init(struct jr_net407 *d,
                   const struct jr_net407_backend *backend)
{
    if (!d || !backend || !backend->ncm_bind ||
        !backend->tcp_listen || !backend->tcp_accept ||
        !backend->tcp_read || !backend->tcp_write ||
        !backend->tcp_stop || !backend->tcp_close ||
        !backend->udp_bind || !backend->udp_recv ||
        !backend->udp_reply || !backend->udp_close) return -1;
    clear_bytes(d, sizeof *d);
    d->backend = backend;
    d->active = 1;
    d->net.ctx = d;
    d->net.tcp_listen = net_tcp_listen;
    d->net.tcp_accept = net_tcp_accept;
    d->net.tcp_read = net_tcp_read;
    d->net.tcp_write = net_tcp_write;
    d->net.tcp_stop = net_tcp_stop;
    d->net.tcp_close = net_tcp_close;
    d->net.udp_bind = net_udp_bind;
    d->net.udp_recv = net_udp_recv;
    d->net.udp_reply = net_udp_reply;
    d->net.udp_close = net_udp_close;
    return 0;
}

const struct rhb_net *jr_net407_net(const struct jr_net407 *d)
{
    return d && d->active ? &d->net : NULL;
}

int jr_net407_ncm_ready(const struct jr_net407 *d)
{
    return d && d->active && d->ncm_ready;
}

const uint8_t *jr_net407_mac(const struct jr_net407 *d)
{
    return d && d->ncm_ready ? d->mac : NULL;
}

const char *jr_net407_ipv6(const struct jr_net407 *d)
{
    return d && d->ncm_ready ? d->ipv6 : NULL;
}

int jr_net407_ncm_prepare(void *ctx, const struct rhb_phone *phone,
                          const char *requested, struct rhb_ncm *out)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->ncm_bind ||
        !phone || !out) return 0;
    const char *name = requested && requested[0] ? requested : "ncm0";
    size_t len = text_length(name);
    if (!valid_ifname(name, len)) return 0;
    if (d->mdns.active) jr_net407_mdns_stop(d, &d->mdns);
    close_net_handles(d);
    if (d->ncm_ready && d->backend->ncm_unbind)
        d->backend->ncm_unbind(d->backend->ctx, d->ifname);
    d->ncm_ready = 0;
    uint8_t mac[6];
    derive_mac(phone, mac);
    if (d->backend->ncm_bind(d->backend->ctx, name, mac) != 1)
        return 0;
    clear_bytes(out, sizeof *out);
    for (size_t i = 0; i <= len; i++) d->ifname[i] = name[i];
    for (unsigned i = 0; i < 6; i++) d->mac[i] = mac[i];
    format_mac(d->mac, d->mac_text, sizeof d->mac_text);
    format_link_local(d->mac, d->ipv6, sizeof d->ipv6);
    copy_limited(out->ifname, sizeof out->ifname, d->ifname);
    copy_limited(out->mac, sizeof out->mac, d->mac_text);
    copy_limited(out->ipv6, sizeof out->ipv6, d->ipv6);
    d->ncm_ready = 1;
    return 1;
}

int jr_net407_network_mac(void *ctx, const char *name, uint8_t mac[6])
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->ncm_ready || !mac) return 0;
    if (name && name[0] && !same_text(name, d->ifname)) return 0;
    for (unsigned i = 0; i < 6; i++) mac[i] = d->mac[i];
    return 1;
}

int jr_net407_network_ipv6(void *ctx, const char *name, char *out,
                           size_t cap)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->ncm_ready || !out) return 0;
    if (name && name[0] && !same_text(name, d->ifname)) return 0;
    return copy_limited(out, cap, d->ipv6) ? 1 : 0;
}

static void close_net_handles(struct jr_net407 *d)
{
    for (unsigned i = 0; i < JR_NET407_HANDLES; i++) {
        struct jr_net407_handle *h = &d->handles[i];
        if (!h->active) continue;
        if (h->type == JR_NET407_H_TCP_LISTEN ||
            h->type == JR_NET407_H_TCP_CONN)
            net_tcp_close(d, h);
        else if (h->type == JR_NET407_H_UDP)
            net_udp_close(d, h);
    }
}

void jr_net407_shutdown(struct jr_net407 *d)
{
    if (!d || !d->active) return;
    if (d->mdns.active) jr_net407_mdns_stop(d, &d->mdns);
    close_net_handles(d);
    if (d->ncm_ready && d->backend && d->backend->ncm_unbind)
        d->backend->ncm_unbind(d->backend->ctx, d->ifname);
    d->ncm_ready = 0;
    d->active = 0;
}

static void *net_tcp_listen(void *ctx, const char *host, uint16_t port,
                            uint16_t *bound)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->tcp_listen ||
        !port) return NULL;
    struct jr_net407_handle *h = take_handle(d, JR_NET407_H_TCP_LISTEN);
    if (!h) return NULL;
    uint16_t local_bound = 0;
    void *backend = d->backend->tcp_listen(d->backend->ctx, host, port,
                                           bound ? bound : &local_bound);
    if (!backend) {
        h->active = 0;
        return NULL;
    }
    h->backend = backend;
    d->tcp_listeners++;
    return h;
}

static void *net_tcp_accept(void *ctx, void *listener, int timeout)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->tcp_accept ||
        timeout < 0) return NULL;
    struct jr_net407_handle *l = handle_for(d, listener,
                                            JR_NET407_H_TCP_LISTEN);
    if (!l || l->stopped) return NULL;
    struct jr_net407_handle *h = take_handle(d, JR_NET407_H_TCP_CONN);
    if (!h) return NULL;
    void *backend = d->backend->tcp_accept(d->backend->ctx, l->backend,
                                           timeout);
    if (!backend) {
        h->active = 0;
        return NULL;
    }
    h->backend = backend;
    d->tcp_connections++;
    return h;
}

static int net_tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                        int timeout)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->tcp_read ||
        !buf || !n || timeout < 0) return -1;
    struct jr_net407_handle *h = handle_for(d, handle,
                                            JR_NET407_H_TCP_CONN);
    if (!h || h->stopped) return -1;
    int rc = d->backend->tcp_read(d->backend->ctx, h->backend, buf, n,
                                  timeout);
    if (rc < 0 || (size_t)rc > n) {
        h->stopped = 1;
        return -1;
    }
    return rc;
}

static int net_tcp_write(void *ctx, void *handle, const uint8_t *data,
                         size_t n)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->tcp_write ||
        !data || !n) return 0;
    struct jr_net407_handle *h = handle_for(d, handle,
                                            JR_NET407_H_TCP_CONN);
    if (!h || h->stopped) return 0;
    if (d->backend->tcp_write(d->backend->ctx, h->backend, data, n) != 1) {
        h->stopped = 1;
        return 0;
    }
    return 1;
}

static void net_tcp_stop(void *ctx, void *handle)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->tcp_stop) return;
    struct jr_net407_handle *h = handle_for(d, handle,
                                            JR_NET407_H_TCP_CONN);
    if (!h || h->type != JR_NET407_H_TCP_CONN) {
        h = handle_for(d, handle, JR_NET407_H_TCP_LISTEN);
        if (!h) return;
    }
    if (h->stopped) return;
    d->backend->tcp_stop(d->backend->ctx, h->backend);
    h->stopped = 1;
}

static void net_tcp_close(void *ctx, void *handle)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->backend || !d->backend->tcp_close) return;
    struct jr_net407_handle *h = handle_for(d, handle,
                                            JR_NET407_H_TCP_CONN);
    int type = JR_NET407_H_TCP_CONN;
    if (!h) {
        h = handle_for(d, handle, JR_NET407_H_TCP_LISTEN);
        type = JR_NET407_H_TCP_LISTEN;
    }
    if (!h) return;
    if (!h->stopped && d->backend->tcp_stop) {
        d->backend->tcp_stop(d->backend->ctx, h->backend);
        h->stopped = 1;
    }
    d->backend->tcp_close(d->backend->ctx, h->backend);
    if (type == JR_NET407_H_TCP_CONN && d->tcp_connections)
        d->tcp_connections--;
    if (type == JR_NET407_H_TCP_LISTEN && d->tcp_listeners)
        d->tcp_listeners--;
    clear_bytes(h, sizeof *h);
}

static void *net_udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->udp_bind ||
        !port) return NULL;
    struct jr_net407_handle *h = take_handle(d, JR_NET407_H_UDP);
    if (!h) return NULL;
    uint16_t local_bound = 0;
    void *backend = d->backend->udp_bind(d->backend->ctx, port,
                                         bound ? bound : &local_bound);
    if (!backend) {
        h->active = 0;
        return NULL;
    }
    h->backend = backend;
    d->udp_sockets++;
    return h;
}

static int net_udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                        int timeout)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->udp_recv ||
        !buf || !n || timeout < 0) return -1;
    struct jr_net407_handle *h = handle_for(d, handle, JR_NET407_H_UDP);
    if (!h) return -1;
    int rc = d->backend->udp_recv(d->backend->ctx, h->backend, buf, n,
                                  timeout);
    if (rc < 0 || (size_t)rc > n) return -1;
    return rc;
}

static int net_udp_reply(void *ctx, void *handle, const uint8_t *data,
                         size_t n)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->udp_reply ||
        !data || !n) return 0;
    struct jr_net407_handle *h = handle_for(d, handle, JR_NET407_H_UDP);
    if (!h) return 0;
    return d->backend->udp_reply(d->backend->ctx, h->backend, data, n) == 1
        ? 1 : 0;
}

static void net_udp_close(void *ctx, void *handle)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->backend || !d->backend->udp_close) return;
    struct jr_net407_handle *h = handle_for(d, handle, JR_NET407_H_UDP);
    if (!h) return;
    d->backend->udp_close(d->backend->ctx, h->backend);
    if (d->udp_sockets) d->udp_sockets--;
    clear_bytes(h, sizeof *h);
}

static int dns_label(uint8_t *out, size_t cap, size_t *pos, const char *label,
                     size_t len)
{
    if (!len || len > 63 || *pos + 1 + len >= cap) return 0;
    out[(*pos)++] = (uint8_t)len;
    for (size_t i = 0; i < len; i++) out[(*pos)++] = (uint8_t)label[i];
    return 1;
}

static int dns_write_name(uint8_t *out, size_t cap, size_t *pos,
                          const char *name)
{
    if (!name || !name[0]) return 0;
    size_t start = 0;
    for (size_t i = 0;; i++) {
        if (name[i] == '.' || name[i] == 0) {
            size_t len = i - start;
            if (!dns_label(out, cap, pos, name + start, len)) return 0;
            if (name[i] == 0) break;
            start = i + 1;
        }
    }
    if (*pos >= cap) return 0;
    out[(*pos)++] = 0;
    return 1;
}

static int dns_decode_name(const uint8_t *msg, size_t len, size_t *offset,
                           char *out, size_t cap)
{
    if (!msg || !offset || !out || !cap) return 0;
    size_t p = *offset, out_len = 0, next = 0;
    int jumped = 0;
    for (unsigned guard = 0; guard < 32; guard++) {
        if (p >= len) return 0;
        uint8_t l = msg[p];
        if (l == 0) {
            if (!jumped) next = p + 1;
            if (!out_len) return 0;
            out[out_len] = 0;
            *offset = next;
            return 1;
        }
        if ((l & 0xc0) == 0xc0) {
            if (p + 1 >= len) return 0;
            size_t target = (size_t)(((l & 0x3f) << 8) | msg[p + 1]);
            if (target >= len) return 0;
            if (!jumped) next = p + 2;
            p = target;
            jumped = 1;
            continue;
        }
        if (l & 0xc0) return 0;
        if (p + 1 + l > len) return 0;
        if (out_len && out_len + 1 < cap) out[out_len++] = '.';
        for (unsigned i = 0; i < l; i++) {
            if (out_len + 1 >= cap) return 0;
            out[out_len++] = lower_ascii((char)msg[p + 1 + i]);
        }
        p += 1 + l;
    }
    return 0;
}

static int dns_put16(uint8_t *out, size_t cap, size_t *pos, uint16_t value)
{
    if (*pos + 2 > cap) return 0;
    out[(*pos)++] = (uint8_t)(value >> 8);
    out[(*pos)++] = (uint8_t)value;
    return 1;
}

static int dns_put32(uint8_t *out, size_t cap, size_t *pos, uint32_t value)
{
    if (*pos + 4 > cap) return 0;
    out[(*pos)++] = (uint8_t)(value >> 24);
    out[(*pos)++] = (uint8_t)(value >> 16);
    out[(*pos)++] = (uint8_t)(value >> 8);
    out[(*pos)++] = (uint8_t)value;
    return 1;
}

static int dns_rr_header(uint8_t *out, size_t cap, size_t *pos,
                         const char *owner, uint16_t type, uint16_t rdlen)
{
    if (!dns_write_name(out, cap, pos, owner)) return 0;
    if (!dns_put16(out, cap, pos, type)) return 0;
    if (!dns_put16(out, cap, pos, 1)) return 0; /* IN */
    if (!dns_put32(out, cap, pos, 120)) return 0;
    return dns_put16(out, cap, pos, rdlen);
}

static int mdns_add_record(struct jr_net407 *d, uint8_t *out, size_t cap,
                           size_t *pos, unsigned *answers,
                           const char *query_name, uint16_t qtype,
                           const char *instance, const char *service,
                           const char *host, const char *instance_fqdn,
                           const char *host_fqdn)
{
    if (same_text(query_name, service) && (qtype == 12 || qtype == 255)) {
        size_t rd = 0;
        uint8_t rdata[128];
        if (!dns_write_name(rdata, sizeof rdata, &rd, instance_fqdn))
            return 1;
        if (!dns_rr_header(out, cap, pos, service, 12, (uint16_t)rd) ||
            *pos + rd > cap) return 0;
        for (size_t i = 0; i < rd; i++) out[(*pos)++] = rdata[i];
        (*answers)++;
        return 1;
    }
    if (same_text(query_name, instance)) {
        if (qtype == 33 || qtype == 255) {
            size_t rd = 0;
            uint8_t rdata[128];
            if (!dns_put16(rdata, sizeof rdata, &rd, 0) ||
                !dns_put16(rdata, sizeof rdata, &rd, 0) ||
                !dns_put16(rdata, sizeof rdata, &rd, d->mdns.port) ||
                !dns_write_name(rdata, sizeof rdata, &rd, host_fqdn))
                return 1;
            if (!dns_rr_header(out, cap, pos, instance_fqdn, 33,
                               (uint16_t)rd) ||
                *pos + rd > cap) return 0;
            for (size_t i = 0; i < rd; i++) out[(*pos)++] = rdata[i];
            (*answers)++;
        }
        if (qtype == 16 || qtype == 255) {
            size_t rd = 0;
            uint8_t rdata[256];
            for (unsigned r = 0; r < d->mdns.record_count; r++) {
                size_t n = d->mdns.record_lengths[r];
                if (!n || n > 255 || rd + 1 + n > sizeof rdata) continue;
                rdata[rd++] = (uint8_t)n;
                for (size_t i = 0; i < n; i++)
                    rdata[rd++] = (uint8_t)d->mdns.records[r][i];
            }
            if (rd > 0) {
                if (!dns_rr_header(out, cap, pos, instance_fqdn, 16,
                                   (uint16_t)rd) ||
                    *pos + rd > cap) return 0;
                for (size_t i = 0; i < rd; i++) out[(*pos)++] = rdata[i];
                (*answers)++;
            }
        }
        return 1;
    }
    if (same_text(query_name, host) && (qtype == 28 || qtype == 255)) {
        uint8_t rdata[16];
        for (unsigned i = 0; i < 16; i++) rdata[i] = 0;
        rdata[0] = 0xfe;
        rdata[1] = 0x80;
        uint8_t eui[8] = {
            (uint8_t)(d->mac[0] ^ 0x02u), d->mac[1], d->mac[2], 0xff,
            0xfe, d->mac[3], d->mac[4], d->mac[5]
        };
        for (unsigned i = 0; i < 8; i++) rdata[8 + i] = eui[i];
        if (!dns_rr_header(out, cap, pos, host_fqdn, 28, 16) ||
            *pos + 16 > cap) return 0;
        for (unsigned i = 0; i < 16; i++) out[(*pos)++] = rdata[i];
        (*answers)++;
    }
    (void)instance;
    return 1;
}

int jr_net407_mdns_handle(struct jr_net407 *d, const uint8_t *query,
                          size_t qlen, uint8_t *answer, size_t cap,
                          size_t *used)
{
    if (used) *used = 0;
    if (!d || !d->active || !d->mdns.active || !query || !answer ||
        !used || qlen < 12 || cap < 12) return 0;
    if (query[2] & 0x80) return 0; /* ignore responses */
    uint16_t qdcount = (uint16_t)(((uint16_t)query[4] << 8) | query[5]);
    if (!qdcount) return 0;
    char service[JR_NET407_MDNS_LABEL + 32];
    char host_name[JR_NET407_MDNS_LABEL + 16];
    size_t p = 0;
    const char *service_labels[3] = {"_allplay", "_tcp", "local"};
    size_t service_lengths[3] = {8, 4, 5};
    for (unsigned i = 0; i < 3; i++) {
        if (p && p + 1 < sizeof service) service[p++] = '.';
        if (p + service_lengths[i] >= sizeof service) return 0;
        for (size_t j = 0; j < service_lengths[i]; j++)
            service[p++] = lower_ascii(service_labels[i][j]);
    }
    service[p] = 0;
    p = 0;
    for (unsigned i = 0; i < 2; i++) {
        if (i) host_name[p++] = '.';
        const char *s = i ? "local" : d->mdns.instance;
        size_t n = text_length(s);
        if (p + n >= sizeof host_name) return 0;
        for (size_t j = 0; j < n; j++)
            host_name[p++] = lower_ascii(s[j]);
    }
    host_name[p] = 0;
    char instance_fqdn[128], host_fqdn[128];
    p = 0;
    for (unsigned i = 0; i < 4; i++) {
        if (p && p + 1 < sizeof instance_fqdn)
            instance_fqdn[p++] = '.';
        const char *s = i == 0 ? d->mdns.instance :
            i == 1 ? "_allplay" : i == 2 ? "_tcp" : "local";
        size_t n = text_length(s);
        if (p + n >= sizeof instance_fqdn) return 0;
        for (size_t j = 0; j < n; j++) instance_fqdn[p++] = s[j];
    }
    instance_fqdn[p] = 0;
    p = 0;
    for (unsigned i = 0; i < 2; i++) {
        if (i) host_fqdn[p++] = '.';
        const char *s = i ? "local" : d->mdns.instance;
        size_t n = text_length(s);
        if (p + n >= sizeof host_fqdn) return 0;
        for (size_t j = 0; j < n; j++) host_fqdn[p++] = s[j];
    }
    host_fqdn[p] = 0;
    char instance_lower[128];
    p = 0;
    for (unsigned i = 0; instance_fqdn[i] && p + 1 < sizeof instance_lower; i++)
        instance_lower[p++] = lower_ascii(instance_fqdn[i]);
    instance_lower[p] = 0;

    for (unsigned i = 0; i < 12; i++) answer[i] = 0;
    answer[0] = query[0];
    answer[1] = query[1];
    answer[2] = 0x84;
    answer[3] = 0x00;
    size_t pos = 12;
    unsigned answers = 0;
    size_t offset = 12;
    for (unsigned q = 0; q < qdcount; q++) {
        char qname[256];
        if (!dns_decode_name(query, qlen, &offset, qname, sizeof qname))
            return 0;
        if (offset + 4 > qlen) return 0;
        uint16_t qtype = (uint16_t)(((uint16_t)query[offset] << 8) |
                                    query[offset + 1]);
        offset += 4;
        int instance_match = same_text(qname, instance_lower);
        const char *qtarget = instance_match ? instance_lower : qname;
        if (same_text(qtarget, service)) {
            if (!mdns_add_record(d, answer, cap, &pos, &answers, service,
                                 qtype, instance_lower, service,
                                 host_name, instance_fqdn, host_fqdn))
                return 0;
        } else if (instance_match) {
            if (!mdns_add_record(d, answer, cap, &pos, &answers, instance_lower,
                                 qtype, instance_lower, service,
                                 host_name, instance_fqdn, host_fqdn))
                return 0;
        } else if (same_text(qname, host_name)) {
            if (!mdns_add_record(d, answer, cap, &pos, &answers, host_name,
                                 qtype, instance_lower, service,
                                 host_name, instance_fqdn, host_fqdn))
                return 0;
        }
    }
    if (!answers) return 0;
    answer[6] = (uint8_t)(answers >> 8);
    answer[7] = (uint8_t)answers;
    *used = pos;
    d->mdns_answers++;
    return 1;
}

void *jr_net407_mdns_start(void *ctx, const char *name, uint16_t port,
                           const char *const *records, size_t count)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->active || !d->backend || !d->backend->udp_bind ||
        !d->backend->udp_close || d->mdns.active || !name || !name[0] ||
        !port || !records || !count || count > JR_NET407_MDNS_RECORDS)
        return NULL;
    char label[JR_NET407_MDNS_LABEL];
    sanitize_label(label, sizeof label, name);
    size_t len = text_length(label);
    if (!valid_dns_label(label, len)) return NULL;
    for (unsigned i = 0; i < count; i++) {
        size_t rlen = text_length(records[i]);
        if (!records[i] || !rlen || rlen >= JR_NET407_MDNS_RECORD_LEN)
            return NULL;
    }
    uint16_t bound = 0;
    void *udp = d->backend->udp_bind(d->backend->ctx, 5353, &bound);
    if (!udp || bound != 5353) {
        if (udp) d->backend->udp_close(d->backend->ctx, udp);
        return NULL;
    }
    clear_bytes(&d->mdns, sizeof d->mdns);
    d->mdns.udp = udp;
    copy_limited(d->mdns.instance, sizeof d->mdns.instance, label);
    for (unsigned i = 0; i < count; i++) {
        size_t rlen = text_length(records[i]);
        for (size_t j = 0; j <= rlen; j++)
            d->mdns.records[i][j] = records[i][j];
        d->mdns.record_lengths[i] = (unsigned char)rlen;
    }
    d->mdns.record_count = (unsigned)count;
    d->mdns.port = port;
    d->mdns.active = 1;
    return &d->mdns;
}

void jr_net407_mdns_stop(void *ctx, void *handle)
{
    struct jr_net407 *d = ctx;
    if (!d || !d->backend || !d->backend->udp_close) return;
    if (handle != &d->mdns || !d->mdns.active) return;
    if (d->mdns.udp) d->backend->udp_close(d->backend->ctx, d->mdns.udp);
    clear_bytes(&d->mdns, sizeof d->mdns);
}

int jr_net407_mdns_poll(struct jr_net407 *d, int timeout_ms)
{
    if (!d || !d->active || !d->mdns.active || !d->mdns.udp ||
        timeout_ms < 0 || !d->backend || !d->backend->udp_recv ||
        !d->backend->udp_reply) return -1;
    uint8_t query[512], answer[512];
    int rc = d->backend->udp_recv(d->backend->ctx, d->mdns.udp, query,
                                  sizeof query, timeout_ms);
    if (rc < 0) return -1;
    if (rc == 0) return 0;
    if ((size_t)rc > sizeof query) return -1;
    size_t used = 0;
    if (!jr_net407_mdns_handle(d, query, (size_t)rc, answer, sizeof answer,
                               &used))
        return 0;
    if (used && d->backend->udp_reply(d->backend->ctx, d->mdns.udp, answer,
                                      used) != 1)
        return -1;
    return used ? 1 : 0;
}
