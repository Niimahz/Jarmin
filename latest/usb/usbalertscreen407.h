#ifndef JR_USBALERTSCREEN407_H
#define JR_USBALERTSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD USB port alerts screen. Full-screen dark panel with
 * header "USB Port Alerts", a summary card with the number of ports holding an
 * active alert plus the last automatic transition-history export time and
 * result, two cards "DASHBOARD (SLOT 0)" and "FRONT (SLOT 1)" each with a
 * coloured status icon and rows for the last monitor state, the last alert
 * reason, the flap warning count/time and the last automatic history export
 * triggered by that port, a "RECENT ALERTS" list of the newest route/IO error
 * and flap warning events from the event log, a bottom touch "REFRESH" button
 * and the OEM exit hint. It only displays periodic monitor snapshots and
 * read-only event-log data, closes through the assembly API/OEM key or timeout
 * when a platform clock is available and never blocks OEM return. Missing
 * snapshot callbacks, monitor, touch callback or event log show explicit
 * messages. */
enum {
    JR_USBALERTSCREEN407_BG = 0x0841,
    JR_USBALERTSCREEN407_CARD = 0x18E3,
    JR_USBALERTSCREEN407_BUTTON = 0x2945,
    JR_USBALERTSCREEN407_WHITE = 0xFFFF,
    JR_USBALERTSCREEN407_GREEN = 0x07E0,
    JR_USBALERTSCREEN407_RED = 0xF800,
    JR_USBALERTSCREEN407_YELLOW = 0xFFE0,
    JR_USBALERTSCREEN407_GRAY = 0x8410,
    JR_USBALERTSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_USBALERTSCREEN407_PORTS = 2,
    JR_USBALERTSCREEN407_MAX_ALERTS = 4,
    JR_USBALERTSCREEN407_ALERT_MAX = 32,
    JR_USBALERTSCREEN407_KIND_PORT = 1,
    JR_USBALERTSCREEN407_KIND_FLAP = 2
};

struct jr_usbalertscreen407_port {
    int state;
    int have_sample;
    uint32_t last_ms;
    unsigned alerts;
    int flapping;
    unsigned flap_count;
    uint32_t flap_last_ms;
    char last_alert[JR_USBALERTSCREEN407_ALERT_MAX];
    int export_valid;
    uint32_t export_ms;
    int export_result;
    int export_trigger;
};

struct jr_usbalertscreen407_alert {
    int port;
    int kind;
    int code;
    uint32_t timestamp;
    int have_time;
    unsigned repeat;
};

struct jr_usbalertsscreen407_snapshot {
    int monitor_enabled;
    int log_available;
    int log_corrupt;
    int export_enabled;
    int export_valid;
    uint32_t export_ms;
    int export_result;
    int export_trigger;
    unsigned exports, errors, suppressed;
    unsigned active_alerts;
    struct jr_usbalertscreen407_port ports[JR_USBALERTSCREEN407_PORTS];
    unsigned alert_count;
    struct jr_usbalertscreen407_alert
        alerts[JR_USBALERTSCREEN407_MAX_ALERTS];
};

struct jr_usbalertscreen407_ops {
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
    /* Optional snapshot provider: fill both port alert rows, the last
     * automatic export state and recent alert events. 1 when filled. */
    int (*collect)(void *, struct jr_usbalertsscreen407_snapshot *out);
    uint32_t timeout_ms;
};

struct jr_usbalertscreen407 {
    const struct jr_usbalertscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms, timeout_ms;
    int have_time, available;
    struct jr_usbalertsscreen407_snapshot snapshot;
    int refresh_x, refresh_y, refresh_w, refresh_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, collect_errors, timeouts;
};

int jr_usbalertscreen407_init(struct jr_usbalertscreen407 *,
                              const struct jr_usbalertscreen407_ops *);
int jr_usbalertscreen407_open(struct jr_usbalertscreen407 *);
int jr_usbalertscreen407_close(struct jr_usbalertscreen407 *);
/* Re-read the alert snapshot and redraw when open. Returns 1 when collected,
 * 0 when unavailable. */
int jr_usbalertscreen407_refresh(struct jr_usbalertscreen407 *);
/* Touch REFRESH polling and timeout. Returns 1 while open, 0 when closed or
 * timed out, -1 on invalid input or touch-read error. */
int jr_usbalertscreen407_update(struct jr_usbalertscreen407 *);
int jr_usbalertscreen407_running(const struct jr_usbalertscreen407 *);
#endif
