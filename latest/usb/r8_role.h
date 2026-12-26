#ifndef JR_R8_ROLE_H
#define JR_R8_ROLE_H
#include "dual_role.h"
#include "ep0_descriptor.h"
/* The board layer owns clocks, HCD, EP0, IRQs, VBUS and bus barriers.
 * acquire succeeds only for a confirmed R8A66597 PORT0 route, negotiated phone
 * role swap, and exclusive controller with both host ports quiesced. Failure
 * must leave no lease. read/write are synchronous ordered 16-bit accesses.
 * arm installs device descriptors/endpoints before pull-up. finish drains the
 * gadget and reinitializes stock host operation; it retains ownership on error.
 * alive checks physical attachment generation, not the pre-swap USB address. */
/* Optional host-side negotiation. submit copies the setup packet and pins
 * data until completion. complete returns 0 pending, 1 done, -1 failed.
 * quiesce returns 1 when phone has detached for swap and host I/O is drained,
 * 0 pending, -1 failed. finish cancels/drains pending requests on rollback.
 * In this mode acquire reserves a verified phone on PORT0 with host EP0 live.
 * All board callbacks must address the pinned generation. */
struct jr_host_control {
    int (*submit)(void *, const uint8_t setup[8], uint8_t *data);
    int (*complete)(void *, unsigned *actual);
    int (*quiesce)(void *);
};
struct jr_r8_board {
    int (*acquire)(void *,unsigned,uint32_t);
    int (*alive)(void *,unsigned,uint32_t);
    int (*read)(void *,unsigned,uint16_t *);
    int (*write)(void *,unsigned,uint16_t);
    int (*arm)(void *);
    int (*finish)(void *);
    const struct rhb_bridge_v1 *(*bridge)(void *);
};
struct jr_r8 {
    const struct jr_r8_board *ops;
    void *ctx;
    unsigned slot;
    uint32_t generation;
    int owned, attached, changed;
    const struct jr_host_control *host;
    /* Optional EP0 installation for boards using the shared descriptor handler.
     * Caller pins the set and selected speed through finish. */
    const struct jr_descriptor_set *descriptors;
    int (*arm_ep0)(void *,const struct jr_descriptor_set *,
                   int (*)(const struct jr_descriptor_set *,const uint8_t *,
                           unsigned,struct jr_descriptor_reply *));
    unsigned phase;
    uint8_t capability[4];
};
/* Serialized radio-side entry points. poll returns 1 on configuration.
 * The service transports status and attachment identity across CPUs.
 * No local bridge pointer is needed. Restore after failure or detach. */
int jr_r8_begin_local(struct jr_r8 *,unsigned,uint32_t);
int jr_r8_poll_local(struct jr_r8 *,unsigned,uint32_t);
int jr_r8_restore_local(struct jr_r8 *,unsigned,uint32_t);
extern const struct jr_role_ops jr_r8_roles;
#endif

