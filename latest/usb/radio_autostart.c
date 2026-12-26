#include "radio_autostart.h"
#include "bridge.h"
int jarmin_radio_app_event(struct jarmin_radio_app *app, uint32_t *table, size_t bytes,
                           const uint8_t *packet, size_t length, jarmin_resolve_port resolve,
                           void *ctx, int *ran, int *status)
{
    if (!app || !ran || !status) return -1;
    *ran = 0;
    *status = 0;
    int slot = jarmin_radio_receive(&app->last, &app->router, table, bytes,
                                    packet, length, resolve, ctx);
    if (slot < 0 || slot >= 2) return slot;
    uint32_t generation = app->router.generation;
    if (app->launched[slot] != generation) {
        app->launched[slot] = generation;
        *ran = 1;
        *status = rhb_bridge_run((const struct rhb_bridge_v1 *)table);
    }
    return slot;
}

