#ifndef JR_R8_BOARD_H
#define JR_R8_BOARD_H
#include <stddef.h>
#include <stdint.h>
#include "r8_role.h"
#include "bridge.h"

/* Production R8A66597 board layer for the Garmin receiver. The hardware
 * provider owns the physical 16-bit register window, PORT0 route check, EP0
 * descriptor installation, pull-up, gadget drain and stock host restore.
 * This layer owns controller ownership, generation pinning, ordered 16-bit
 * access, device-role arm/finish sequencing and bridge lookup. */
enum {
    JR_R8_BOARD_REG_CFG = 0x00,
    JR_R8_BOARD_REG_STATUS = 0x40,
    JR_R8_BOARD_CFG_CLOCK = 0x400,
    JR_R8_BOARD_CFG_HOST = 0x40,
    JR_R8_BOARD_CFG_PULLDOWN = 0x20,
    JR_R8_BOARD_CFG_PULLUP = 0x10,
    JR_R8_BOARD_CFG_ENABLE = 0x01
};

typedef int (*jr_r8_ep0_handler)(const struct jr_descriptor_set *,
                                 const uint8_t *, unsigned,
                                 struct jr_descriptor_reply *);

struct jr_r8_board_hw {
    void *ctx;
    /* Synchronous ordered 16-bit register accesses. 0 success, nonzero fail. */
    int (*read16)(void *, unsigned, uint16_t *);
    int (*write16)(void *, unsigned, uint16_t);
    /* 1 confirmed PORT0 route for generation, 0 pending/detached, -1 error. */
    int (*port0_route)(void *, uint32_t);
    /* Optional slot-aware route check; preferred when the controller can sit
     * on either physical port (bit 0 dashboard, bit 1 front/faceplate). */
    int (*port0_route_slot)(void *, unsigned slot, uint32_t generation);
    /* Bits 0/1 select supported provider socket slots; zero keeps the legacy
     * faceplate-only (slot 1) behaviour. */
    unsigned slot_mask;
    /* 1 success, 0 failure. */
    int (*ep0_install)(void *, const struct jr_descriptor_set *,
                       jr_r8_ep0_handler);
    int (*pull_up)(void *, int enable);
    int (*drain)(void *);
    int (*host_restore)(void *);
};

struct jr_r8_board_device {
    struct jr_r8_board board;
    const struct jr_r8_board_hw *hw;
    const struct rhb_bridge_v1 *bridge;
    const struct jr_descriptor_set *descriptors;
    jr_r8_ep0_handler ep0_handler;
    unsigned slot;
    uint32_t generation;
    int owned, armed, ep0_installed, pulled_up;
};

/* Read-only PORT0 route/readiness probe. It only reads the CFG register and
 * calls the route check callback; it never acquires, writes, arms, pulls up,
 * drains, restores or changes the current USB role or ownership. */
enum jr_r8_board_probe_state {
    JR_R8_BOARD_PROBE_OK = 0,
    JR_R8_BOARD_PROBE_UNAVAILABLE,
    JR_R8_BOARD_PROBE_ROUTE_PENDING,
    JR_R8_BOARD_PROBE_ROUTE_ERROR,
    JR_R8_BOARD_PROBE_NOT_READY,
    JR_R8_BOARD_PROBE_STALE_GENERATION,
    JR_R8_BOARD_PROBE_IO_ERROR
};

struct jr_r8_board_probe {
    int state;
    int route;       /* 1 confirmed, 0 pending, -1 error, -2 unread */
    int connected;   /* 1 when the PORT0 route is confirmed */
    int ready;       /* 1 when route and CFG clock/host readiness hold */
    int owned;       /* current board ownership, left unchanged */
    unsigned slot;
    uint32_t generation;
    uint16_t cfg;
    int have_cfg;
    const char *reason;
};

/* Fill out with the read-only result for slot/generation. Returns 0 after
 * producing a result (even when state is not OK), negative on invalid input. */
int jr_r8_board_probe_readonly(const struct jr_r8_board_device *,
                               unsigned slot, uint32_t generation,
                               struct jr_r8_board_probe *);
/* Fill the board ops, validate the provider and pin the bridge returned by
 * lookup. Returns 0 on success, negative on invalid inputs. */
int jr_r8_board_init(struct jr_r8_board_device *,
                     const struct jr_r8_board_hw *,
                     const struct rhb_bridge_v1 *);
/* Matches struct jr_r8.arm_ep0: installs descriptors/EP0 and enables pull-up
 * for the currently acquired controller, then returns 0 on success. */
int jr_r8_board_arm_ep0(void *, const struct jr_descriptor_set *,
                        jr_r8_ep0_handler);
#endif
