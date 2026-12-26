#ifndef JARMIN_DUAL_ROLE_H
#define JARMIN_DUAL_ROLE_H
#include "radio_events.h"
#include "bridge.h"

enum jr_role_result { JR_BAD_EVENT=-2, JR_RESTORE_PENDING=-1, JR_IDLE=0,
                      JR_WAITING, JR_ENGINE_RETURNED };
enum jr_role_stage { JR_FREE, JR_SWITCHING, JR_RESTORING };

/* All callbacks run on one worker. begin/poll/restore must be nonblocking.
 * begin reserves the actual controller and starts a swap only for the specified
 * physical attachment. poll returns 0 pending, <0 failed, or 1 after the
 * phone has configured the radio as a USB device and the bridge is ready.
 * The bridge is valid through restore. OEM unplug must wake blocked engine I/O.
 * restore is idempotent, including after a rejected begin; returns 0 only once
 * all outstanding I/O is drained and the previous controller state restored.
 * Generation checks apply at point of I/O, even if detach races the worker. */
struct jr_role_ops {
    int (*begin)(void *, unsigned, uint32_t);
    int (*poll)(void *, unsigned, uint32_t, const struct rhb_bridge_v1 **);
    int (*restore)(void *, unsigned, uint32_t);
};
struct jr_dual_role {
    struct jarmin_radio_state event;
    uint32_t tried[2], generation, started;
    unsigned slot;
    enum jr_role_stage stage;
};
struct jr_run_result { unsigned slot; uint32_t generation; int engine_status; };
/* Zero-init. Supply the latest snapshot on attachment and on periodic ticks.
 * Monotonic millisecond clock modulo 2^32. Timeout in (0, 2^31).
 * Socket 0 = dashboard, 1 = faceplate. Controller numbers are provider-owned.
 * JR_ENGINE_RETURNED populates result even when restoration needs another tick. */
int jr_dual_tick(struct jr_dual_role *,const uint8_t *,size_t,uint32_t,uint32_t,
                 const struct jr_role_ops *,void *,struct jr_run_result *);
#endif

