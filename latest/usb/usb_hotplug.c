#include "usb_hotplug.h"

int jarmin_usb_ports_changed(struct jarmin_usb_router *r, uint32_t *table,
                             size_t bytes, const struct jarmin_phone_port ports[2])
{
    if (!r || !ports || !table)
        return -1;
    if (r->generation) {
        const struct jarmin_phone_port *p = &ports[r->slot];
        if (r->slot <= 1 && r->transport.bound &&
            r->transport.session.state == 1 &&
            p->generation == r->generation &&
            p->handle == r->transport.bridge.handle)
            return (int)r->slot;
        int rc = jarmin_usb_table_stop(&r->transport);
        if (rc) return rc;
        r->generation = 0;
    }
    int result = 2;
    /* Dashboard (slot 0) is preferred for bring-up and retains the vehicle
     * data path; the faceplate (slot 1) remains a fallback. */
    for (unsigned slot = 0; slot < 2; ++slot) {
        const struct jarmin_phone_port *p = &ports[slot];
        if (!p->generation) continue;
        int rc = jarmin_usb_port_start(&r->transport, table, bytes, p->ops, p->ctx,
                                       p->configuration, p->length, p->iface,
                                       p->alternate, p->handle);
        if (!rc || r->transport.session.state) {
            r->slot = slot;
            r->generation = p->generation;
            return rc ? rc : (int)slot;
        }
        result = rc;
    }
    return result;
}

