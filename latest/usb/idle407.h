#ifndef JR_IDLE407_H
#define JR_IDLE407_H
#include <stddef.h>
#include <stdint.h>

/* Idle watchdog for the receiver connection/assembly path. While a session
 * is armed, valid iPhone activity (service/auth/data/touch) refreshes the
 * idle timer and clears recovery attempts. After the configured timeout the
 * recover callback closes the session safely and returns to OEM/stock. A
 * failed recovery is retried at a bounded interval up to recovery_limit, with
 * no endless loop. Manual return or error calls stop() to clear all state.
 * Without a platform clock callback the watchdog is disabled and leaves the
 * previous behavior unchanged. */
enum jr_idle407_state {
    JR_IDLE407_DISABLED = 0,
    JR_IDLE407_STOPPED = 1,
    JR_IDLE407_WATCHING = 2,
    JR_IDLE407_RETRY_WAIT = 3,
    JR_IDLE407_FAILED = 4
};

struct jr_idle407_ops {
    void *ctx;
    /* Optional monotonic millisecond clock. NULL disables the watchdog. */
    uint32_t (*time_ms)(void *);
    /* Close session, fade/mute audio, restore OEM state and select stock.
     * Returns 1 on success, 0 on failure for a bounded retry. */
    int (*recover)(void *);
    uint32_t timeout_ms;
    uint32_t retry_ms;
    unsigned recovery_limit;
};

struct jr_idle407 {
    const struct jr_idle407_ops *ops;
    int active, enabled, state;
    uint32_t last_activity_ms, retry_due_ms;
    unsigned attempts;
    unsigned activity_events, timeouts, recoveries, failures, exhausted;
};

int jr_idle407_init(struct jr_idle407 *,
                    const struct jr_idle407_ops *);
/* Arm/restart watching for a session. 1 armed, 0 disabled, -1 invalid. */
int jr_idle407_start(struct jr_idle407 *);
/* Valid iPhone event: restart idle timer and clear recovery attempts. */
int jr_idle407_activity(struct jr_idle407 *);
/* Manual OEM return or error: clear watch, retry and failure state. */
int jr_idle407_stop(struct jr_idle407 *);
/* Advance the watchdog. Returns 1 when recovery succeeded, 0 while watching
 * or waiting to retry or disabled/stopped, -1 on invalid input or when the
 * recovery attempt failed. */
int jr_idle407_update(struct jr_idle407 *);
int jr_idle407_state(const struct jr_idle407 *);
int jr_idle407_watching(const struct jr_idle407 *);
#endif
