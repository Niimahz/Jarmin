#include "../usb/selftest407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    unsigned width, height;
    uint32_t time_now;
    int collect_result;
    struct jr_selftest407_snapshot snapshot;
    unsigned collect_calls;
    int clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    int present_calls;
    int header_seen, exit_seen, rerun_seen;
    int pass_seen, fail_seen, unknown_seen;
    int errors0_seen, errors2_seen;
    int boot_seen, usb_seen, auth_seen, pnd_seen;
    int display_seen, audio_seen, network_seen, errors_seen, backup_seen;
    int dash_seen, time5000_seen, time20000_seen, reason_ok_seen;
    int green_circles, red_circles, yellow_circles;
    uint32_t clear_color;
    int touch_available, touch_pressed, touch_error;
    uint16_t touch_x, touch_y;
};

static struct fake f;
static struct jr_selftest407 s;
static struct jr_selftest407_ops ops;

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f);
    f.clear_calls++;
    f.clear_color = color;
}

static void fill_cb(void *ctx, int x, int y, int w, int h, uint32_t color)
{
    assert(ctx == &f && x >= 0 && y >= 0 && w > 0 && h > 0);
    (void)color;
    f.fill_calls++;
}

static void line_cb(void *ctx, int x1, int y1, int x2, int y2, int thickness,
                    uint32_t color)
{
    assert(ctx == &f && x1 >= 0 && y1 >= 0 && x2 >= 0 && y2 >= 0 &&
           thickness > 0);
    (void)color;
    f.line_calls++;
}

static void circle_cb(void *ctx, int cx, int cy, int radius, int thickness,
                      int filled, uint32_t color)
{
    assert(ctx == &f && cx >= 0 && cy >= 0 && radius > 0 && thickness > 0);
    (void)filled;
    f.circle_calls++;
    if (color == JR_SELFTEST407_GREEN) f.green_circles++;
    else if (color == JR_SELFTEST407_RED) f.red_circles++;
    else if (color == JR_SELFTEST407_YELLOW) f.yellow_circles++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "Hardware Self-Test")) f.header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "RE-RUN")) f.rerun_seen = 1;
    if (!strcmp(text, "OVERALL: PASS")) f.pass_seen = 1;
    if (!strcmp(text, "OVERALL: FAIL")) f.fail_seen = 1;
    if (!strcmp(text, "OVERALL: UNKNOWN")) f.unknown_seen = 1;
    if (!strcmp(text, "ERRORS: 0")) f.errors0_seen = 1;
    if (!strcmp(text, "ERRORS: 2")) f.errors2_seen = 1;
    if (!strcmp(text, "BOOT/STARTUP")) f.boot_seen = 1;
    if (!strcmp(text, "USB FRONT")) f.usb_seen = 1;
    if (!strcmp(text, "USB DASHBOARD")) f.dash_seen = 1;
    if (!strcmp(text, "APPLE AUTH")) f.auth_seen = 1;
    if (!strcmp(text, "PND SESSION")) f.pnd_seen = 1;
    if (!strcmp(text, "DISPLAY/TOUCH")) f.display_seen = 1;
    if (!strcmp(text, "AUDIO/MIC")) f.audio_seen = 1;
    if (!strcmp(text, "NETWORK")) f.network_seen = 1;
    if (!strcmp(text, "SETTINGS BACKUP")) f.backup_seen = 1;
    if (!strcmp(text, "LAST ERRORS")) f.errors_seen = 1;
    if (!strcmp(text, "T=5000ms")) f.time5000_seen = 1;
    if (!strcmp(text, "T=20000ms")) f.time20000_seen = 1;
    if (!strcmp(text, "ok")) f.reason_ok_seen = 1;
}

static int present_cb(void *ctx)
{
    assert(ctx == &f);
    f.present_calls++;
    return 1;
}

static int touch_cb(void *ctx, uint16_t *x, uint16_t *y, int *pressed)
{
    assert(ctx == &f && x && y && pressed);
    if (f.touch_error) return -1;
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
    return f.time_now;
}

