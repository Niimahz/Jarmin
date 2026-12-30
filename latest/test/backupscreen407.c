#include "../usb/backupscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int configured, have_backup, success, have_time;
    const char *result;
    const char *path;
    uint32_t backup_time;
    int status_fail;
    int backup_result, restore_result, reset_result;
    unsigned backup_calls, restore_calls, reset_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    int header_seen, last_seen, no_backup_seen, unconfigured_seen;
    int unavailable_seen, backup_button_seen, restore_button_seen;
    int exit_seen, time_seen, path_seen, ok_text_seen, error_text_seen;
    int confirm_backup_seen, confirm_restore_seen;
    int backup_ok_seen, backup_fail_seen, restore_ok_seen, restore_fail_seen;
    int ready_seen;
    int reset_button_seen, confirm_reset_seen;
    int reset_ok_seen, reset_fail_seen;
};

static struct fake f;
static struct jr_backupscreen407 screen;
static struct jr_backupscreen407_ops ops;

static void clear_cb(void *ctx, uint32_t color);
static void fill_cb(void *ctx, int x, int y, int w, int h, uint32_t color);
static void line_cb(void *ctx, int x1, int y1, int x2, int y2, int thickness,
                    uint32_t color);
static void circle_cb(void *ctx, int cx, int cy, int radius, int thickness,
                      int filled, uint32_t color);
static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale);
static int present_cb(void *ctx);
static int touch_read_cb(void *ctx, uint16_t *x, uint16_t *y, int *pressed);
static uint32_t time_cb(void *ctx);
static int status_cb(void *ctx, struct jr_backupscreen407_status *out);
static int backup_cb(void *ctx);
static int restore_cb(void *ctx);
static int reset_cb(void *ctx);

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&screen, 0, sizeof screen);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.width = 640;
    ops.height = 480;
    ops.clear = clear_cb;
    ops.fill_rect = fill_cb;
    ops.draw_line = line_cb;
    ops.draw_circle = circle_cb;
    ops.draw_text = text_cb;
    ops.present = present_cb;
    ops.touch_read = touch_read_cb;
    ops.time_ms = time_cb;
    ops.status = status_cb;
    ops.backup_now = backup_cb;
    ops.restore_backup = restore_cb;
    ops.factory_reset = reset_cb;
    ops.timeout_ms = 5000;
    f.configured = 1;
    f.path = "settings.bak";
    f.have_time = 1;
    f.backup_result = 1;
    f.restore_result = 1;
    f.reset_result = 1;
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_BACKUPSCREEN407_BG);
    f.clear_calls++;
}

static void fill_cb(void *ctx, int x, int y, int w, int h, uint32_t color)
{
    assert(ctx == &f && w > 0 && h > 0);
    (void)x;
    (void)y;
    (void)color;
    f.fill_calls++;
}

static void line_cb(void *ctx, int x1, int y1, int x2, int y2, int thickness,
                    uint32_t color)
{
    assert(ctx == &f && thickness > 0);
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)color;
    f.line_calls++;
}

static void circle_cb(void *ctx, int cx, int cy, int radius, int thickness,
                      int filled, uint32_t color)
{
    assert(ctx == &f && radius > 0);
    (void)cx;
    (void)cy;
    (void)thickness;
    (void)filled;
    (void)color;
    f.circle_calls++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && scale >= 1 && x >= 0 && y >= 0);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "Settings Backup")) f.header_seen = 1;
    if (!strcmp(text, "LAST BACKUP")) f.last_seen = 1;
    if (!strcmp(text, "NO BACKUP YET")) f.no_backup_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.unconfigured_seen = 1;
    if (!strcmp(text, "STATUS UNAVAILABLE")) f.unavailable_seen = 1;
    if (!strcmp(text, "BACKUP NOW")) f.backup_button_seen = 1;
    if (!strcmp(text, "RESTORE")) f.restore_button_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "TIME: 2000 ms")) f.time_seen = 1;
    if (!strcmp(text, "PATH: settings.bak")) f.path_seen = 1;
    if (!strcmp(text, "ok")) f.ok_text_seen = 1;
    if (!strcmp(text, "usb-file-error")) f.error_text_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM BACKUP"))
        f.confirm_backup_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESTORE"))
        f.confirm_restore_seen = 1;
    if (!strcmp(text, "BACKUP OK")) f.backup_ok_seen = 1;
    if (!strcmp(text, "BACKUP FAILED")) f.backup_fail_seen = 1;
    if (!strcmp(text, "RESTORE OK")) f.restore_ok_seen = 1;
    if (!strcmp(text, "RESTORE FAILED")) f.restore_fail_seen = 1;
    if (!strcmp(text, "READY")) f.ready_seen = 1;
    if (!strcmp(text, "FACTORY RESET")) f.reset_button_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESET"))
        f.confirm_reset_seen = 1;
    if (!strcmp(text, "RESET OK")) f.reset_ok_seen = 1;
    if (!strcmp(text, "RESET FAILED")) f.reset_fail_seen = 1;
}

