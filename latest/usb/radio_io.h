#ifndef JARMIN_RADIO_IO_H
#define JARMIN_RADIO_IO_H
#include "usb_hotplug.h"

/* Serialized, ordered request/reply carrier. One request per call, no replay.
 * A transport error fences the channel. Detach cancels and drains outstanding
 * I/O before the provider releases or replaces its device context. */
enum { JR_HEADER = 20, JR_CHUNK = 512 };
struct jr_proxy {
    unsigned slot;
    uint32_t generation;
    void *channel;
    int (*exchange)(void *, const uint8_t *, size_t, uint8_t *, size_t, size_t *);
    uint8_t request[JR_HEADER + JR_CHUNK], reply[JR_HEADER + JR_CHUNK];
    int fenced;
};
/* ARM-local proxies and bridges, indexed by physical socket. */
struct jr_remote_role {
    struct jr_proxy *ports[2];
    const struct rhb_bridge_v1 *bridges[2];
};
extern const struct jr_role_ops jr_remote_roles;
extern const struct jarmin_usb_port_ops jr_proxy_ops;

/* Port is pinned from enumeration through completion. One lease per socket.
 * Dispatch on a worker that may block. Caller supplies separate buffers.
 * A fenced channel must retire its lease and drain/release the OEM interface. */
/* Configured device-side stream. Board code pins these endpoints for the
 * current attachment and cancels outstanding operations on detach/reset. */
struct jr_device_stream {
    void *ctx;
    int (*receive)(void *, uint8_t *, size_t, int, size_t *);
    int (*send)(void *, const uint8_t *, size_t, size_t *);
};
/* Bridge-compatible read/write. Bind a pinned jr_proxy as the open handle. */
int jr_stream_read(void *, void *, uint8_t *, size_t, int);
int jr_stream_write(void *, void *, const uint8_t *, size_t);
/* Supplied only by the local OEM board provider, pinned until teardown.
 * Never derive this from logical slot, peer input or USB device address. */
enum jr_route { JR_UNKNOWN, JR_SHARED_HOST, JR_OTHER_PORT, JR_PORT0_INDEPENDENT };
struct jr_lease {
    struct jarmin_phone_port port;
    uint8_t slot, ep_in, ep_out, claimed;
    uint8_t observed_interrupt_in; 
    uint16_t interrupt_packet;
    /* OEM host adapter supplies a synchronous, bounded read on port.ctx.
     * Timeout = success with zero bytes. Cancel and drain before returning. */
    void *irq_ctx;
    int (*irq_pending)(void *);
    int (*irq_drain)(void *);
    int (*interrupt_read)(void *,uint8_t,uint8_t *,size_t,int,size_t *);
    struct jr_r8 *role;
    const struct jr_device_stream *stream;
    enum jr_route route;
    uint32_t route_generation;
};
/* Read one complete notification from a claimed front host interface.
 * Capacity must cover the endpoint packet. Return 0 on success or idle. */
int jr_interrupt_read(struct jr_proxy *,uint8_t *,size_t,int,size_t *);
int jr_dispatch(struct jr_lease *, uint8_t *, size_t, uint8_t *, size_t, size_t *);
#endif

