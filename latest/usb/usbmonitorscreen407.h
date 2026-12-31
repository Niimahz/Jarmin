#ifndef JR_USBMONITORSCREEN407_H
#define JR_USBMONITORSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD live USB port monitor screen. Full-screen dark panel with
 * header "USB Port Monitor", two large cards "DASHBOARD (SLOT 0)" and
 * "FRONT (SLOT 1)" each with a coloured status icon and rows for the last
 * result, last check time, probe count, transition count, error count and
 * flapping warning (counter/time), a
 * "RECENT TRANSITIONS" list of the newest port transition events from the
 * event log, a report export/reset feedback line, bottom touch "EXPORT
 * REPORT", "RESET" and "REFRESH" buttons and the OEM exit hint. RESET uses a
 * two-step confirmation before zeroing the displayed probe, transition and
 * error counters while keeping the last result and check time. It only
 * displays periodic monitor snapshots and read-only event-log data, closes
 * through the assembly API/OEM key or timeout when a platform clock is
 * available and never blocks OEM return. Missing snapshot callbacks, monitor,
 * touch callback or event log show explicit messages. */
enum {
    JR_USBMONITORSCREEN407_BG = 0x0841,
    JR_USBMONITORSCREEN407_CARD = 0x18E3,
    JR_USBMONITORSCREEN407_BUTTON = 0x2945,
    JR_USBMONITORSCREEN407_BUTTON_ACTIVE = 0x4A69,
    JR_USBMONITORSCREEN407_WHITE = 0xFFFF,
    JR_USBMONITORSCREEN407_GREEN = 0x07E0,
    JR_USBMONITORSCREEN407_RED = 0xF800,
    JR_USBMONITORSCREEN407_YELLOW = 0xFFE0,
    JR_USBMONITORSCREEN407_GRAY = 0x8410,
    JR_USBMONITORSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_USBMONITORSCREEN407_PORTS = 2,
    JR_USBMONITORSCREEN407_MAX_EVENTS = 4
};

struct jr_usbmonitorscreen407_port {
    int state;
    int have_sample;
    uint32_t last_ms;
    unsigned probes, transitions, errors;
    int flapping;
    unsigned flap_count;
    uint32_t flap_last_ms;
};

struct jr_usbmonitorscreen407_event {
    int port;
    int state;
    uint32_t timestamp;
    int have_time;
    unsigned repeat;
};

struct jr_usbmonitorscreen407_snapshot {
    int monitor_enabled;
    int log_available;
    int log_corrupt;
    struct jr_usbmonitorscreen407_port ports[JR_USBMONITORSCREEN407_PORTS];
    unsigned event_count;
    struct jr_usbmonitorscreen407_event
        events[JR_USBMONITORSCREEN407_MAX_EVENTS];
};

enum jr_usbmonitorscreen407_feedback {
    JR_USBMONITORSCREEN407_FEEDBACK_READY = 0,
    JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK = 1,
    JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED = 2,
    JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE = 3,
    JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK = 4,
    JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED = 5,
    JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE = 6
};

struct jr_usbmonitorscreen407_ops {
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
    /* Optional snapshot provider: fill both port monitor rows and recent port
     * transition events; returns 1 when filled, 0 unavailable. */
    int (*collect)(void *, struct jr_usbmonitorscreen407_snapshot *out);
    /* Optional monitor report export: 1 on success, 0 on USB file error,
     * -1 when the USB path or file callbacks are unavailable. */
    int (*export_report)(void *);
    /* Optional monitor counter reset: 1 on success, 0 on source error,
     * -1 when the reset callback/source is unavailable. */
    int (*reset_counters)(void *);
    uint32_t timeout_ms;
};

struct jr_usbmonitorscreen407 {
    const struct jr_usbmonitorscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms, timeout_ms;
    int have_time, available;
    int feedback, reset_pending;
    struct jr_usbmonitorscreen407_snapshot snapshot;
    int refresh_x, refresh_y, refresh_w, refresh_h;
    int export_x, export_y, export_w, export_h;
    int reset_x, reset_y, reset_w, reset_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, collect_errors, timeouts;
    unsigned export_attempts, export_ok, export_errors, export_unavailable;
    unsigned reset_attempts, reset_ok, reset_errors, reset_unavailable;
};

int jr_usbmonitorscreen407_init(struct jr_usbmonitorscreen407 *,
                                const struct jr_usbmonitorscreen407_ops *);
int jr_usbmonitorscreen407_open(struct jr_usbmonitorscreen407 *);
int jr_usbmonitorscreen407_close(struct jr_usbmonitorscreen407 *);
/* Re-read the monitor snapshot and redraw when open. Returns 1 when
 * collected, 0 when unavailable. */
int jr_usbmonitorscreen407_refresh(struct jr_usbmonitorscreen407 *);
/* Touch RESET/EXPORT REPORT/REFRESH polling and timeout. Returns 1 while
 * open, 0 when closed or timed out, -1 on invalid input or touch-read
 * error. */
int jr_usbmonitorscreen407_update(struct jr_usbmonitorscreen407 *);
int jr_usbmonitorscreen407_running(const struct jr_usbmonitorscreen407 *);
int jr_usbmonitorscreen407_feedback(const struct jr_usbmonitorscreen407 *);
#endif
