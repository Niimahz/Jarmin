#ifndef JR_DISPLAYTESTSCREEN407_H
#define JR_DISPLAYTESTSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD display and touch test screen. Full-screen test area
 * painted with the selected colour (red, green, blue, white, black) that
 * advances on every touch. The dark header reads "Display & Touch Test" and
 * the bottom hint reads "OEM KEY: EXIT". A circular and cross marker is drawn
 * at the last touch position and a "LAST TOUCH" summary card shows the
 * coordinates and touch count. Touch buttons "NEXT COLOR" and "SAVE REPORT"
 * cycle the colour and write the test result through the optional report
 * callback with a visible feedback line. The screen closes through the
 * assembly API/OEM key or timeout when a platform clock is available; without
 * a touch callback it shows "TOUCH CALLBACK MISSING" instead of failing and
 * needs no external dependency. */
enum {
    JR_DISPLAYTESTSCREEN407_BG = 0x0841,
    JR_DISPLAYTESTSCREEN407_CARD = 0x18E3,
    JR_DISPLAYTESTSCREEN407_BUTTON = 0x2945,
    JR_DISPLAYTESTSCREEN407_WHITE = 0xFFFF,
    JR_DISPLAYTESTSCREEN407_BLACK = 0x0000,
    JR_DISPLAYTESTSCREEN407_RED = 0xF800,
    JR_DISPLAYTESTSCREEN407_GREEN = 0x07E0,
    JR_DISPLAYTESTSCREEN407_BLUE = 0x001F,
    JR_DISPLAYTESTSCREEN407_YELLOW = 0xFFE0,
    JR_DISPLAYTESTSCREEN407_GRAY = 0x8410,
    JR_DISPLAYTESTSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_DISPLAYTESTSCREEN407_COLORS = 5
};

enum jr_displaytest407_feedback {
    JR_DISPLAYTEST407_FEEDBACK_READY = 0,
    JR_DISPLAYTEST407_FEEDBACK_SAVE_OK = 1,
    JR_DISPLAYTEST407_FEEDBACK_SAVE_FAILED = 2,
    JR_DISPLAYTEST407_FEEDBACK_SAVE_UNAVAILABLE = 3
};

struct jr_displaytest407_ops {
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
    /* Optional screen-mapped touch: 1 sample, 0 none, -1 error. When NULL
     * the screen still opens and reports TOUCH CALLBACK MISSING. */
    int (*touch_read)(void *, uint16_t *x, uint16_t *y, int *pressed);
    /* Optional monotonic clock; without it timeout is not enforced. */
    uint32_t (*time_ms)(void *);
    /* Optional test report save: 1 on success, 0 on USB file error,
     * -1 when the USB path or file callbacks are unavailable. */
    int (*save_report)(void *);
    uint32_t timeout_ms;
};

struct jr_displaytest407 {
    const struct jr_displaytest407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, timeout_ms;
    int have_time;
    int timed_out;
    int color;
    unsigned touches, color_changes;
    uint16_t last_x, last_y;
    int have_touch;
    int feedback;
    int next_x, next_y, next_w, next_h;
    int save_x, save_y, save_w, save_h;
    unsigned renders, present_errors;
    unsigned touch_events, touch_errors, timeouts;
    unsigned save_attempts, save_ok, save_errors, save_unavailable;
};

int jr_displaytest407_init(struct jr_displaytest407 *,
                          const struct jr_displaytest407_ops *);
int jr_displaytest407_open(struct jr_displaytest407 *);
int jr_displaytest407_close(struct jr_displaytest407 *);
/* Advance the touch polling, colour cycling and timeout. Returns 1 while
 * open, 0 when closed or timed out, -1 on invalid input or touch-read error. */
int jr_displaytest407_update(struct jr_displaytest407 *);
int jr_displaytest407_running(const struct jr_displaytest407 *);
int jr_displaytest407_color(const struct jr_displaytest407 *);
unsigned jr_displaytest407_touches(const struct jr_displaytest407 *);
int jr_displaytest407_last_touch(const struct jr_displaytest407 *,
                                 uint16_t *x, uint16_t *y);
int jr_displaytest407_feedback(const struct jr_displaytest407 *);
#endif
