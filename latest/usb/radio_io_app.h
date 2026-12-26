#ifndef JARMIN_RADIO_IO_APP_H
#define JARMIN_RADIO_IO_APP_H
#include "radio_autostart.h"
#include "radio_io.h"

/* Caller updates inactive port records after enumeration, before the event.
 * Keep each handle, proxy, descriptor and channel pinned through release.
 * A reconnect needs a fresh proxy and a handle unique to the attachment. */
struct jr_attachment {
    struct jr_proxy *proxy;
    const uint8_t *configuration;
    size_t length;
    void *handle;
    uint8_t iface, alternate;
};
int jr_app_event(struct jarmin_radio_app *, uint32_t *, size_t, const uint8_t *,
                 size_t, struct jr_attachment ports[2], int *, int *);
#endif

