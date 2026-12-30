#include "../usb/net407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake_conn {
    uint8_t data[64];
    size_t len, pos;
    int mode; /* 0 data, 1 timeout, 2 error */
};

struct fake_udp {
    uint16_t port;
    uint8_t query[512];
    size_t query_len;
    int mode;
    uint8_t reply[512];
    size_t reply_len;
    int closed;
};

struct fake {
    int ncm_bind_calls, ncm_unbind_calls, ncm_fail;
    char ifname[64];
    uint8_t mac[6];
    int listener;
    struct fake_conn conn;
    int listen_calls, accept_calls, read_calls, write_calls;
    int stop_calls, close_calls;
    int accept_fail, write_fail;
    struct fake_udp udp[4];
    unsigned udp_count;
    int udp_bind_calls, udp_recv_calls, udp_reply_calls, udp_close_calls;
    int udp_reply_fail;
};

static int ncm_bind(void *ctx, const char *name, const uint8_t mac[6])
{
    struct fake *f = ctx;
    f->ncm_bind_calls++;
    if (f->ncm_fail) return 0;
    strcpy(f->ifname, name);
    memcpy(f->mac, mac, 6);
    return 1;
}

static void ncm_unbind(void *ctx, const char *name)
{
    struct fake *f = ctx;
    assert(!strcmp(name, f->ifname));
    f->ncm_unbind_calls++;
}

static void *tcp_listen(void *ctx, const char *host, uint16_t port,
                        uint16_t *bound)
{
    struct fake *f = ctx;
    assert(host && port && bound);
    *bound = port;
    f->listen_calls++;
    return &f->listener;
}

static void *tcp_accept(void *ctx, void *listener, int timeout)
{
    struct fake *f = ctx;
    assert(listener == &f->listener && timeout == 50);
    f->accept_calls++;
    if (f->accept_fail) return NULL;
    f->conn.pos = 0;
    return &f->conn;
}

static int tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    struct fake *f = ctx;
    assert(handle == &f->conn);
    (void)timeout;
    f->read_calls++;
    if (f->conn.mode == 2) return -1;
    if (f->conn.mode == 1) return 0;
    size_t left = f->conn.len - f->conn.pos;
    size_t take = left < n ? left : n;
    memcpy(buf, f->conn.data + f->conn.pos, take);
    f->conn.pos += take;
    return (int)take;
}

static int tcp_write(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    struct fake *f = ctx;
    assert(handle == &f->conn && data && n);
    f->write_calls++;
    if (f->write_fail) return 0;
    assert(n == 3 && !memcmp(data, "ABC", 3));
    return 1;
}

static void tcp_stop(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == &f->conn || handle == &f->listener);
    f->stop_calls++;
}

static void tcp_close(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == &f->conn || handle == &f->listener);
    f->close_calls++;
}

static void *udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    struct fake *f = ctx;
    assert(port && bound && f->udp_count < 4);
    struct fake_udp *u = &f->udp[f->udp_count++];
    memset(u, 0, sizeof *u);
    u->port = port;
    *bound = port;
    f->udp_bind_calls++;
    return u;
}

static int udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    struct fake *f = ctx;
    struct fake_udp *u = handle;
    (void)timeout;
    f->udp_recv_calls++;
    if (u->mode == 2) return -1;
    if (u->mode == 1) return 0;
    if (u->query_len > n) return -1;
    memcpy(buf, u->query, u->query_len);
    size_t len = u->query_len;
    u->query_len = 0;
    return (int)len;
}

static int udp_reply(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    struct fake *f = ctx;
    struct fake_udp *u = handle;
    f->udp_reply_calls++;
    if (f->udp_reply_fail || n > sizeof u->reply) return 0;
    memcpy(u->reply, data, n);
    u->reply_len = n;
    return 1;
}

static void udp_close(void *ctx, void *handle)
{
    struct fake *f = ctx;
    struct fake_udp *u = handle;
    u->closed = 1;
    f->udp_close_calls++;
}

