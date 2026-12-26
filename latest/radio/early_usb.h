#ifndef JR_EARLY_USB_H
#define JR_EARLY_USB_H
#include "wired_events.h"
#include "front_probe.h"

/* Supply a coherent view of both physical sockets from the OEM host worker.
 * The attachment key must change on every reattachment. A zero key denotes
 * absence. Use the latest snapshot on retry, never an old queued event.
 * Supply only devices whose route the radio host owns. */
struct jr_enumerated_usb {
    uint32_t attachment;
    const uint8_t *device_descriptor;
    size_t length;
};
int jr_radio_enumerated(struct jr_event_sender *,
                        const struct jr_enumerated_usb sockets[2],
                        jr_probe_exchange, jr_event_send, void *);
/* Front connector change on a serialized worker, outside USB IRQ context.
 * Provider fences old leases before replacement. read_ep0 must pin key for
 * the transfer, perform host bus setup as needed, and report actual length. */
typedef int (*jr_front_ep0_read)(void *,uint32_t,const uint8_t [8],uint8_t *,size_t,size_t *);
int jr_radio_front_changed(struct jr_event_sender *,uint32_t,jr_probe_exchange,
                           jr_front_ep0_read,jr_event_send,void *);
/* Zero-init. Deliver button and current front-connector state on one worker.
 * A key identifies a physical plug session across the USB role swap.
 * On physical release the board drains its data paths before reusing the port. */
struct jr_manual_usb {
    struct jr_event_sender sender;
    uint32_t attachment;
    int armed, route;
    enum { JR_NORMAL, JR_DRAINING, JR_RESUMING } returning;
    uint32_t wait_start;
    int waiting;
};
void jr_usb_button_pressed(struct jr_manual_usb *);
int jr_manual_front_changed(struct jr_manual_usb *,uint32_t,jr_probe_exchange,
                            jr_front_ep0_read,jr_event_send,void *);
/* Called on probe timeout, user cancellation, or entry to OEM service mode.
 * Each callback must be retry-safe, pinned to key, and return 0 on success.
 * drain fences pending peer work, cancels I/O and restores host state.
 * resume revalidates the physical key before returning it to stock. */
typedef int (*jr_oem_step)(void *, uint32_t);
int jr_manual_return_stock(struct jr_manual_usb *, uint32_t, jr_oem_step,
                           jr_oem_step, void *);
/* Call periodically with a fresh pinned front socket observation.
 * Times are unsigned monotonic milliseconds. Provider callbacks are bounded. */
struct jr_front_ops {
    jr_probe_exchange probe;
    jr_front_ep0_read read;
    jr_event_send send;
    jr_oem_step drain, resume;
};
int jr_front_service(struct jr_manual_usb *, uint32_t key, uint32_t now,
                     uint32_t timeout, const struct jr_front_ops *, void *);
#endif

