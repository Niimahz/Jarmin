#ifndef JR_USBTRANSITIONSCREEN407_H
#define JR_USBTRANSITIONSCREEN407_H
#include <stddef.h>
#include <stdint.h>
#include "eventlog407.h"

/* Production on-LCD USB port transition history screen. Full-screen dark panel
 * with header "USB Port Transitions", a summary card showing the number of
 * matching dashboard/front port events, the active ALL/DASHBOARD/FRONT
 * filter, page position and per-port transition statistics (total events,
 * error transitions and last transition time from the log, safe placeholders
 * when unavailable), paged newest-first rows with sequence number, time,
 * port/event type, state code and repeat count coloured by state, a report
 * export feedback line, bottom touch PREV/FILTER/NEXT and above them EXPORT
 * REPORT plus a CLEAR button with two-step confirmation that removes only
 * dashboard/front port events from the rotating log, plus the OEM exit hint.
 * It reads, exports or clears port events from the event-log snapshot, closes
 * through the assembly API/OEM key or timeout when a platform clock is
 * available and never blocks OEM return. Missing log/callback shows explicit
 * messages. */
enum {
    JR_USBTRANSITIONSCREEN407_BG = 0x0841,
    JR_USBTRANSITIONSCREEN407_CARD = 0x18E3,
    JR_USBTRANSITIONSCREEN407_BUTTON = 0x2945,
    JR_USBTRANSITIONSCREEN407_BUTTON_ACTIVE = 0x4A69,
    JR_USBTRANSITIONSCREEN407_WHITE = 0xFFFF,
    JR_USBTRANSITIONSCREEN407_GREEN = 0x07E0,
    JR_USBTRANSITIONSCREEN407_RED = 0xF800,
    JR_USBTRANSITIONSCREEN407_YELLOW = 0xFFE0,
    JR_USBTRANSITIONSCREEN407_GRAY = 0x8410,
    JR_USBTRANSITIONSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_USBTRANSITIONSCREEN407_PAGE_ROWS = 5,
    JR_USBTRANSITIONSCREEN407_MAX_RECORDS = JR_EVENTLOG407_MAX_RECORDS
};

enum jr_usbtransitionscreen407_filter {
    JR_USBTRANSITIONSCREEN407_FILTER_ALL = 0,
    JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD = 1,
    JR_USBTRANSITIONSCREEN407_FILTER_FRONT = 2,
    JR_USBTRANSITIONSCREEN407_FILTER_COUNT = 3
};

enum jr_usbtransitionscreen407_port {
    JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD = 0,
    JR_USBTRANSITIONSCREEN407_PORT_FRONT = 1,
    JR_USBTRANSITIONSCREEN407_PORT_COUNT = 2
};

struct jr_usbtransitionscreen407_stats {
    unsigned total;
    unsigned errors;
    int have_time;
    uint32_t last_ms;
};

enum jr_usbtransitionscreen407_feedback {
    JR_USBTRANSITIONSCREEN407_FEEDBACK_READY = 0,
    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK = 1,
    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED = 2,
    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE = 3
};

struct jr_usbtransitionscreen407_snapshot {
    int available;
    int corrupt;
    unsigned count;
    struct jr_eventlog407_record
        records[JR_USBTRANSITIONSCREEN407_MAX_RECORDS];
};

struct jr_usbtransitionscreen407_ops {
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
    /* Optional screen-mapped touch: 1 sample, 0 none, -1 error. */
    int (*touch_read)(void *, uint16_t *x, uint16_t *y, int *pressed);
    /* Optional monotonic clock; without it timeout is not enforced. */
    uint32_t (*time_ms)(void *);
    /* Optional event-log snapshot provider (oldest to newest); returns 1 when
     * filled (available may be 0 for an unconfigured log), 0 on failure. */
    int (*read_log)(void *, struct jr_usbtransitionscreen407_snapshot *out);
    /* Optional report export: 1 on success, 0 on USB file error, -1 when the
     * USB path or file callbacks are unavailable. */
    int (*export_report)(void *);
    /* Optional port-event clear: removes only dashboard/front port events and
     * persists the remaining log; 1 on success, 0 on write failure or when
     * clearing is unavailable. */
    int (*clear_ports)(void *);
    uint32_t timeout_ms;
};

struct jr_usbtransitionscreen407 {
    const struct jr_usbtransitionscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, timeout_ms;
    int have_time, available, corrupt;
    int feedback;
    int clear_pending, clear_failed, ports_cleared;
    struct jr_usbtransitionscreen407_stats
        stats[JR_USBTRANSITIONSCREEN407_PORT_COUNT];
    struct jr_eventlog407_record
        records[JR_USBTRANSITIONSCREEN407_MAX_RECORDS];
    unsigned count, shown_count, page, page_count;
    int filter;
    int export_x, export_y, export_w, export_h;
    int clear_x, clear_y, clear_w, clear_h;
    int prev_x, prev_y, prev_w, prev_h;
    int filter_x, filter_y, filter_w, filter_h;
    int next_x, next_y, next_w, next_h;
    unsigned renders, present_errors, touch_events, touch_errors;
    unsigned timeouts, snapshot_errors, page_changes, filter_changes;
    unsigned export_attempts, export_ok, export_errors, export_unavailable;
    unsigned clear_attempts, clear_ok, clear_errors;
};

int jr_usbtransitionscreen407_init(struct jr_usbtransitionscreen407 *,
                                   const struct
                                       jr_usbtransitionscreen407_ops *);
int jr_usbtransitionscreen407_open(struct jr_usbtransitionscreen407 *);
int jr_usbtransitionscreen407_close(struct jr_usbtransitionscreen407 *);
/* Touch PREV/FILTER/NEXT, EXPORT REPORT and CLEAR polling and timeout. Returns
 * 1 while open, 0 when closed or timed out, -1 on invalid input or touch-read
 * error. */
int jr_usbtransitionscreen407_update(struct jr_usbtransitionscreen407 *);
int jr_usbtransitionscreen407_running(const struct jr_usbtransitionscreen407 *);
int jr_usbtransitionscreen407_feedback(
    const struct jr_usbtransitionscreen407 *);
#endif
