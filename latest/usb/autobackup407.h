#ifndef JR_AUTOBACKUP407_H
#define JR_AUTOBACKUP407_H
#include <stddef.h>
#include <stdint.h>
#include "settings407.h"

/* Delayed automatic settings backup. Valid saved settings changes schedule a
 * USB backup after delay_ms; successive changes before the deadline are
 * coalesced into one write. Exported settings content is compared against the
 * last successfully backed-up blob so an unchanged configuration does not
 * create a duplicate backup. A failed write is counted and clears the pending
 * batch so the next valid change schedules another attempt; it never blocks
 * settings, UI or OEM return. Without a clock callback the pending backup is
 * written by the next update call. */
enum { JR_AUTOBACKUP407_DEFAULT_DELAY_MS = 1000 };

struct jr_autobackup407_ops {
    void *ctx;
    /* Optional monotonic millisecond clock. NULL flushes on the next update. */
    uint32_t (*time_ms)(void *);
    /* Export the current versioned settings blob; return its length or 0. */
    int (*snapshot)(void *, uint8_t *blob, size_t cap);
    /* Write the exported blob; return 1 on success, 0 on failure. */
    int (*write)(void *, const uint8_t *blob, size_t length);
    uint32_t delay_ms;
};

struct jr_autobackup407 {
    const struct jr_autobackup407_ops *ops;
    int active, enabled, pending, have_last;
    uint32_t due_ms;
    uint8_t last[JR_SETTINGS407_BLOB_SIZE];
    size_t last_length;
    unsigned changes, scheduled, writes, skipped, errors;
};

int jr_autobackup407_init(struct jr_autobackup407 *,
                          const struct jr_autobackup407_ops *);
/* Record a valid saved change. Returns 1 when a backup is pending, 0 when the
 * content matches the last backup, -1 on invalid input or export failure. */
int jr_autobackup407_notify(struct jr_autobackup407 *);
/* Advance the delay and write one pending backup when due. Returns 1 when a
 * backup was written, 0 when idle/not due/unchanged, -1 on failure. */
int jr_autobackup407_update(struct jr_autobackup407 *);
/* Record the current settings as already backed up and clear pending work. */
int jr_autobackup407_mark(struct jr_autobackup407 *);
int jr_autobackup407_pending(const struct jr_autobackup407 *);
int jr_autobackup407_enabled(const struct jr_autobackup407 *);
#endif
