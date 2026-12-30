#ifndef JR_NET407_H
#define JR_NET407_H
#include <stddef.h>
#include <stdint.h>
#include "bridge.h"

/* Production AllPlay network adapter: rhb_net over the platform socket
 * backend, NCM interface preparation with locally administered MAC and
 * link-local IPv6 (EUI-64), and an mDNS responder for the AllPlay service.
 * The callbacks matching jr_bridge407_ops can be wired directly:
 * ncm_prepare, network_mac, network_ipv6, mdns_start and mdns_stop. */
struct jr_net407_backend {
    void *ctx;
    int (*ncm_bind)(void *, const char *, const uint8_t [6]);
    void (*ncm_unbind)(void *, const char *);
    void *(*tcp_listen)(void *, const char *, uint16_t, uint16_t *);
    void *(*tcp_accept)(void *, void *, int);
    int (*tcp_read)(void *, void *, uint8_t *, size_t, int);
    int (*tcp_write)(void *, void *, const uint8_t *, size_t);
    void (*tcp_stop)(void *, void *);
    void (*tcp_close)(void *, void *);
    void *(*udp_bind)(void *, uint16_t, uint16_t *);
    int (*udp_recv)(void *, void *, uint8_t *, size_t, int);
    int (*udp_reply)(void *, void *, const uint8_t *, size_t);
    void (*udp_close)(void *, void *);
};

enum { JR_NET407_HANDLES = 8 };
enum { JR_NET407_MDNS_RECORDS = 4 };
enum { JR_NET407_MDNS_LABEL = 48 };
enum { JR_NET407_MDNS_RECORD_LEN = 64 };
enum { JR_NET407_H_TCP_LISTEN = 1, JR_NET407_H_TCP_CONN = 2,
       JR_NET407_H_UDP = 3 };

struct jr_net407_handle {
    void *backend;
    int type, active, stopped;
};

struct jr_net407_mdns {
    void *udp;
    char instance[JR_NET407_MDNS_LABEL];
    char records[JR_NET407_MDNS_RECORDS][JR_NET407_MDNS_RECORD_LEN];
    unsigned char record_lengths[JR_NET407_MDNS_RECORDS];
    unsigned record_count;
    uint16_t port;
    int active;
};

struct jr_net407 {
    struct rhb_net net;
    const struct jr_net407_backend *backend;
    int active, ncm_ready;
    char ifname[64];
    uint8_t mac[6];
    char mac_text[32];
    char ipv6[80];
    struct jr_net407_handle handles[JR_NET407_HANDLES];
    struct jr_net407_mdns mdns;
    unsigned tcp_listeners, tcp_connections, udp_sockets, mdns_answers;
};

int jr_net407_init(struct jr_net407 *, const struct jr_net407_backend *);
const struct rhb_net *jr_net407_net(const struct jr_net407 *);
int jr_net407_ncm_ready(const struct jr_net407 *);
const uint8_t *jr_net407_mac(const struct jr_net407 *);
const char *jr_net407_ipv6(const struct jr_net407 *);
int jr_net407_ncm_prepare(void *, const struct rhb_phone *, const char *,
                          struct rhb_ncm *);
int jr_net407_network_mac(void *, const char *, uint8_t [6]);
int jr_net407_network_ipv6(void *, const char *, char *, size_t);
void *jr_net407_mdns_start(void *, const char *, uint16_t,
                           const char *const *, size_t);
void jr_net407_mdns_stop(void *, void *);
int jr_net407_mdns_handle(struct jr_net407 *, const uint8_t *, size_t,
                          uint8_t *, size_t, size_t *);
int jr_net407_mdns_poll(struct jr_net407 *, int timeout_ms);
/* Stop mDNS, close every live handle and unbind the NCM interface. Idempotent;
 * blocked backend calls are expected to wake through the backend close/unbind
 * path. */
void jr_net407_shutdown(struct jr_net407 *);
#endif
