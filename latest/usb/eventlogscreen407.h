#ifndef JR_EVENTLOGSCREEN407_H
#define JR_EVENTLOGSCREEN407_H
#include <stddef.h>
#include <stdint.h>
#include "eventlog407.h"

/* Production on-LCD event-log viewer. Full-screen dark panel with header
 * "Event Log", a summary card showing record count, page and healthy/corrupt
 * status, a newest-first list of event rows with sequence, time, event type,
 * code and repeat count coloured by severity, bottom PREV/CLEAR/NEXT touch
 * buttons with a two-step confirmation for clearing all records, optional
 * physical page keys, and the OEM exit hint. The screen closes through the
 * assembly API/OEM key or after timeout when a platform clock is available;
 * it only reads or clears the event-log snapshot and never blocks OEM
 * return. Without a configured/available log it shows a clear message. */
enum {
    JR_EVENTLOGSCREEN407_BG = 0x0841,
    JR_EVENTLOGSCREEN407_CARD = 0x18E3,
    JR_EVENTLOGSCREEN407_BUTTON = 0x2945,
    JR_EVENTLOGSCREEN407_BUTTON_ACTIVE = 0x4A69,
    JR_EVENTLOGSCREEN407_WHITE = 0xFFFF,
    JR_EVENTLOGSCREEN407_GREEN = 0x07E0,
    JR_EVENTLOGSCREEN407_RED = 0xF800,
    JR_EVENTLOGSCREEN407_YELLOW = 0xFFE0,
    JR_EVENTLOGSCREEN407_GRAY = 0x8410,
    JR_EVENTLOGSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_EVENTLOGSCREEN407_PAGE_ROWS = 6,
    JR_EVENTLOGSCREEN407_MAX_RECORDS = JR_EVENTLOG407_MAX_RECORDS,
    JR_EVENTLOGSCREEN407_KEY_PREV = 1,
    JR_EVENTLOGSCREEN407_KEY_NEXT = 2,
    JR_EVENTLOGSCREEN407_KEY_MASK = 3
};

struct jr_eventlogscreen407_snapshot {
    int available;
    int corrupt;
    unsigned count;
    struct jr_eventlog407_record records[JR_EVENTLOGSCREEN407_MAX_RECORDS];
};

struct jr_eventlogscreen407_ops {
    void *ctx;
    unsigned width, height;
    void (*clear)(void *, uint32_t color);
    void (*fill_rect)(void *, int x, int y, int w, int h, uint32_t color);
    void (*draw_line)(void *, int x1, int y1, int x2, int y2, int thickness,
                      uint32_t color);
    void (*draw_circle)(void *, int cx, int cy, int radius, int thickness,
                        int filled, uint32_t color);
    void (*draw_text)(void *, int x, int y, const char *text, uint32_t color,
                      int scale);
    int (*present)(void *);
    /* Screen-mapped touch: 1 sample, 0 none, -1 error. */
    int (*touch_read)(void *, uint16_t *x, uint16_t *y, int *pressed);
    /* Optional monotonic clock; without it timeout is not enforced. */
    uint32_t (*time_ms)(void *);
    /* Optional physical page keys: PREV/NEXT bitmask or -1 on read error. */
    int (*keys_read)(void *);
    uint32_t key_debounce_ms;
    /* Fill the log snapshot oldest to newest; returns 1 when filled
     * (available may be 0 for an unconfigured log), 0 on failure. */
    int (*read_log)(void *, struct jr_eventlogscreen407_snapshot *out);
    /* Clear all log records and persist the empty log; 1 on success,
     * 0 on write failure. */
    int (*clear_log)(void *);
    uint32_t timeout_ms;
};

struct jr_eventlogscreen407 {
    const struct jr_eventlogscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, timeout_ms, key_debounce_ms;
    struct jr_eventlog407_record records[JR_EVENTLOGSCREEN407_MAX_RECORDS];
    unsigned count, page, page_count;
    int available, corrupt;
    int prev_x, prev_y, prev_w, prev_h;
    int clear_x, clear_y, clear_w, clear_h;
    int next_x, next_y, next_w, next_h;
    int clear_pending, clear_failed;
    int key_stable[2], key_candidate[2], key_candidate_valid[2];
    uint32_t key_candidate_since[2];
    unsigned renders, present_errors, touch_events, touch_errors;
    unsigned key_events, key_errors, page_changes, timeouts, snapshot_errors;
    unsigned clear_attempts, clear_ok, clear_errors;
};

int jr_eventlogscreen407_init(struct jr_eventlogscreen407 *,
                              const struct jr_eventlogscreen407_ops *);
int jr_eventlogscreen407_open(struct jr_eventlogscreen407 *);
int jr_eventlogscreen407_close(struct jr_eventlogscreen407 *);
/* Touch/key polling and timeout. Returns 1 while open, 0 when closed or
 * timed out, -1 on invalid input or touch/key read error. */
int jr_eventlogscreen407_update(struct jr_eventlogscreen407 *);
int jr_eventlogscreen407_running(const struct jr_eventlogscreen407 *);
#endif
