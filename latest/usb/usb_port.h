#ifndef JARMIN_USB_PORT_H
#define JARMIN_USB_PORT_H
#include "usb_table_lifecycle.h"

/* One selected host-controller interface. The provider serializes I/O and
 * completes or cancels reads before returning, including at timeout.
 * A timeout with no data returns zero with *done == 0. */
struct jarmin_usb_port_ops {
    struct jarmin_usb_ops session;
    int (*bulk_read)(void *ctx, uint8_t endpoint, void *buffer, size_t size,
                     int timeout_ms, size_t *done);
};

int jarmin_usb_port_start(struct jarmin_usb_table_lifecycle *, uint32_t *, size_t,
                          const struct jarmin_usb_port_ops *, void *,
                          const uint8_t *, size_t, uint8_t, uint8_t, void *);
#endif