static int collect_cb(void *ctx, struct jr_selftest407_snapshot *out)
{
    assert(ctx == &f && out);
    f.collect_calls++;
    if (!f.collect_result) return 0;
    *out = f.snapshot;
    return 1;
}

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&s, 0, sizeof s);
    memset(&ops, 0, sizeof ops);
    f.width = 640;
    f.height = 480;
    f.collect_result = 1;
    ops.ctx = &f;
    ops.width = f.width;
    ops.height = f.height;
    ops.clear = clear_cb;
    ops.fill_rect = fill_cb;
    ops.draw_line = line_cb;
    ops.draw_circle = circle_cb;
    ops.draw_text = text_cb;
    ops.present = present_cb;
    ops.touch_read = touch_cb;
    ops.time_ms = time_cb;
    ops.collect = collect_cb;
    for (unsigned i = 0; i < JR_SELFTEST407_ROWS; i++) {
        f.snapshot.rows[i].status = JR_SELFTEST407_PASS;
        f.snapshot.rows[i].reason = "ok";
    }
    f.snapshot.error_count = 0;
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_selftest407_init(NULL, &ops) < 0);
    assert(jr_selftest407_init(&s, NULL) < 0);
    struct jr_selftest407_ops bad = ops;
    bad.collect = NULL;
    assert(jr_selftest407_init(&s, &bad) < 0);
    bad = ops;
    bad.time_ms = NULL;
    assert(jr_selftest407_init(&s, &bad) < 0);
    bad = ops;
    bad.touch_read = NULL;
    assert(jr_selftest407_init(&s, &bad) < 0);
    bad = ops;
    bad.width = 199;
    assert(jr_selftest407_init(&s, &bad) < 0);
    bad = ops;
    bad.height = 4097;
    assert(jr_selftest407_init(&s, &bad) < 0);
    assert(jr_selftest407_init(&s, &ops) == 0);
    assert(!jr_selftest407_running(&s));
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_UNKNOWN);
    assert(jr_selftest407_row_status(&s, 0) == JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(jr_selftest407_row_reason(&s, 0), "waiting"));
    assert(jr_selftest407_row_checked_ms(&s, 0) == 0);
    assert(jr_selftest407_error_count(&s) == 0);
    assert(jr_selftest407_update(&s) == 0);
    assert(jr_selftest407_close(&s) == 0);
    assert(jr_selftest407_running(NULL) == 0);
    assert(jr_selftest407_status(NULL) == JR_SELFTEST407_UNKNOWN);
    assert(jr_selftest407_row_status(NULL, 0) == JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(jr_selftest407_row_reason(NULL, 0), ""));
    assert(jr_selftest407_row_checked_ms(NULL, 0) == 0);
    assert(jr_selftest407_error_count(NULL) == 0);
}

static void test_open_pass_render(void)
{
    reset_fake();
    f.time_now = 5000;
    assert(jr_selftest407_init(&s, &ops) == 0);
    assert(jr_selftest407_open(&s) == 1);
    assert(jr_selftest407_running(&s));
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_PASS);
    assert(jr_selftest407_error_count(&s) == 0);
    assert(s.refreshes == 1 && s.renders == 1 && s.present_errors == 0);
    assert(f.collect_calls == 1 && f.clear_calls == 1 &&
           f.present_calls == 1);
    assert(f.clear_color == JR_SELFTEST407_BG);
    assert(f.header_seen && f.exit_seen && f.rerun_seen && f.pass_seen);
    assert(f.errors0_seen && f.boot_seen && f.usb_seen && f.dash_seen &&
           f.auth_seen &&
           f.pnd_seen && f.display_seen && f.audio_seen && f.network_seen &&
           f.backup_seen && f.errors_seen);
    assert(f.time5000_seen && f.reason_ok_seen);
    assert(f.green_circles >= JR_SELFTEST407_ROWS);
    assert(f.red_circles == 0 && f.yellow_circles == 0);
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        assert(jr_selftest407_row_status(&s, row) == JR_SELFTEST407_PASS);
        assert(!strcmp(jr_selftest407_row_reason(&s, row), "ok"));
        assert(jr_selftest407_row_checked_ms(&s, row) == 5000);
    }
    assert(s.opened_ms == 5000 && s.last_refresh_ms == 5000);
    assert(jr_selftest407_close(&s) == 1);
    assert(!jr_selftest407_running(&s));
    assert(jr_selftest407_update(&s) == 0);
    assert(jr_selftest407_close(&s) == 0);
}

