#ifndef JR_INSTALLRECOVERYSCREEN407_H
#define JR_INSTALLRECOVERYSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD install & recovery screen. Full-screen dark panel with
 * header "Install & Recovery", a summary card showing package version/check
 * state, rows for pre-install check, boot record (stock/trial/confirmed) and
 * trial attempts, three large touch buttons "VERIFY PACKAGE",
 * "INSTALL / RESTORE" (with two-step confirmation) and "EXPORT REPORT"
 * (writes the on-device install readiness report), a bottom "REFRESH" button
 * and the OEM exit hint. Missing callbacks, package or boot information show
 * explicit messages; the screen never changes USB role or OEM return. */
enum {
    JR_INSTALLRECOVERYSCREEN407_BG = 0x0841,
    JR_INSTALLRECOVERYSCREEN407_CARD = 0x18E3,
    JR_INSTALLRECOVERYSCREEN407_BUTTON = 0x2945,
    JR_INSTALLRECOVERYSCREEN407_WHITE = 0xFFFF,
    JR_INSTALLRECOVERYSCREEN407_GREEN = 0x07E0,
    JR_INSTALLRECOVERYSCREEN407_RED = 0xF800,
    JR_INSTALLRECOVERYSCREEN407_YELLOW = 0xFFE0,
    JR_INSTALLRECOVERYSCREEN407_GRAY = 0x8410,
    JR_INSTALLRECOVERYSCREEN407_DEFAULT_TIMEOUT_MS = 15000,
    JR_INSTALLRECOVERYSCREEN407_MESSAGE_MAX = 48
};

struct jr_installrecoveryscreen407_snapshot {
    int configured;
    int check_result;
    char check_message[32];
    uint32_t check_ms;
    int check_have_time;
    int package_parsed;
    int package_valid;
    uint32_t package_garmin;
    uint32_t package_radio;
    uint32_t package_crc32;
    uint32_t package_size;
    int boot_info_valid;
    uint32_t active_slot;
    uint32_t state;
    uint32_t boot_attempts;
    uint32_t boot_limit;
    int action_available;
    int log_available;
    unsigned event_count;
    int op_valid;
    int op_stage;
    int op_result;
    char op_message[JR_INSTALLRECOVERYSCREEN407_MESSAGE_MAX];
};

struct jr_installrecoveryscreen407_ops {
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
    /* Fill the package/check/boot snapshot; 1 when filled. */
    int (*collect)(void *, struct jr_installrecoveryscreen407_snapshot *out);
    /* Run the read-only pre-install check: 1 ok, 0 error, -1 unavailable. */
    int (*verify)(void *);
    /* Run install or restore-stock action: 1 ok, 0 error, -1 unavailable. */
    int (*action)(void *);
    /* Export the install readiness report: 1 ok, 0 error, -1 unavailable. */
    int (*export_report)(void *);
    uint32_t timeout_ms;
};

struct jr_installrecoveryscreen407 {
    const struct jr_installrecoveryscreen407_ops *ops;
    int active, open, touch_down, available;
    unsigned width, height;
    uint32_t opened_ms, last_refresh_ms, timeout_ms;
    int have_time;
    struct jr_installrecoveryscreen407_snapshot snapshot;
    int feedback, action_armed;
    uint32_t action_package_crc32, action_package_size;
    uint32_t action_package_garmin, action_package_radio;
    uint32_t action_active_slot, action_state, action_boot_attempts;
    char message[JR_INSTALLRECOVERYSCREEN407_MESSAGE_MAX];
    int refresh_x, refresh_y, refresh_w, refresh_h;
    int verify_x, verify_y, verify_w, verify_h;
    int action_x, action_y, action_w, action_h;
    int export_x, export_y, export_w, export_h;
    unsigned refreshes, renders, present_errors;
    unsigned touch_events, touch_errors, collect_errors, timeouts;
    unsigned verify_attempts, verify_ok, verify_errors;
    unsigned action_attempts, action_ok, action_errors, action_unavailable;
    unsigned export_attempts, export_ok, export_errors, export_unavailable;
};

int jr_installrecoveryscreen407_init(
    struct jr_installrecoveryscreen407 *,
    const struct jr_installrecoveryscreen407_ops *);
int jr_installrecoveryscreen407_open(struct jr_installrecoveryscreen407 *);
int jr_installrecoveryscreen407_close(struct jr_installrecoveryscreen407 *);
int jr_installrecoveryscreen407_refresh(struct jr_installrecoveryscreen407 *);
int jr_installrecoveryscreen407_update(struct jr_installrecoveryscreen407 *);
int jr_installrecoveryscreen407_running(
    const struct jr_installrecoveryscreen407 *);
#endif
