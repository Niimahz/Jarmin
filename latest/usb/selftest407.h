#ifndef JR_SELFTEST407_H
#define JR_SELFTEST407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD hardware/chain self-test screen. A full-screen dark panel
 * with header "Hardware Self-Test", summary card (overall result and error
 * count), ten status rows (boot, USB front, USB dashboard, Apple auth, PND
 * session, display/touch, audio/mic, network, settings backup, last errors)
 * with pass/fail/unknown icon, short reason and last-checked timestamp, plus
 * a bottom hint for the OEM exit key, touch "SAVE REPORT" and "RE-RUN"
 * buttons and a report-save feedback line. The collector callback supplies
 * the status snapshot; screen, touch and time callbacks are platform
 * supplied. */
enum {
    JR_SELFTEST407_BG = 0x0841,
    JR_SELFTEST407_CARD = 0x18E3,
    JR_SELFTEST407_BUTTON = 0x2945,
    JR_SELFTEST407_WHITE = 0xFFFF,
    JR_SELFTEST407_GREEN = 0x07E0,
    JR_SELFTEST407_RED = 0xF800,
    JR_SELFTEST407_YELLOW = 0xFFE0,
    JR_SELFTEST407_GRAY = 0x8410,
    JR_SELFTEST407_ROWS = 10,
    JR_SELFTEST407_REASON_MAX = 48
};

enum jr_selftest407_status {
    JR_SELFTEST407_UNKNOWN = 0,
    JR_SELFTEST407_PASS = 1,
    JR_SELFTEST407_FAIL = 2
};

enum jr_selftest407_feedback {
    JR_SELFTEST407_FEEDBACK_READY = 0,
    JR_SELFTEST407_FEEDBACK_SAVE_OK = 1,
    JR_SELFTEST407_FEEDBACK_SAVE_FAILED = 2,
    JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE = 3
};

enum jr_selftest407_row_id {
    JR_SELFTEST407_ROW_BOOT = 0,
    JR_SELFTEST407_ROW_USB,
    JR_SELFTEST407_ROW_USB_DASHBOARD,
    JR_SELFTEST407_ROW_AUTH,
    JR_SELFTEST407_ROW_PND,
    JR_SELFTEST407_ROW_DISPLAY,
    JR_SELFTEST407_ROW_AUDIO,
    JR_SELFTEST407_ROW_NETWORK,
    JR_SELFTEST407_ROW_BACKUP,
    JR_SELFTEST407_ROW_ERRORS
};

struct jr_selftest407_row {
    int status;
    const char *reason;
};

struct jr_selftest407_snapshot {
    struct jr_selftest407_row rows[JR_SELFTEST407_ROWS];
    unsigned error_count;
};

struct jr_selftest407_ops {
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
    /* Touch coordinates are already mapped to screen pixels:
     * 1 sample, 0 none, -1 error. */
    int (*touch_read)(void *, uint16_t *x, uint16_t *y, int *pressed);
    uint32_t (*time_ms)(void *);
    /* Fill all rows and summary error count; 1 on success, 0 unavailable. */
    int (*collect)(void *, struct jr_selftest407_snapshot *out);
    /* Optional self-test report save: 1 on success, 0 on USB file error, -1
     * when the USB path or file callbacks are unavailable. */
    int (*save_report)(void *);
};

struct jr_selftest407 {
    const struct jr_selftest407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms;
    int row_status[JR_SELFTEST407_ROWS];
    char row_reason[JR_SELFTEST407_ROWS][JR_SELFTEST407_REASON_MAX];
    uint32_t row_checked_ms[JR_SELFTEST407_ROWS];
    unsigned error_count;
    int overall_status, feedback;
    int save_x, save_y, save_w, save_h;
    int rerun_x, rerun_y, rerun_w, rerun_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, reruns, collect_errors;
    unsigned save_attempts, save_ok, save_errors, save_unavailable;
};

int jr_selftest407_init(struct jr_selftest407 *,
                        const struct jr_selftest407_ops *);
int jr_selftest407_open(struct jr_selftest407 *);
int jr_selftest407_close(struct jr_selftest407 *);
/* Re-read the collector snapshot and redraw if open. Returns 1 when the
 * snapshot was collected, 0 when unavailable. */
int jr_selftest407_refresh(struct jr_selftest407 *);
/* Poll touch for the SAVE REPORT and RE-RUN buttons while open. Returns 1
 * while open and processed, 0 when closed/not open, -1 on input or touch-read
 * error. */
int jr_selftest407_update(struct jr_selftest407 *);
int jr_selftest407_running(const struct jr_selftest407 *);
int jr_selftest407_status(const struct jr_selftest407 *);
int jr_selftest407_feedback(const struct jr_selftest407 *);
int jr_selftest407_row_status(const struct jr_selftest407 *, unsigned row);
const char *jr_selftest407_row_reason(const struct jr_selftest407 *,
                                      unsigned row);
uint32_t jr_selftest407_row_checked_ms(const struct jr_selftest407 *,
                                       unsigned row);
unsigned jr_selftest407_error_count(const struct jr_selftest407 *);
#endif