static void test_mixed_status_and_refresh(void)
{
    reset_fake();
    f.time_now = 12000;
    f.snapshot.rows[JR_SELFTEST407_ROW_USB].status =
        JR_SELFTEST407_UNKNOWN;
    f.snapshot.rows[JR_SELFTEST407_ROW_USB].reason = "no phone";
    f.snapshot.rows[JR_SELFTEST407_ROW_AUTH].status = JR_SELFTEST407_FAIL;
    f.snapshot.rows[JR_SELFTEST407_ROW_AUTH].reason = "auth-timeout";
    f.snapshot.error_count = 2;
    assert(jr_selftest407_init(&s, &ops) == 0);
    assert(jr_selftest407_open(&s) == 1);
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_FAIL);
    assert(jr_selftest407_error_count(&s) == 2);
    assert(jr_selftest407_row_status(&s, JR_SELFTEST407_ROW_AUTH) ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(jr_selftest407_row_reason(&s,
        JR_SELFTEST407_ROW_AUTH), "auth-timeout"));
    assert(jr_selftest407_row_status(&s, JR_SELFTEST407_ROW_USB) ==
           JR_SELFTEST407_UNKNOWN);
    assert(f.fail_seen && f.errors2_seen);
    assert(f.red_circles >= 1 && f.yellow_circles >= 1);
    assert(!f.pass_seen);

    /* A later refresh updates statuses, reasons and timestamps. */
    for (unsigned i = 0; i < JR_SELFTEST407_ROWS; i++) {
        f.snapshot.rows[i].status = JR_SELFTEST407_PASS;
        f.snapshot.rows[i].reason = "ok";
    }
    f.snapshot.error_count = 0;
    f.time_now = 20000;
    f.pass_seen = 0;
    f.fail_seen = 0;
    assert(jr_selftest407_refresh(&s) == 1);
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_PASS);
    assert(s.refreshes == 2 && s.renders == 2);
    assert(jr_selftest407_row_checked_ms(&s, 0) == 20000);
    assert(f.time20000_seen && f.pass_seen && !f.fail_seen);
    assert(jr_selftest407_error_count(&s) == 0);

    /* An unknown row without failures gives an UNKNOWN overall result. */
    f.snapshot.rows[JR_SELFTEST407_ROW_NETWORK].status =
        JR_SELFTEST407_UNKNOWN;
    f.snapshot.rows[JR_SELFTEST407_ROW_NETWORK].reason = "not bound";
    f.unknown_seen = 0;
    assert(jr_selftest407_refresh(&s) == 1);
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_UNKNOWN);
    assert(f.unknown_seen && f.yellow_circles >= 1);
    assert(jr_selftest407_close(&s) == 1);
}

static void test_collect_failure(void)
{
    reset_fake();
    f.time_now = 7000;
    f.collect_result = 0;
    assert(jr_selftest407_init(&s, &ops) == 0);
    assert(jr_selftest407_open(&s) == 1);
    assert(s.collect_errors == 1 && s.refreshes == 0);
    assert(jr_selftest407_status(&s) == JR_SELFTEST407_UNKNOWN);
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        assert(jr_selftest407_row_status(&s, row) ==
               JR_SELFTEST407_UNKNOWN);
        assert(!strcmp(jr_selftest407_row_reason(&s, row),
                       "unavailable"));
        assert(jr_selftest407_row_checked_ms(&s, row) == 7000);
    }
    assert(jr_selftest407_error_count(&s) == 0);
    assert(jr_selftest407_close(&s) == 1);
}

static void test_touch_rerun(void)
{
    reset_fake();
    f.time_now = 1000;
    assert(jr_selftest407_init(&s, &ops) == 0);
    assert(jr_selftest407_open(&s) == 1);
    assert(s.reruns == 0 && s.refreshes == 1);
    int x = s.rerun_x + s.rerun_w / 2;
    int y = s.rerun_y + s.rerun_h / 2;
    assert(x > 0 && y > 0);
    f.time_now = 3000;
    f.touch_available = 1;
    f.touch_pressed = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    assert(jr_selftest407_update(&s) == 1);
    assert(s.reruns == 1 && s.refreshes == 2 && s.renders == 2);
    assert(s.touch_events == 1 && s.touch_down == 1);
    assert(jr_selftest407_row_checked_ms(&s, 0) == 3000);
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    f.touch_available = 1;
    assert(jr_selftest407_update(&s) == 1);
    assert(s.reruns == 1);
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    f.touch_available = 1;
    assert(jr_selftest407_update(&s) == 1);
    assert(s.touch_down == 0);
    f.touch_x = 1;
    f.touch_y = 1;
    f.touch_pressed = 1;
    f.touch_available = 1;
    assert(jr_selftest407_update(&s) == 1);
    assert(s.reruns == 1);
    f.touch_x = 1;
    f.touch_y = 1;
    f.touch_pressed = 0;
    f.touch_available = 1;
    assert(jr_selftest407_update(&s) == 1);
    f.touch_error = 1;
    assert(jr_selftest407_update(&s) == -1);
    assert(s.touch_errors == 1 && jr_selftest407_running(&s));
    f.touch_error = 0;
    assert(jr_selftest407_update(&s) == 1);
    assert(jr_selftest407_close(&s) == 1);
}

int main(void)
{
    test_init_validation();
    test_open_pass_render();
    test_mixed_status_and_refresh();
    test_collect_failure();
    test_touch_rerun();
    puts("PASS selftest407: self-test screen rows, summary, timestamps, "
         "touch re-run and close");
    return 0;
}
