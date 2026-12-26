#ifndef JARMIN_USB_PROBE_H
#define JARMIN_USB_PROBE_H
#include <stdint.h>
#include <stddef.h>
struct jarmin_usb_candidate { uint8_t interface_number, alternate, bulk_in, bulk_out; uint16_t in_packet,out_packet; };
/* Parse one complete USB configuration. No I/O or interface claiming. Returns
 * candidate count, -1 malformed, -2 insufficient output capacity. */
int jarmin_usb_candidates(const uint8_t *,size_t,struct jarmin_usb_candidate *,size_t);
#endif

