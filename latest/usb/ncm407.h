#ifndef JR_NCM407_H
#define JR_NCM407_H
#include <stddef.h>
#include <stdint.h>
#include "net407.h"
#include "radio_io.h"

/* Production NCM/mDNS network backend for the USB device iPhone role.
 *
 * NCM NTB16 frames are carried over the device-role bulk stream (normally
 * jr_r8_usb407_stream()). The module implements the NCM data path, CDC NCM
 * control requests and function descriptors, Ethernet/IPv6 with ICMPv6
 * neighbour discovery, UDP sockets and a minimal TCP server/client state
 * machine. Its jr_net407_backend callbacks are passed to jr_net407_init().
 * The stream must be pinned by the device role for the current attachment;
 * jr_ncm407_abort() marks the interface closed and wakes blocked calls on
 * detach or OEM return, and the next ncm_bind starts with clean state. */
enum {
    JR_NCM407_NTB_MAX = 2048,
    JR_NCM407_NTB_MIN = 1542,
    JR_NCM407_NTB_INPUT_MAX = 4096,
    JR_NCM407_FRAME_MAX = 1536,
    JR_NCM407_MAX_DATAGRAM = 1514,
    JR_NCM407_UDP_SOCKETS = 4,
    JR_NCM407_UDP_QUEUE = 2,
    JR_NCM407_UDP_PAYLOAD = 512,
    JR_NCM407_TCP_LISTENERS = 4,
    JR_NCM407_TCP_CONNECTIONS = 4,
    JR_NCM407_TCP_BUFFER = 1024,
    JR_NCM407_NEIGHBORS = 4
};

struct jr_ncm407_config {
    void *ctx;
    /* Pinned NCM bulk IN/OUT stream from the USB device role. */
    const struct jr_device_stream *stream;
    /* Monotonic millisecond clock for bounded waits and retransmission. */
    uint32_t (*time_ms)(void *);
    /* Optional hook called when abort/unbind must break a blocked receive. */
    void (*wake)(void *);
};

struct jr_ncm407_udp_packet {
    uint8_t data[JR_NCM407_UDP_PAYLOAD];
    uint16_t len, src_port;
    uint8_t src[16], mac[6];
};

struct jr_ncm407_udp {
    int active, stopped, closed;
    uint16_t port;
    struct jr_ncm407_udp_packet queue[JR_NCM407_UDP_QUEUE];
    unsigned head, count;
    uint8_t last_src[16], last_mac[6];
    uint16_t last_port;
    int have_last;
};

struct jr_ncm407_tcp_listener;

struct jr_ncm407_tcp_conn {
    int active, stopped, reset, peer_closed, fin_pending, fin_sent;
    int state, accepted;
    uint16_t local_port, remote_port;
    uint8_t remote[16], remote_mac[6];
    uint32_t snd_una, snd_nxt, rcv_nxt;
    uint16_t peer_wnd, mss, retries;
    uint8_t rx_buf[JR_NCM407_TCP_BUFFER];
    size_t rx_len;
    uint8_t tx_buf[JR_NCM407_TCP_BUFFER];
    size_t tx_len, tx_sent;
    uint32_t last_tx_ms;
    struct jr_ncm407_tcp_listener *owner;
};

struct jr_ncm407_tcp_listener {
    int active, stopped;
    uint16_t port;
};

struct jr_ncm407_neighbor {
    int valid;
    uint8_t ip[16], mac[6];
};

struct jr_ncm407 {
    struct jr_net407_backend backend;
    struct jr_ncm407_config cfg;
    int initialized, active, aborted;
    char ifname[64];
    uint8_t mac[6], ipv6[16];
    uint16_t tx_seq, ntb_in_size, max_datagram_size, packet_filter;
    uint32_t iss_counter;
    uint8_t rx_ntb[JR_NCM407_NTB_MAX];
    size_t rx_len, rx_expected;
    uint8_t tx_ntb[JR_NCM407_NTB_MAX];
    uint8_t tx_frame[JR_NCM407_FRAME_MAX];
    struct jr_ncm407_neighbor neighbors[JR_NCM407_NEIGHBORS];
    unsigned neighbor_next;
    struct jr_ncm407_udp udp[JR_NCM407_UDP_SOCKETS];
    struct jr_ncm407_tcp_listener listeners[JR_NCM407_TCP_LISTENERS];
    struct jr_ncm407_tcp_conn conns[JR_NCM407_TCP_CONNECTIONS];
    uint32_t rx_ntbs, tx_ntbs, rx_frames, tx_frames, rx_errors;
    uint32_t udp_rx, tcp_rx;
};

int jr_ncm407_init(struct jr_ncm407 *, const struct jr_ncm407_config *);
const struct jr_net407_backend *jr_ncm407_backend(struct jr_ncm407 *);
int jr_ncm407_active(const struct jr_ncm407 *);
/* Abort the current attachment session without freeing handles; blocked calls
 * return their safe failure/timeout values and close remains valid. */
void jr_ncm407_abort(struct jr_ncm407 *);
/* Service incoming NCM frames (1 processed, 0 timeout, -1 error). */
int jr_ncm407_poll(struct jr_ncm407 *, int timeout_ms);
/* Handle CDC NCM class interface requests. Returns 1 for a reply or status
 * acknowledgement (used bytes in reply/used), 0 if not an NCM request, -1 to
 * stall. OUT data is supplied through data/data_len when available; wValue is
 * accepted as a fallback for SET requests that carry the value there. */
int jr_ncm407_control(struct jr_ncm407 *, const uint8_t setup[8],
                      const uint8_t *data, size_t data_len,
                      uint8_t *reply, size_t cap, size_t *used);
/* Build the NCM function descriptor bundle or a complete configuration
 * descriptor. Returns descriptor length, or 0 when cap is too small. */
size_t jr_ncm407_function_descriptor(uint8_t *out, size_t cap,
                                     uint8_t control_if, uint8_t data_if,
                                     uint8_t notify_ep, uint8_t in_ep,
                                     uint8_t out_ep, uint16_t max_packet);
size_t jr_ncm407_config_descriptor(uint8_t *out, size_t cap,
                                   uint8_t config_value, uint8_t control_if,
                                   uint8_t data_if, uint8_t notify_ep,
                                   uint8_t in_ep, uint8_t out_ep,
                                   uint16_t max_packet);
#endif
