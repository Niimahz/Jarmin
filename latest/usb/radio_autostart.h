#ifndef JARMIN_RADIO_AUTOSTART_H
#define JARMIN_RADIO_AUTOSTART_H
#include "radio_events.h"
struct jarmin_radio_app {
    struct jarmin_radio_state last;
    struct jarmin_usb_router router;
    uint32_t launched[2];
};
/* Zero initialize. Invoke on one serialized application worker after runtime
 * startup. The radio event producer stays independent of this blocking call.
 * Underlying provider handles unplug during I/O, signals the engine to exit
 * and quiesces callbacks before delivery of the next snapshot.
 * Returns selected slot/absent/error from receive. ran and status distinguish
 * launch outcome from routing. A fresh attachment permits another launch. */
int jarmin_radio_app_event(struct jarmin_radio_app *, uint32_t *, size_t,
                           const uint8_t *, size_t, jarmin_resolve_port, void *,
                           int *ran, int *status);
#endif

