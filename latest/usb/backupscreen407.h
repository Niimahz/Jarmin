#ifndef JR_BACKUPSCREEN407_H
#define JR_BACKUPSCREEN407_H
#include <stddef.h>
#include <stdint.h>

/* Production on-LCD settings backup screen. Full-screen dark panel with
 * header "Settings Backup", a status card showing the last backup result,
 * time, path and USB icon, large "BACKUP NOW" and "RESTORE" buttons plus a
 * "FACTORY RESET" button with two-tap confirmation, a result message, and a
 * bottom OEM exit hint. The screen closes through the assembly API/key or
 * after timeout when a platform clock is available; backup/restore/reset
 * actions are platform callbacks and never block OEM return. */
enum {
    JR_BACKUPSCREEN407_BG = 0x0841,
    JR_BACKUPSCREEN407_CARD = 0x18E3,
    JR_BACKUPSCREEN407_BUTTON = 0x2945,
    JR_BACKUPSCREEN407_BUTTON_ACTIVE = 0x4A69,
    JR_BACKUPSCREEN407_WHITE = 0xFFFF,
    JR_BACKUPSCREEN407_GREEN = 0x07E0,
    JR_BACKUPSCREEN407_RED = 0xF800,
    JR_BACKUPSCREEN407_YELLOW = 0xFFE0,
    JR_BACKUPSCREEN407_GRAY = 0x8410,
    JR_BACKUPSCREEN407_DEFAULT_TIMEOUT_MS = 15000
};

enum jr_backupscreen407_action {
    JR_BACKUPSCREEN407_ACTION_NONE = 0,
    JR_BACKUPSCREEN407_ACTION_BACKUP = 1,
    JR_BACKUPSCREEN407_ACTION_RESTORE = 2,
    JR_BACKUPSCREEN407_ACTION_RESET = 3
};

enum jr_backupscreen407_feedback {
    JR_BACKUPSCREEN407_READY = 0,
    JR_BACKUPSCREEN407_BACKUP_OK = 1,
    JR_BACKUPSCREEN407_BACKUP_FAILED = 2,
    JR_BACKUPSCREEN407_RESTORE_OK = 3,
    JR_BACKUPSCREEN407_RESTORE_FAILED = 4,
    JR_BACKUPSCREEN407_RESET_OK = 5,
    JR_BACKUPSCREEN407_RESET_FAILED = 6
};

struct jr_backupscreen407_status {
    int configured;
    int have_backup;
    int success;
    const char *result;
    const char *path;
    uint32_t time_ms;
    int have_time;
};

struct jr_backupscreen407_ops {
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
    /* Fill the last backup status; returns 1 when available. */
    int (*status)(void *, struct jr_backupscreen407_status *out);
    /* Execute manual backup / restore / factory reset; return 1 on success,
     * 0 on failure. */
    int (*backup_now)(void *);
    int (*restore_backup)(void *);
    int (*factory_reset)(void *);
    uint32_t timeout_ms;
};

struct jr_backupscreen407 {
    const struct jr_backupscreen407_ops *ops;
    int active, open, touch_down;
    unsigned width, height;
    uint32_t opened_ms, timeout_ms;
    int pending_action, feedback;
    int backup_x, backup_y, backup_w, backup_h;
    int restore_x, restore_y, restore_w, restore_h;
    int reset_x, reset_y, reset_w, reset_h;
    unsigned renders, present_errors, touch_events, touch_errors;
    unsigned status_errors, confirmations, backup_attempts, backup_ok;
    unsigned restore_attempts, restore_ok, reset_attempts, reset_ok;
    unsigned timeouts;
};

int jr_backupscreen407_init(struct jr_backupscreen407 *,
                            const struct jr_backupscreen407_ops *);
int jr_backupscreen407_open(struct jr_backupscreen407 *);
int jr_backupscreen407_close(struct jr_backupscreen407 *);
/* Touch polling and timeout. Returns 1 while open, 0 when closed or timed
 * out, -1 on invalid input or touch-read error. */
int jr_backupscreen407_update(struct jr_backupscreen407 *);
int jr_backupscreen407_running(const struct jr_backupscreen407 *);
int jr_backupscreen407_pending(const struct jr_backupscreen407 *);
#endif
