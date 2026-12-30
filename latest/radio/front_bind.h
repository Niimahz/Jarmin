#ifndef JR_FRONT_BIND_H
#define JR_FRONT_BIND_H
#include "early_usb.h"
#include "radio_io.h"
/* Serialized after a NEGOTIATE decision. Provider pins the active configuration,
 * selects the verified phone interface and keeps it alive until retirement.
 * Output must be a fresh zeroed lease. No role change or bus I/O here.
 * Socket 0 is dashboard; socket 1 is front/faceplate. */
int jr_bind_front(const struct jr_manual_usb *,uint32_t,
                  const struct jarmin_phone_port *,struct jr_lease *);
int jr_bind_front_slot(const struct jr_manual_usb *,uint32_t,unsigned,
                       const struct jarmin_phone_port *,struct jr_lease *);
/* Stop scheduling new requests, then retire on the same serialized worker.
 * Generation is cleared before release, even on failure. Retry release with
 * the pinned provider before reusing storage. Restore a held role first. */
int jr_retire_front(struct jr_lease *);
/* Recovery entry after a radio restart or sudden front loss. Best-effort
 * retires the old lease (even if provider release fails), zeroes its local
 * storage and resets front selection to STOCK/rear camera. */
int jr_front_recover(struct jr_manual_usb *, struct jr_lease *);
struct jr_channels { uint8_t tx,irq,rx; uint16_t irq_packet; };
int jr_channel_profile(const uint8_t *,size_t,struct jr_channels *);
#endif

