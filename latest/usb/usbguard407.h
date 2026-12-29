#ifndef JR_USBGUARD407_H
#define JR_USBGUARD407_H
#include <stddef.h>
#include <stdint.h>
#include "r8_board.h"
#include "radio_io.h"

/* Production USB link guard for the receiver. Platform count, read and write
 * callbacks are timed with the platform millisecond clock; a callback that
 * exceeds the stall budget, a stream read/write failure, or repeated phone
 * errors fences the old stream, closes the bridge session, preserves/restores
 * OEM display/audio/Bluetooth state, resets the R8A66597 port and pull-up
 * through r8_board, and reopens the session once the phone is ready again.
 * Old stream handles stay fenced so stale data is never replayed. Reset
 * attempts are bounded with a retry delay; after the limit the guard latches
 * in the failed state instead of looping. */
enum jr_usbguard407_state {
    JR_USBGUARD407_IDLE = 0,
    JR_USBGUARD407_HEALTHY = 1,
    JR_USBGUARD407_FAULT = 2,
    JR_USBGUARD407_WAIT_READY = 3,
    JR_USBGUARD407_RETRY_WAIT = 4,
    JR_USBGUARD407_FAILED = 5,
    JR_USBGUARD407_DETACHED = 6
};

enum { JR_USBGUARD407_LINKS = 4 };

struct jr_usbguard407;
struct jr_usbguard407_link {
    struct jr_usbguard407 *owner;
    void *orig_ctx;
    int (*orig_receive)(void *, uint8_t *, size_t, int, size_t *);
    int (*orig_send)(void *, const uint8_t *, size_t, size_t *);
    unsigned generation;
    int active;
};

struct jr_usbguard407_ops {
    void *ctx;
    uint32_t (*time_ms)(void *);
    /* Phone enumeration/count callback: 1 success with *count filled. */
    int (*count_phones)(void *, unsigned *count);
    /* R8 board instance and attachment identity to reset. */
    struct jr_r8_board_device *board;
    unsigned slot;
    uint32_t generation;
    /* Bridge session and OEM preservation/restore hooks. */
    int (*session_close)(void *);
    int (*session_open)(void *);
    int (*session_ready)(void *);
    int (*oem_keep)(void *);
    int (*oem_restore)(void *);
    uint32_t stall_ms, retry_ms;
    unsigned error_limit, max_resets;
    /* Optional timed auto-restart after FAILED. Both zero disables it. */
    uint32_t restart_ms;
    unsigned max_restarts;
};

struct jr_usbguard407 {
    const struct jr_usbguard407_ops *ops;
    int active, state, stabilizing;
    unsigned generation, next_link;
    struct jr_usbguard407_link links[JR_USBGUARD407_LINKS];
    uint32_t retry_at_ms, wait_started_ms, recovered_ms;
    uint32_t detach_started_ms;
    uint32_t last_progress_ms;
    int have_progress;
    unsigned consecutive_errors, recovery_attempts;
    unsigned detach_attempts, detaches, reconnects, detach_failures;
    unsigned links_opened, link_faults;
    unsigned reads, writes, counts, errors, stalls, faults;
    unsigned resets, reset_failures, board_resets, board_failures;
    unsigned sessions_closed, sessions_opened, open_failures;
    unsigned oem_keeps, oem_restores;
    int auto_restart_armed, auto_restart_exhausted;
    uint32_t auto_restart_at_ms;
    unsigned auto_restart_cycles, auto_restarts;
};

int jr_usbguard407_init(struct jr_usbguard407 *,
                        const struct jr_usbguard407_ops *);
/* Wrap a physical phone stream; old wrapped streams become fenced. 1 ok. */
int jr_usbguard407_bind_stream(struct jr_usbguard407 *,
                               struct jr_device_stream *);
/* Timed phone enumeration/count check. 1 success, 0 failure/fault. */
int jr_usbguard407_count(struct jr_usbguard407 *, unsigned *count);
/* Advance recovery/retry/ready and stable-window tracking. Returns 1 while
 * the link is healthy, 0 while recovering/waiting/failed, -1 if inactive. */
int jr_usbguard407_update(struct jr_usbguard407 *);
/* Manually restart the guard after it latched in FAILED: fence old streams,
 * clear counters and attempt state, and run a fresh bounded recovery cycle
 * that opens a new-generation session once the phone is ready. 1 if accepted. */
int jr_usbguard407_restart(struct jr_usbguard407 *);
int jr_usbguard407_state(const struct jr_usbguard407 *);
int jr_usbguard407_healthy(const struct jr_usbguard407 *);
unsigned jr_usbguard407_generation(const struct jr_usbguard407 *);
#endif
