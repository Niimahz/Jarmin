#include "radio_events.h"
int jarmin_radio_receive(struct jarmin_radio_state *last, struct jarmin_usb_router *router,
                         uint32_t *table, size_t bytes, const uint8_t *p, size_t length,
                         jarmin_resolve_port resolve, void *ctx)
{
    if (!router || !table || !resolve || jarmin_radio_decode(last,p,length)) return -1;
    struct jarmin_radio_state next = *last;
    struct jarmin_phone_port ports[2] = {0};
    for (unsigned i = 0; i < 2; ++i) {
        if (next.generation[i] && resolve(ctx, i, next.generation[i], &ports[i]) == 1)
            ports[i].generation = next.generation[i];
        else
            ports[i].generation = 0;
    }
    return jarmin_usb_ports_changed(router, table, bytes, ports);
}

