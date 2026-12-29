#ifndef JR_CALIBRATION407_H
#define JR_CALIBRATION407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD four-corner touch calibration screen. It renders the
 * dark calibration UI through the LCD draw callbacks, samples raw touch
 * presses at the four corner targets, computes x/y ranges, swap and invert,
 * validates the result, saves it through the platform callback and shows a
 * green-check success screen for a short auto-return delay. Invalid samples
 * or timeout save the safe default calibration instead. */
enum {
    JR_CALIBRATION407_BG = 0x0841,
    JR_CALIBRATION407_WHITE = 0xFFFF,
    JR_CALIBRATION407_ORANGE = 0xFD20,
    JR_CALIBRATION407_GREEN = 0x07E0,
    JR_CALIBRATION407_GRAY = 0x4208
};
enum { JR_CALIBRATION407_TARGETS = 4 };
enum { JR_CALIBRATION407_MIN_SPAN = 64 };

enum jr_calibration407_state {
    JR_CALIBRATION407_IDLE = 0,
    JR_CALIBRATION407_ACTIVE = 1,
    JR_CALIBRATION407_SUCCESS = 2,
    JR_CALIBRATION407_DONE = 3
};
enum jr_calibration407_result {
    JR_CALIBRATION407_RESULT_NONE = 0,
    JR_CALIBRATION407_RESULT_SAVED = 1,
    JR_CALIBRATION407_RESULT_FALLBACK = 2
};

struct jr_calibration407_ops {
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
    /* Raw touch sample: 1 sample, 0 none, -1 input error. */
    int (*touch_read)(void *, uint16_t *x, uint16_t *y, int *pressed);
    int (*save_touch)(void *, uint16_t x_min, uint16_t x_max, uint16_t y_min,
                      uint16_t y_max, int swap_xy, int invert_x, int invert_y);
    uint32_t timeout_ms, success_ms;
};

struct jr_calibration407 {
    const struct jr_calibration407_ops *ops;
    int active, state, result;
    unsigned target_index;
    uint16_t raw_x[JR_CALIBRATION407_TARGETS];
    uint16_t raw_y[JR_CALIBRATION407_TARGETS];
    int touch_down;
    uint32_t started_ms, success_started_ms;
    unsigned samples, completed, fallbacks, timeouts, invalid;
    unsigned save_errors, read_errors, present_errors;
};

int jr_calibration407_init(struct jr_calibration407 *,
                           const struct jr_calibration407_ops *);
int jr_calibration407_start(void *, uint32_t now_ms);
int jr_calibration407_update(void *, uint32_t now_ms);
int jr_calibration407_running(const struct jr_calibration407 *);
int jr_calibration407_state(const struct jr_calibration407 *);
int jr_calibration407_result(const struct jr_calibration407 *);
#endif