static int present_cb(void *ctx)
{
    assert(ctx == &f);
    f.present_calls++;
    return 1;
}

static int touch_read_cb(void *ctx, uint16_t *x, uint16_t *y, int *pressed)
{
    assert(ctx == &f && x && y && pressed);
    if (f.touch_fail) return -1;
    if (!f.touch_available) return 0;
    f.touch_available = 0;
    *x = f.touch_x;
    *y = f.touch_y;
    *pressed = f.touch_pressed;
    return 1;
}

static uint32_t time_cb(void *ctx)
{
    assert(ctx == &f);
    f.time_calls++;
    return f.now;
}

static int status_cb(void *ctx, struct jr_backupscreen407_status *out)
{
    assert(ctx == &f && out);
    if (f.status_fail) return 0;
    out->configured = f.configured;
    out->have_backup = f.have_backup;
    out->success = f.success;
    out->result = f.result;
    out->path = f.path;
    out->time_ms = f.backup_time;
    out->have_time = f.have_time;
    return 1;
}

static int backup_cb(void *ctx)
{
    assert(ctx == &f);
    f.backup_calls++;
    return f.backup_result;
}

static int restore_cb(void *ctx)
{
    assert(ctx == &f);
    f.restore_calls++;
    return f.restore_result;
}

static int reset_cb(void *ctx)
{
    assert(ctx == &f);
    f.reset_calls++;
    return f.reset_result;
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_backupscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_pressed = 0;
    assert(jr_backupscreen407_update(&screen) == 1);
}

static int button_center_x(int x, int w)
{
    return x + w / 2;
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_backupscreen407_init(NULL, &ops) < 0);
    assert(jr_backupscreen407_init(&screen, NULL) < 0);
    struct jr_backupscreen407_ops bad = ops;
    bad.status = NULL;
    assert(jr_backupscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.backup_now = NULL;
    assert(jr_backupscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.restore_backup = NULL;
    assert(jr_backupscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.factory_reset = NULL;
    assert(jr_backupscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_backupscreen407_init(&screen, &bad) < 0);
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 5000 &&
           jr_backupscreen407_running(&screen) == 0);
    assert(jr_backupscreen407_update(&screen) == 0);
    assert(jr_backupscreen407_open(NULL) == 0);
    assert(jr_backupscreen407_close(NULL) == 0);
    assert(jr_backupscreen407_update(NULL) == -1);
    assert(!jr_backupscreen407_running(NULL));
    assert(jr_backupscreen407_pending(NULL) ==
           JR_BACKUPSCREEN407_ACTION_NONE);
}

static void test_render_and_confirmations(void)
{
    reset_fake();
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(jr_backupscreen407_open(&screen) == 1);
    assert(jr_backupscreen407_running(&screen));
    assert(f.header_seen && f.last_seen && f.no_backup_seen &&
           f.backup_button_seen && f.restore_button_seen &&
           f.reset_button_seen && f.exit_seen &&
           f.path_seen && f.ready_seen);
    assert(f.fill_calls >= 4 && f.present_calls == 1 && f.line_calls >= 1);
    assert(screen.present_errors == 0);

    int bx = button_center_x(screen.backup_x, screen.backup_w);
    int by = screen.backup_y + screen.backup_h / 2;
    int rx = button_center_x(screen.restore_x, screen.restore_w);
    int ry = screen.restore_y + screen.restore_h / 2;
    tap(bx, by);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_BACKUP);
    assert(f.confirm_backup_seen && f.backup_calls == 0);
    f.have_backup = 1;
    f.success = 1;
    f.result = "ok";
    f.backup_time = 2000;
    tap(bx, by);
    assert(f.backup_calls == 1 && screen.backup_attempts == 1 &&
           screen.backup_ok == 1 && f.backup_ok_seen);
    assert(f.ok_text_seen && f.time_seen && f.path_seen);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_NONE);
    assert(screen.feedback == JR_BACKUPSCREEN407_BACKUP_OK);

    f.restore_result = 0;
    tap(rx, ry);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_RESTORE &&
           f.confirm_restore_seen && f.restore_calls == 0);
    tap(rx, ry);
    assert(f.restore_calls == 1 && f.restore_fail_seen &&
           screen.restore_attempts == 1 && screen.restore_ok == 0);
    f.restore_result = 1;
    tap(rx, ry);
    tap(rx, ry);
    assert(f.restore_calls == 2 && f.restore_ok_seen &&
           screen.restore_ok == 1);

    int qx = screen.reset_x + screen.reset_w / 2;
    int qy = screen.reset_y + screen.reset_h / 2;
    f.reset_result = 0;
    tap(qx, qy);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_RESET &&
           f.confirm_reset_seen && f.reset_calls == 0);
    tap(qx, qy);
    assert(f.reset_calls == 1 && f.reset_fail_seen &&
           screen.reset_attempts == 1 && screen.reset_ok == 0 &&
           screen.feedback == JR_BACKUPSCREEN407_RESET_FAILED);
    f.reset_result = 1;
    tap(qx, qy);
    tap(qx, qy);
    assert(f.reset_calls == 2 && f.reset_ok_seen &&
           screen.reset_attempts == 2 && screen.reset_ok == 1 &&
           screen.feedback == JR_BACKUPSCREEN407_RESET_OK);
    tap(qx, qy);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_RESET);
    tap((int)screen.width / 2, screen.backup_y + 2);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_NONE &&
           screen.feedback == JR_BACKUPSCREEN407_READY);
    assert(f.reset_calls == 2);

    /* Tapping outside cancels a pending confirmation. */
    tap(bx, by);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_BACKUP);
    tap((int)screen.width / 2, screen.backup_y + 2);
    assert(screen.pending_action == JR_BACKUPSCREEN407_ACTION_NONE);
    assert(screen.feedback == JR_BACKUPSCREEN407_READY);

    f.have_backup = 1;
    f.success = 0;
    f.result = "usb-file-error";
    assert(jr_backupscreen407_close(&screen) == 1);
    assert(!jr_backupscreen407_running(&screen));
    assert(jr_backupscreen407_close(&screen) == 0);
}

