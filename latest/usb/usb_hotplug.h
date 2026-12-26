#ifndef JARMIN_USB_HOTPLUG_H
#define JARMIN_USB_HOTPLUG_H
#include "usb_port.h"

/* One authoritative current snapshot after enumeration or disconnect.
 * Index 0 is dashboard, 1 faceplate. Zero generation means absent.
 * The OEM provider supplies only a verified phone data interface, pins its
 * operations/context until release and increments generation on reconnect.
 * Serialize notifications and quiesce engine calls before table changes. */
struct jarmin_phone_port {
    uint32_t generation;
    const struct jarmin_usb_port_ops *ops;
    void *ctx;
    const uint8_t *configuration;
    size_t length;
    void *handle;
    uint8_t iface, alternate;
};
struct jarmin_usb_router {
    struct jarmin_usb_table_lifecycle transport;
    uint32_t generation;
    unsigned slot;
};
/* Returns 0/1 for selected port, 2 for no phone, negative on failure.
 * Initialize router to zero and keep the same bridge table for its lifetime. */
int jarmin_usb_ports_changed(struct jarmin_usb_router *, uint32_t *, size_t,
                             const struct jarmin_phone_port ports[2]);
#endif

