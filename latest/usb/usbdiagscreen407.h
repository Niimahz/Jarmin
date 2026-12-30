#ifndef JR_USBDIAGSCREEN407_H
#define JR_USBDIAGSCREEN407_H
#include <stddef.h>
#include <stdint.h>
#include "usbguard407.h"

/* Production on-LCD USB port diagnostics screen. Full-screen dark panel with
 * header "USB Port Diagnostics", a top summary card showing the last check
 * time, two large port cards "DASHBOARD (SLOT 0)" and "FRONT (SLOT 1)" each
 * with a coloured status icon and rows for PORT0 route, generation, CFG
 * readiness, USB guard state, guard counters and last error, a report export
 * feedback line, bottom touch "EXPORT REPORT" and "REFRESH" buttons and the
 * OEM exit hint. It only displays read-only R8 probe
 * results and guard state (never changing the USB role or OEM state) and
 * closes through the assembly API/OEM key or timeout when a platform clock is
 * available. Without a configured board/callback it shows explicit unavailable
 * messages. */
enum {
    JR_USBDIAGSCREEN407_BG = 0x0841,
    JR_USBDIAGSCREEN407_CARD = 0x18E3,
    JR_USBDIAGSCREEN407_BUTTON = 0x2945,
    JR_USBDIAGSCREEN407_WHITE = 0xFFFF,
    JR_USBDIAGSCREEN407_GREEN = 0x07E0,
    JR_USBDIAGSCREEN407_RED = 0xF800,
    JR_USBDIAGSCREEN407_YELLOW = 0xFFE0,
    JR_USBDIAGSCREEN407_GRAY = 0x8410,
    JR_USBDIAGSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_USBDIAGSCREEN407_PORTS = 2,
    JR_USBDIAGSCREEN407_NAME_MAX = 16,
    JR_USBDIAGSCREEN407_TEXT_MAX = 48
};

enum jr_usbdiag407_level {
    JR_USBDIAG407_UNKNOWN = 0,
    JR_USBDIAG407_OK = 1,
    JR_USBDIAG407_WARN = 2,
    JR_USBDIAG407_ERROR = 3
};

enum jr_usbdiag407_route {
    JR_USBDIAG407_ROUTE_UNKNOWN = 0,
    JR_USBDIAG407_ROUTE_OK = 1,
    JR_USBDIAG407_ROUTE_PENDING = 2,
    JR_USBDIAG407_ROUTE_ERROR = 3
};

enum jr_usbdiag407_feedback {
    JR_USBDIAG407_FEEDBACK_READY = 0,
    JR_USBDIAG407_FEEDBACK_EXPORT_OK = 1,
    JR_USBDIAG407_FEEDBACK_EXPORT_FAILED = 2,
    JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE = 3
};

struct jr_usbdiag407_port {
    int available;
    int level;
    int route;
    int ready;
    int have_cfg;
    uint16_t cfg;
    unsigned slot;
    uint32_t generation;
    int guard_enabled;
    int guard_state;
    unsigned guard_errors, guard_resets, guard_faults;
    char guard_name[JR_USBDIAGSCREEN407_NAME_MAX];
    char last_error[JR_USBDIAGSCREEN407_TEXT_MAX];
};

struct jr_usbdiag407_snapshot {
    struct jr_usbdiag407_port ports[JR_USBDIAGSCREEN407_PORTS];
};

struct jr_usbdiag407_ops {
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
    /* Optional monotonic clock; without it timeout and time display are not
     * enforced. */
    uint32_t (*time_ms)(void *);
    /* Fill both port diagnostics snapshots; returns 1 on success, 0
     * unavailable. */
    int (*collect)(void *, struct jr_usbdiag407_snapshot *out);
    /* Optional diagnostics report export: 1 on success, 0 on USB file error,
     * -1 when the USB path or file callbacks are unavailable. */
    int (*export_report)(void *);
    uint32_t timeout_ms;
};

struct jr_usbdiag407 {
    const struct jr_usbdiag407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms, timeout_ms;
    int have_time;
    int feedback;
    struct jr_usbdiag407_port ports[JR_USBDIAGSCREEN407_PORTS];
    int refresh_x, refresh_y, refresh_w, refresh_h;
    int export_x, export_y, export_w, export_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, collect_errors, timeouts;
    unsigned export_attempts, export_ok, export_errors, export_unavailable;
};

int jr_usbdiag407_init(struct jr_usbdiag407 *,
                       const struct jr_usbdiag407_ops *);
int jr_usbdiag407_open(struct jr_usbdiag407 *);
int jr_usbdiag407_close(struct jr_usbdiag407 *);
/* Re-read both port snapshots and redraw when open. Returns 1 when
 * collected, 0 when unavailable. */
int jr_usbdiag407_refresh(struct jr_usbdiag407 *);
/* Touch REFRESH/EXPORT REPORT polling and timeout. Returns 1 while open, 0
 * when closed or timed out, -1 on invalid input or touch-read error. */
int jr_usbdiag407_update(struct jr_usbdiag407 *);
int jr_usbdiag407_running(const struct jr_usbdiag407 *);
int jr_usbdiag407_feedback(const struct jr_usbdiag407 *);
#endif