static void test_failure_feedback_and_status_states(void)
{
    reset_fake();
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    f.configured = 0;
    assert(jr_backupscreen407_open(&screen) == 1);
    assert(f.unconfigured_seen);
    assert(jr_backupscreen407_close(&screen) == 1);

    reset_fake();
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    f.have_backup = 1;
    f.success = 0;
    f.result = "usb-file-error";
    f.backup_time = 2000;
    assert(jr_backupscreen407_open(&screen) == 1);
    assert(f.error_text_seen && f.time_seen && f.path_seen);
    f.backup_result = 0;
    int bx = button_center_x(screen.backup_x, screen.backup_w);
    int by = screen.backup_y + screen.backup_h / 2;
    tap(bx, by);
    tap(bx, by);
    assert(f.backup_fail_seen && screen.backup_attempts == 1 &&
           screen.backup_ok == 0);
    assert(jr_backupscreen407_close(&screen) == 1);

    reset_fake();
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    f.status_fail = 1;
    assert(jr_backupscreen407_open(&screen) == 1);
    assert(f.unavailable_seen && screen.status_errors == 1);
    assert(jr_backupscreen407_close(&screen) == 1);
}

static void test_timeout_and_touch_error(void)
{
    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(jr_backupscreen407_open(&screen) == 1);
    assert(screen.opened_ms == 100);
    f.now = 199;
    assert(jr_backupscreen407_update(&screen) == 1);
    f.now = 200;
    assert(jr_backupscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1 && !jr_backupscreen407_running(&screen));

    reset_fake();
    ops.time_ms = NULL;
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(jr_backupscreen407_open(&screen) == 1);
    f.now = 999999;
    assert(jr_backupscreen407_update(&screen) == 1);
    assert(jr_backupscreen407_running(&screen));
    f.touch_fail = 1;
    assert(jr_backupscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
    assert(jr_backupscreen407_close(&screen) == 1);

    reset_fake();
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 5000);
    ops.timeout_ms = 0;
    assert(jr_backupscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == JR_BACKUPSCREEN407_DEFAULT_TIMEOUT_MS);
}

int main(void)
{
    test_init_validation();
    test_render_and_confirmations();
    test_failure_feedback_and_status_states();
    test_timeout_and_touch_error();
    puts("PASS backupscreen407: Settings Backup screen status, confirmation, "
         "actions, exit and timeout");
    return 0;
}