static void init_backend(struct jr_net407_backend *b, struct fake *f)
{
    memset(b, 0, sizeof *b);
    b->ctx = f;
    b->ncm_bind = ncm_bind;
    b->ncm_unbind = ncm_unbind;
    b->tcp_listen = tcp_listen;
    b->tcp_accept = tcp_accept;
    b->tcp_read = tcp_read;
    b->tcp_write = tcp_write;
    b->tcp_stop = tcp_stop;
    b->tcp_close = tcp_close;
    b->udp_bind = udp_bind;
    b->udp_recv = udp_recv;
    b->udp_reply = udp_reply;
    b->udp_close = udp_close;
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

static int contains(const uint8_t *haystack, size_t hlen, const void *needle,
                    size_t nlen)
{
    const uint8_t *n = needle;
    if (!nlen || nlen > hlen) return 0;
    for (size_t i = 0; i + nlen <= hlen; i++)
        if (!memcmp(haystack + i, n, nlen)) return 1;
    return 0;
}

static size_t build_query(uint8_t *p, uint16_t id, uint16_t qtype,
                          const char *name)
{
    memset(p, 0, 512);
    size_t n = 0;
    put16(p, &n, id);
    put16(p, &n, 0);
    put16(p, &n, 1); /* QDCOUNT */
    put16(p, &n, 0);
    put16(p, &n, 0);
    put16(p, &n, 0);
    put_name(p, &n, name);
    put16(p, &n, qtype);
    put16(p, &n, 1);
    return n;
}

static struct fake_udp *udp_with_port(struct fake *f, uint16_t port)
{
    for (unsigned i = 0; i < f->udp_count; i++)
        if (f->udp[i].port == port) return &f->udp[i];
    return NULL;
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

int main(void)
{
    struct fake f;
    memset(&f, 0, sizeof f);
    struct jr_net407_backend backend;
    init_backend(&backend, &f);
    struct jr_net407 d;
    memset(&d, 0, sizeof d);
    assert(jr_net407_init(NULL, &backend) < 0);
    assert(jr_net407_init(&d, NULL) < 0);
    struct jr_net407_backend bad = backend;
    bad.tcp_read = NULL;
    assert(jr_net407_init(&d, &bad) < 0);
    bad = backend;
    bad.udp_reply = NULL;
    assert(jr_net407_init(&d, &bad) < 0);
    bad = backend;
    bad.ncm_bind = NULL;
    assert(jr_net407_init(&d, &bad) < 0);
    assert(jr_net407_init(&d, &backend) == 0);
    const struct rhb_net *net = jr_net407_net(&d);
    assert(net && net->ctx == &d && net->tcp_listen && net->tcp_accept &&
           net->tcp_read && net->tcp_write && net->tcp_stop &&
           net->tcp_close && net->udp_bind && net->udp_recv &&
           net->udp_reply && net->udp_close);
    assert(!jr_net407_ncm_ready(&d) && !jr_net407_mac(&d) &&
           !jr_net407_ipv6(&d));

    struct rhb_phone p;
    phone(&p, "ipad-test");
    struct rhb_ncm ncm;
    f.ncm_fail = 1;
    assert(jr_net407_ncm_prepare(&d, &p, "ncm0", &ncm) == 0);
    assert(!jr_net407_ncm_ready(&d));
    f.ncm_fail = 0;
    assert(jr_net407_ncm_prepare(&d, &p, NULL, &ncm) == 1);
    assert(jr_net407_ncm_ready(&d));
    assert(!strcmp(ncm.ifname, "ncm0"));
    assert(strlen(ncm.mac) == 17 && ncm.mac[2] == ':' &&
           ncm.mac[5] == ':' && ncm.mac[8] == ':' &&
           ncm.mac[11] == ':' && ncm.mac[14] == ':');
    assert(ncm.mac[0] == '0' && ncm.mac[1] == '2');
    assert(!strcmp(ncm.ipv6, jr_net407_ipv6(&d)));
    assert(!strncmp(ncm.ipv6, "fe80::", 6) && strstr(ncm.ipv6, "ff:fe"));
    assert(!strcmp(f.ifname, "ncm0") && !memcmp(f.mac, jr_net407_mac(&d), 6));
    assert(!memcmp(jr_net407_mac(&d), f.mac, 6));
    uint8_t mac[6];
    assert(jr_net407_network_mac(&d, "ncm0", mac) == 1 &&
           !memcmp(mac, f.mac, 6));
    assert(jr_net407_network_mac(&d, "other0", mac) == 0);
    char ipv6[8];
    assert(jr_net407_network_ipv6(&d, "ncm0", ipv6, sizeof ipv6) == 0);
    char ipv6_full[80];
    assert(jr_net407_network_ipv6(&d, "ncm0", ipv6_full,
                                  sizeof ipv6_full) == 1 &&
           !strcmp(ipv6_full, ncm.ipv6));
    struct rhb_phone p2;
    phone(&p2, "ipad-other");
    struct fake f2;
    memset(&f2, 0, sizeof f2);
    struct jr_net407_backend backend2;
    init_backend(&backend2, &f2);
    struct jr_net407 d2;
    assert(jr_net407_init(&d2, &backend2) == 0);
    struct rhb_ncm ncm2;
    assert(jr_net407_ncm_prepare(&d2, &p2, "usb0", &ncm2) == 1 &&
           strcmp(ncm2.mac, ncm.mac) != 0 && !strcmp(ncm2.ifname, "usb0"));
    assert(jr_net407_ncm_prepare(&d, &p, "bad name", &ncm) == 0);
    char long_name[80];
    memset(long_name, 'a', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    assert(jr_net407_ncm_prepare(&d, &p, long_name, &ncm) == 0);
    assert(jr_net407_ncm_prepare(&d, &p, "usb1", &ncm) == 1 &&
           f.ncm_unbind_calls == 1 && !strcmp(ncm.ifname, "usb1"));

    void *listener = net->tcp_listen(net->ctx, "0.0.0.0", 8080, NULL);
    assert(listener && f.listen_calls == 1);
    assert(net->tcp_listen(net->ctx, "0.0.0.0", 0, NULL) == NULL);
    f.accept_fail = 1;
    assert(net->tcp_accept(net->ctx, listener, 50) == NULL);
    f.accept_fail = 0;
    assert(net->tcp_accept(net->ctx, listener, -1) == NULL);
    void *conn = net->tcp_accept(net->ctx, listener, 50);
    assert(conn && f.accept_calls == 2);
    memcpy(f.conn.data, "HELLO", 5);
    f.conn.len = 5;
    uint8_t buf[16];
    assert(net->tcp_read(net->ctx, conn, buf, sizeof buf, 25) == 5 &&
           !memcmp(buf, "HELLO", 5));
    f.conn.mode = 1;
    assert(net->tcp_read(net->ctx, conn, buf, sizeof buf, 25) == 0);
    f.conn.mode = 2;
    assert(net->tcp_read(net->ctx, conn, buf, sizeof buf, 25) == -1);
    assert(net->tcp_read(net->ctx, conn, buf, sizeof buf, 25) == -1);
    assert(net->tcp_read(net->ctx, conn, NULL, 4, 25) == -1);
    net->tcp_close(net->ctx, conn);
    assert(f.close_calls == 1);
    net->tcp_close(net->ctx, conn);
    assert(f.close_calls == 1);
    f.conn.mode = 0;
    conn = net->tcp_accept(net->ctx, listener, 50);
    assert(conn);
    assert(net->tcp_write(net->ctx, conn,
                          (const uint8_t *)"ABC", 3) == 1);
    net->tcp_stop(net->ctx, conn);
    assert(f.stop_calls == 1);
    net->tcp_stop(net->ctx, conn);
    assert(f.stop_calls == 1);
    net->tcp_close(net->ctx, conn);
    assert(f.close_calls == 2);
    conn = net->tcp_accept(net->ctx, listener, 50);
    assert(conn);
    f.write_fail = 1;
    assert(net->tcp_write(net->ctx, conn,
                          (const uint8_t *)"ABC", 3) == 0);
    f.write_fail = 0;
    net->tcp_close(net->ctx, conn);
    assert(f.close_calls == 3);
    net->tcp_stop(net->ctx, listener);
    assert(f.stop_calls == 2);
    assert(net->tcp_accept(net->ctx, listener, 50) == NULL);
    net->tcp_close(net->ctx, listener);
    assert(f.close_calls == 4);

    int udp_listener_fail = 0;
    (void)udp_listener_fail;
    void *udp = net->udp_bind(net->ctx, 4000, NULL);
    assert(udp);
    struct fake_udp *u4 = udp_with_port(&f, 4000);
    assert(u4);
    memcpy(u4->query, "UDPDATA", 7);
    u4->query_len = 7;
    assert(net->udp_recv(net->ctx, udp, buf, sizeof buf, 10) == 7 &&
           !memcmp(buf, "UDPDATA", 7));
    u4->mode = 1;
    assert(net->udp_recv(net->ctx, udp, buf, sizeof buf, 10) == 0);
    u4->mode = 2;
    assert(net->udp_recv(net->ctx, udp, buf, sizeof buf, 10) == -1);
    u4->mode = 0;
    assert(net->udp_reply(net->ctx, udp,
                          (const uint8_t *)"OK!", 3) == 1);
    f.udp_reply_fail = 1;
    assert(net->udp_reply(net->ctx, udp,
                          (const uint8_t *)"OK!", 3) == 0);
    f.udp_reply_fail = 0;
    net->udp_close(net->ctx, udp);
    assert(u4->closed);
    assert(net->udp_recv(net->ctx, udp, buf, sizeof buf, 10) == -1);

    /* mDNS responder: service PTR, instance SRV/TXT and host AAAA. */
    struct jr_net407 d3;
    struct fake f3;
    memset(&f3, 0, sizeof f3);
    struct jr_net407_backend backend3;
    init_backend(&backend3, &f3);
    assert(jr_net407_init(&d3, &backend3) == 0);
    assert(jr_net407_ncm_prepare(&d3, &p, "ncm0", &ncm) == 1);
    const char *records[2] = {"model=Jarmin", "fw=4.07"};
    const char *many[5] = {"a", "b", "c", "d", "e"};
    assert(jr_net407_mdns_start(&d3, NULL, 8080, records, 2) == NULL);
    assert(jr_net407_mdns_start(&d3, "Jarmin", 0, records, 2) == NULL);
    assert(jr_net407_mdns_start(&d3, "Jarmin", 8080, NULL, 2) == NULL);
    assert(jr_net407_mdns_start(&d3, "Jarmin", 8080, records, 0) == NULL);
    assert(jr_net407_mdns_start(&d3, "Jarmin", 8080, many, 5) == NULL);
    char long_record[80];
    memset(long_record, 'a', sizeof long_record - 1);
    long_record[sizeof long_record - 1] = 0;
    const char *toolong[1] = {long_record};
    assert(jr_net407_mdns_start(&d3, "Jarmin", 8080, toolong, 1) == NULL);
    void *mdns = jr_net407_mdns_start(&d3, "Jarmin", 8080, records, 2);
    assert(mdns);
    assert(jr_net407_mdns_start(&d3, "Jarmin", 8080, records, 2) == NULL);
    struct fake_udp *u53 = udp_with_port(&f3, 5353);
    assert(u53);
    uint8_t query[512], answer[512];
    size_t qlen, used = 99;
    qlen = build_query(query, 0x1234, 12, "_allplay._tcp.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 1 && used > 12);
    assert(answer[0] == 0x12 && answer[1] == 0x34 &&
           answer[2] == 0x84 && answer[3] == 0x00);
    assert(answer[6] == 0 && answer[7] == 1);
    assert(contains(answer, used,
                    "\x06Jarmin\x08_allplay\x04_tcp\x05local", 27));
    qlen = build_query(query, 0x2222, 33, "jarmin._allplay._tcp.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 1);
    assert(contains(answer, used, "\x06Jarmin\x05local", 13));
    const uint8_t srv_fixed[] = {0, 0, 0, 0, 0x1f, 0x90};
    assert(contains(answer, used, srv_fixed, sizeof srv_fixed));
    qlen = build_query(query, 0x3333, 16, "jarmin._allplay._tcp.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 1);
    assert(contains(answer, used, "\x0cmodel=Jarmin", 13));
    assert(contains(answer, used, "\x07" "fw=4.07", 8));
    qlen = build_query(query, 0x4444, 28, "jarmin.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 1);
    const uint8_t aaaa_type[] = {0x00, 0x1c, 0x00, 0x01};
    assert(contains(answer, used, aaaa_type, sizeof aaaa_type));
    const uint8_t aaaa_prefix[] = {0x00, 0x10, 0xfe, 0x80};
    assert(contains(answer, used, aaaa_prefix, sizeof aaaa_prefix));
    qlen = build_query(query, 0x5555, 1, "other.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 0 && used == 0);
    qlen = build_query(query, 0x6666, 12, "_allplay._tcp.local");
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer, 20, &used) == 0 &&
           used == 0);
    qlen = build_query(query, 0x7777, 12, "_allplay._tcp.local");
    memcpy(u53->query, query, qlen);
    u53->query_len = qlen;
    u53->mode = 0;
    assert(jr_net407_mdns_poll(&d3, 10) == 1);
    assert(u53->reply_len > 12 && u53->reply[0] == 0x77 &&
           contains(u53->reply, u53->reply_len, "\x06Jarmin", 7));
    u53->mode = 1;
    assert(jr_net407_mdns_poll(&d3, 10) == 0);
    u53->mode = 2;
    assert(jr_net407_mdns_poll(&d3, 10) == -1);
    jr_net407_mdns_stop(&d3, mdns);
    assert(u53->closed && !d3.mdns.active);
    assert(jr_net407_mdns_handle(&d3, query, qlen, answer,
                                 sizeof answer, &used) == 0);

    /* Shutdown closes mDNS/handles, unbinds NCM and is idempotent. */
    struct jr_net407 d4;
    struct fake f4;
    memset(&f4, 0, sizeof f4);
    struct jr_net407_backend backend4;
    init_backend(&backend4, &f4);
    assert(jr_net407_init(&d4, &backend4) == 0);
    assert(jr_net407_ncm_prepare(&d4, &p, "ncm0", &ncm) == 1);
    void *udp4 = net->udp_bind(&d4, 4100, NULL);
    assert(udp4);
    void *list4 = net->tcp_listen(&d4, "::", 8181, NULL);
    assert(list4);
    void *conn4 = net->tcp_accept(&d4, list4, 50);
    assert(conn4);
    void *mdns4 = jr_net407_mdns_start(&d4, "Jarmin", 8080, records, 2);
    assert(mdns4);
    assert(jr_net407_ncm_prepare(&d4, &p, "usb2", &ncm) == 1);
    assert(f4.close_calls == 2 && f4.udp_close_calls == 2 &&
           f4.ncm_unbind_calls == 1 && !strcmp(ncm.ifname, "usb2"));
    assert(jr_net407_ncm_ready(&d4));
    udp4 = net->udp_bind(&d4, 4100, NULL);
    assert(udp4);
    list4 = net->tcp_listen(&d4, "::", 8181, NULL);
    assert(list4);
    conn4 = net->tcp_accept(&d4, list4, 50);
    assert(conn4);
    mdns4 = jr_net407_mdns_start(&d4, "Jarmin", 8080, records, 2);
    assert(mdns4);
    jr_net407_shutdown(&d4);
    assert(f4.close_calls == 4 && f4.udp_close_calls == 4 &&
           f4.ncm_unbind_calls == 2);
    assert(!d4.ncm_ready && !d4.active && !d4.mdns.active);
    assert(jr_net407_net(&d4) == NULL);
    jr_net407_shutdown(&d4);
    assert(f4.close_calls == 4 && f4.udp_close_calls == 4 &&
           f4.ncm_unbind_calls == 2);

    puts("PASS net407: NCM/MAC/IPv6, rhb_net handles, mDNS PTR/SRV/TXT/AAAA");
    return 0;
}
