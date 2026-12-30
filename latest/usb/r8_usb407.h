#ifndef JR_R8_USB407_H
#define JR_R8_USB407_H
#include <stddef.h>
#include <stdint.h>
#include "r8_board.h"
#include "ep0_descriptor.h"
#include "radio_io.h"

/* Production R8A66597 hardware layer for the Garmin receiver.
 *
 * The controller register window is board-supplied; no board address is
 * guessed here. All registers are accessed as ordered 16-bit values. The
 * layer implements the R8A66597 device-role register sequence, EP0 control
 * endpoint with descriptor replies, pull-up, endpoint drain, stock host
 * restore and PIO bulk streaming for the currently configured physical port.
 *
 * Port slots follow the provider socket map: 0 = dashboard, 1 = front /
 * faceplate. A config with slot_mask bit 0 or 1 enables the corresponding
 * port; slot_mask zero selects only cfg.slot. The board-specific PORT0 route
 * verification remains a required provider callback. */
enum jr_r8_usb407_error {
    JR_R8_USB407_OK = 0,
    JR_R8_USB407_ERR_INPUT = -40,
    JR_R8_USB407_ERR_STATE = -41,
    JR_R8_USB407_ERR_IO = -42,
    JR_R8_USB407_ERR_TIMEOUT = -43
};

struct jr_r8_usb407_config {
    void *ctx;
    /* Required unless read16/write16 callbacks are supplied. Must be a
     * 2-byte-aligned window of R8A66597 16-bit registers. */
    volatile uint16_t *regs;
    unsigned slot;
    unsigned slot_mask;
    /* Board-specific confirmed PORT0 route for this slot/generation. */
    int (*port0_route)(void *, unsigned slot, uint32_t generation);
    /* Monotonic millisecond clock used by bounded waits and stream timeouts. */
    uint32_t (*time_ms)(void *);
    /* Optional bus adapters. When present they replace direct register access;
     * this is used by board glue and host tests. */
    int (*read16)(void *, unsigned offset, uint16_t *value);
    int (*write16)(void *, unsigned offset, uint16_t value);
    int (*write8)(void *, unsigned offset, uint8_t value);
};

struct jr_r8_usb407_bulk {
    int active;
    uint8_t pipe;
    uint8_t endpoint;
    uint16_t max_packet;
};

struct jr_r8_usb407 {
    struct jr_r8_board_hw hw;
    struct jr_r8_usb407_config cfg;
    volatile uint16_t *regs;
    unsigned slot_mask;
    unsigned active_slot;
    uint32_t active_generation;
    int host_saved;
    uint16_t host_syscfg0, host_syscfg1, host_syssts0, host_dvstctr0;
    uint16_t host_pincfg, host_dma0cfg, host_intenb0, host_intenb1;
    uint16_t host_brdyenb, host_nrdyenb, host_bempenb, host_sofcfg;
    uint16_t host_dcpcfg, host_dcpmaxp, host_dcpctr, host_pipesel;
    uint16_t host_pipecfg[9], host_pipebuf[9], host_pipemaxp[9];
    uint16_t host_pipeperi[9], host_pipectr[9];
    const struct jr_descriptor_set *descriptors;
    jr_r8_ep0_handler ep0_handler;
    int ep0_installed;
    uint16_t ep0_maxp;
    const uint8_t *ep0_tx;
    size_t ep0_tx_length, ep0_tx_offset;
    int ep0_tx_active, ep0_zlp;
    int configured, attached, suspended, io_fault;
    struct jr_r8_usb407_bulk bulk_in, bulk_out;
    struct jr_device_stream stream;
    uint32_t events, setups, control_ends, resets, detaches;
    uint32_t rx_bytes, tx_bytes, ep0_bytes, errors;
};

int jr_r8_usb407_init(struct jr_r8_usb407 *,
                      const struct jr_r8_usb407_config *);
const struct jr_r8_board_hw *jr_r8_usb407_board_hw(struct jr_r8_usb407 *);
const struct jr_device_stream *jr_r8_usb407_stream(struct jr_r8_usb407 *);
/* Service pending connection, device-state, control and buffered endpoint
 * events. Returns the number of events handled, or a negative error. */
int jr_r8_usb407_service(struct jr_r8_usb407 *);
int jr_r8_usb407_attached(const struct jr_r8_usb407 *);
int jr_r8_usb407_configured(const struct jr_r8_usb407 *);
#endif
