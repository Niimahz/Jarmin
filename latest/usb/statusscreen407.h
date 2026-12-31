#ifndef JR_STATUSSCREEN407_H
#define JR_STATUSSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD device status overview. Full-screen dark panel with
 * header "Device Status", a summary card showing the overall status and last
 * update time, a grid of status cards (Boot/Restore, Settings Backup, Event
 * Log, Display/Audio, Front/USB, USB Dashboard, Transition Export, Install
 * Package) each with a coloured status icon and short detail, a report export feedback line, touch
 * EXPORT REPORT and REFRESH buttons, plus a bottom OEM exit hint. The screen
 * closes through the assembly API/OEM key or after timeout when a platform
 * clock is available and never blocks OEM return. */
enum {
    JR_STATUSSCREEN407_BG = 0x0841,
    JR_STATUSSCREEN407_CARD = 0x18E3,
    JR_STATUSSCREEN407_BUTTON = 0x2945,
    JR_STATUSSCREEN407_WHITE = 0xFFFF,
    JR_STATUSSCREEN407_GREEN = 0x07E0,
    JR_STATUSSCREEN407_RED = 0xF800,
    JR_STATUSSCREEN407_YELLOW = 0xFFE0,
    JR_STATUSSCREEN407_GRAY = 0x8410,
    JR_STATUSSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_STATUSSCREEN407_CARDS = 8,
    JR_STATUSSCREEN407_DETAIL_MAX = 112
};

enum jr_statusscreen407_card_id {
    JR_STATUSSCREEN407_CARD_BOOT = 0,
    JR_STATUSSCREEN407_CARD_BACKUP,
    JR_STATUSSCREEN407_CARD_EVENTLOG,
    JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
    JR_STATUSSCREEN407_CARD_FRONT_USB,
    JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
    JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT,
    JR_STATUSSCREEN407_CARD_INSTALL
};

enum jr_statusscreen407_level {
    JR_STATUSSCREEN407_UNKNOWN = 0,
    JR_STATUSSCREEN407_OK = 1,
    JR_STATUSSCREEN407_WARN = 2,
    JR_STATUSSCREEN407_ERROR = 3
};

enum jr_statusscreen407_feedback {
    JR_STATUSSCREEN407_FEEDBACK_READY = 0,
    JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK = 1,
    JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED = 2,
    JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE = 3
};

struct jr_statusscreen407_snapshot {
    int level[JR_STATUSSCREEN407_CARDS];
    char detail[JR_STATUSSCREEN407_CARDS][JR_STATUSSCREEN407_DETAIL_MAX];
};

struct jr_statusscreen407_ops {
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
    /* Fill the status cards; returns 1 on success, 0 unavailable. */
    int (*collect)(void *, struct jr_statusscreen407_snapshot *out);
    /* Optional status report export: 1 on success, 0 on USB file error, -1
     * when the USB path or file callbacks are unavailable. */
    int (*export_report)(void *);
    uint32_t timeout_ms;
};

struct jr_statusscreen407 {
    const struct jr_statusscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms, timeout_ms;
    int have_time;
    int level[JR_STATUSSCREEN407_CARDS];
    char detail[JR_STATUSSCREEN407_CARDS][JR_STATUSSCREEN407_DETAIL_MAX];
    int overall, feedback;
    int refresh_x, refresh_y, refresh_w, refresh_h;
    int export_x, export_y, export_w, export_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, collect_errors, timeouts;
    unsigned export_attempts, export_ok, export_errors, export_unavailable;
};

int jr_statusscreen407_init(struct jr_statusscreen407 *,
                            const struct jr_statusscreen407_ops *);
int jr_statusscreen407_open(struct jr_statusscreen407 *);
int jr_statusscreen407_close(struct jr_statusscreen407 *);
/* Re-read status cards and redraw when open. Returns 1 when collected. */
int jr_statusscreen407_refresh(struct jr_statusscreen407 *);
/* Poll touch for REFRESH and timeout. Returns 1 while open, 0 when closed or
 * timed out, -1 on invalid input or touch-read error. */
int jr_statusscreen407_update(struct jr_statusscreen407 *);
int jr_statusscreen407_running(const struct jr_statusscreen407 *);
int jr_statusscreen407_status(const struct jr_statusscreen407 *);
int jr_statusscreen407_feedback(const struct jr_statusscreen407 *);
#endif
