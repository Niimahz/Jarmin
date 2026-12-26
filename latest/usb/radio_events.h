#ifndef JARMIN_RADIO_EVENTS_H
#define JARMIN_RADIO_EVENTS_H
#include "usb_hotplug.h"
enum { JARMIN_RADIO_EVENT_SIZE = 16 };
struct jarmin_radio_state {
    uint32_t serial;
    uint32_t generation[2];
};
/* Serialized OEM enumeration adapter. Device key is stable until detach,
 * nonzero and unique per attachment on that socket. Call after the host
 * driver has identified a phone data interface. Zero key in keys[] is absent.
 * Fence the channel before resetting state. Publish the latest snapshot
 * after carrier errors; retransmission of a snapshot is idempotent. */
struct jarmin_radio_source {
    struct jarmin_radio_state state;
    uint32_t keys[2];
};
int jarmin_radio_snapshot(struct jarmin_radio_source *, const uint32_t keys[2],
                          uint8_t out[JARMIN_RADIO_EVENT_SIZE]);
int jarmin_radio_decode(struct jarmin_radio_state *, const uint8_t *, size_t);
/* Resolve a radio lease into an ARM-side pinned transport proxy. No native
 * pointers cross the wire. Synchronous callers drain receiver I/O first. */
typedef int (*jarmin_resolve_port)(void *, unsigned, uint32_t, struct jarmin_phone_port *);
int jarmin_radio_receive(struct jarmin_radio_state *, struct jarmin_usb_router *,
                         uint32_t *, size_t, const uint8_t *, size_t,
                         jarmin_resolve_port, void *);
#endif

