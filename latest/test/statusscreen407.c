#include "../usb/statusscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int src_level[JR_STATUSSCREEN407_CARDS];
    char src_detail[JR_STATUSSCREEN407_CARDS][JR_STATUSSCREEN407_DETAIL_MAX];
    int collect_fail;
    unsigned collect_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    int header_seen, exit_seen, refresh_seen;
    int overall_ok_seen, overall_warn_seen, overall_error_seen;
    int overall_unknown_seen;
    int overall_ok_green, overall_error_red, overall_unknown_yellow;
    int updated_time_seen, updated_none_seen;
    int boot_label_seen, backup_label_seen, eventlog_label_seen;
    int display_label_seen, front_label_seen, dashboard_label_seen;
    int transition_label_seen, transition_detail_seen;
    int ok_detail_color, warn_detail_color, error_detail_color;
    int unavailable_seen, restored_seen, corrupt_log_seen, no_backup_seen;
    int export_calls, export_result;
    int export_label_seen, report_saved_seen, export_failed_seen;
    int usb_unconfigured_seen;
};

static struct fake f;
static struct jr_statusscreen407 screen;
static struct jr_statusscreen407_ops ops;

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
static int collect_cb(void *ctx, struct jr_statusscreen407_snapshot *out);
static int export_cb(void *ctx);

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
    ops.collect = collect_cb;
    ops.export_report = export_cb;
    ops.timeout_ms = 5000;
    f.now = 1000;
    f.export_result = 1;
    for (unsigned i = 0; i < JR_STATUSSCREEN407_CARDS; i++) {
        f.src_level[i] = JR_STATUSSCREEN407_OK;
        snprintf(f.src_detail[i], sizeof f.src_detail[i], "ok %u", i);
    }
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_STATUSSCREEN407_BG);
    f.clear_calls++;
}

static void fill_cb(void *ctx, int x, int y, int w, int h, uint32_t color)
{
    assert(ctx == &f && w > 0 && h > 0 && x >= 0 && y >= 0);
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
    f.text_calls++;
    if (!strcmp(text, "Device Status")) f.header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "REFRESH")) f.refresh_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.usb_unconfigured_seen = 1;
    if (!strcmp(text, "OVERALL: OK")) {
        f.overall_ok_seen = 1;
        if (color == JR_STATUSSCREEN407_GREEN) f.overall_ok_green = 1;
    }
    if (!strcmp(text, "OVERALL: WARNING")) f.overall_warn_seen = 1;
    if (!strcmp(text, "OVERALL: ERROR")) {
        f.overall_error_seen = 1;
        if (color == JR_STATUSSCREEN407_RED) f.overall_error_red = 1;
    }
    if (!strcmp(text, "OVERALL: UNKNOWN")) {
        f.overall_unknown_seen = 1;
        if (color == JR_STATUSSCREEN407_YELLOW)
            f.overall_unknown_yellow = 1;
    }
    if (!strcmp(text, "UPDATED: T=1000ms") ||
        !strcmp(text, "UPDATED: T=2000ms")) f.updated_time_seen = 1;
    if (!strcmp(text, "UPDATED: --")) f.updated_none_seen = 1;
    if (!strcmp(text, "BOOT/RESTORE")) f.boot_label_seen = 1;
    if (!strcmp(text, "SETTINGS BACKUP")) f.backup_label_seen = 1;
    if (!strcmp(text, "EVENT LOG")) f.eventlog_label_seen = 1;
    if (!strcmp(text, "DISPLAY/AUDIO")) f.display_label_seen = 1;
    if (!strcmp(text, "FRONT/USB")) f.front_label_seen = 1;
    if (!strcmp(text, "USB DASHBOARD")) f.dashboard_label_seen = 1;
    if (!strcmp(text, "TRANSITION EXPORT")) f.transition_label_seen = 1;
    if (!strcmp(text, "ok route error T=2000ms exp=1 err=0 sup=0 "
                      "settings.bak.usbtransitions"))
        f.transition_detail_seen = 1;
    if (!strcmp(text, "restored")) {
        f.restored_seen = 1;
        if (color == JR_STATUSSCREEN407_GREEN) f.ok_detail_color = 1;
    }
    if (!strcmp(text, "no backup")) {
        f.no_backup_seen = 1;
        if (color == JR_STATUSSCREEN407_YELLOW) f.warn_detail_color = 1;
    }
    if (!strcmp(text, "corrupt log")) {
        f.corrupt_log_seen = 1;
        if (color == JR_STATUSSCREEN407_RED) f.error_detail_color = 1;
    }
    if (!strcmp(text, "unavailable")) f.unavailable_seen = 1;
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

static int collect_cb(void *ctx, struct jr_statusscreen407_snapshot *out)
{
    assert(ctx == &f && out);
    f.collect_calls++;
    if (f.collect_fail) return 0;
    for (unsigned i = 0; i < JR_STATUSSCREEN407_CARDS; i++) {
        out->level[i] = f.src_level[i];
        snprintf(out->detail[i], sizeof out->detail[i], "%s",
                 f.src_detail[i]);
    }
    return 1;
}

static int export_cb(void *ctx)
{
    assert(ctx == &f);
    f.export_calls++;
    return f.export_result;
}

static void set_card(unsigned card, int level, const char *detail)
{
    f.src_level[card] = level;
    snprintf(f.src_detail[card], sizeof f.src_detail[card], "%s", detail);
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_statusscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_statusscreen407_update(&screen) == 1);
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_statusscreen407_init(NULL, &ops) < 0);
    assert(jr_statusscreen407_init(&screen, NULL) < 0);
    struct jr_statusscreen407_ops bad = ops;
    bad.collect = NULL;
    assert(jr_statusscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.touch_read = NULL;
    assert(jr_statusscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_statusscreen407_init(&screen, &bad) < 0);
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 5000 &&
           jr_statusscreen407_running(&screen) == 0);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_UNKNOWN);
    assert(jr_statusscreen407_update(&screen) == 0);
    assert(jr_statusscreen407_open(NULL) == 0);
    assert(jr_statusscreen407_close(NULL) == 0);
    assert(jr_statusscreen407_update(NULL) == -1);
    assert(jr_statusscreen407_refresh(NULL) == 0);
    assert(!jr_statusscreen407_running(NULL));

    reset_fake();
    ops.timeout_ms = 0;
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == JR_STATUSSCREEN407_DEFAULT_TIMEOUT_MS);
}

static void test_render_refresh_and_overall(void)
{
    reset_fake();
    set_card(JR_STATUSSCREEN407_CARD_BOOT, JR_STATUSSCREEN407_OK,
             "restored");
    set_card(JR_STATUSSCREEN407_CARD_BACKUP, JR_STATUSSCREEN407_OK, "ok");
    set_card(JR_STATUSSCREEN407_CARD_EVENTLOG, JR_STATUSSCREEN407_OK,
             "3 records");
    set_card(JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO, JR_STATUSSCREEN407_OK,
             "ready");
    set_card(JR_STATUSSCREEN407_CARD_FRONT_USB, JR_STATUSSCREEN407_OK,
             "carplay");
    set_card(JR_STATUSSCREEN407_CARD_USB_DASHBOARD, JR_STATUSSCREEN407_OK,
             "route ok, ready");
    set_card(JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT,
             JR_STATUSSCREEN407_OK,
             "ok route error T=2000ms exp=1 err=0 sup=0 "
             "settings.bak.usbtransitions");
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(jr_statusscreen407_running(&screen));
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_OK);
    assert(f.collect_calls == 1 && screen.refreshes == 1);
    assert(f.header_seen && f.exit_seen && f.refresh_seen);
    assert(f.boot_label_seen && f.backup_label_seen &&
           f.eventlog_label_seen && f.display_label_seen &&
           f.front_label_seen && f.dashboard_label_seen &&
           f.transition_label_seen && f.transition_detail_seen);
    assert(f.overall_ok_seen && f.overall_ok_green);
    assert(f.updated_time_seen && f.restored_seen && f.ok_detail_color);
    assert(f.circle_calls == JR_STATUSSCREEN407_CARDS && f.fill_calls >= 9 &&
           f.clear_calls == 1 && f.present_calls == 1);
    assert(screen.present_errors == 0);

    f.now = 2000;
    set_card(JR_STATUSSCREEN407_CARD_BOOT, JR_STATUSSCREEN407_OK,
             "restored");
    set_card(JR_STATUSSCREEN407_CARD_BACKUP, JR_STATUSSCREEN407_WARN,
             "no backup");
    set_card(JR_STATUSSCREEN407_CARD_EVENTLOG, JR_STATUSSCREEN407_ERROR,
             "corrupt log");
    set_card(JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
             JR_STATUSSCREEN407_UNKNOWN, "audio off");
    set_card(JR_STATUSSCREEN407_CARD_FRONT_USB, JR_STATUSSCREEN407_OK,
             "no phone");
    set_card(JR_STATUSSCREEN407_CARD_USB_DASHBOARD, JR_STATUSSCREEN407_OK,
             "route ok, ready");
    int sx = screen.refresh_x + screen.refresh_w / 2;
    int sy = screen.refresh_y + screen.refresh_h / 2;
    tap(sx, sy);
    assert(f.collect_calls == 2 && screen.refreshes == 2);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_ERROR);
    assert(f.overall_error_seen && f.overall_error_red);
    assert(f.no_backup_seen && f.warn_detail_color);
    assert(f.corrupt_log_seen && f.error_detail_color);
    assert(f.updated_time_seen);
    assert(screen.level[JR_STATUSSCREEN407_CARD_EVENTLOG] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(screen.detail[JR_STATUSSCREEN407_CARD_EVENTLOG],
                   "corrupt log"));

    set_card(JR_STATUSSCREEN407_CARD_EVENTLOG, JR_STATUSSCREEN407_OK,
             "3 records");
    assert(jr_statusscreen407_refresh(&screen) == 1);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_WARN);
    assert(f.overall_warn_seen);

    set_card(JR_STATUSSCREEN407_CARD_BACKUP, JR_STATUSSCREEN407_OK, "ok");
    set_card(JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
             JR_STATUSSCREEN407_OK, "ready");
    set_card(JR_STATUSSCREEN407_CARD_FRONT_USB, JR_STATUSSCREEN407_UNKNOWN,
             "no phone");
    assert(jr_statusscreen407_refresh(&screen) == 1);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_WARN);
    for (unsigned i = 0; i < JR_STATUSSCREEN407_CARDS; i++)
        set_card(i, JR_STATUSSCREEN407_UNKNOWN, "no phone");
    assert(jr_statusscreen407_refresh(&screen) == 1);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_UNKNOWN);
    assert(f.overall_unknown_seen && f.overall_unknown_yellow);
    assert(jr_statusscreen407_close(&screen) == 1);
    assert(jr_statusscreen407_close(&screen) == 0);
}

static void test_collect_failure_and_timeout(void)
{
    reset_fake();
    f.collect_fail = 1;
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(screen.collect_errors == 1 && screen.refreshes == 0);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_UNKNOWN);
    assert(f.overall_unknown_seen && f.unavailable_seen);
    assert(jr_statusscreen407_close(&screen) == 1);

    reset_fake();
    ops.time_ms = NULL;
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(f.updated_none_seen);
    f.now = 999999;
    assert(jr_statusscreen407_update(&screen) == 1);
    assert(jr_statusscreen407_running(&screen));
    assert(jr_statusscreen407_close(&screen) == 1);

    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(screen.opened_ms == 100);
    f.now = 199;
    assert(jr_statusscreen407_update(&screen) == 1);
    assert(jr_statusscreen407_running(&screen));
    f.now = 200;
    assert(jr_statusscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1 && !jr_statusscreen407_running(&screen));

    reset_fake();
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    f.touch_fail = 1;
    assert(jr_statusscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
    assert(jr_statusscreen407_close(&screen) == 1);
}

static void test_export_report_feedback(void)
{
    reset_fake();
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(f.export_label_seen && f.refresh_seen);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_READY);
    assert(jr_statusscreen407_feedback(NULL) ==
           JR_STATUSSCREEN407_FEEDBACK_READY);
    int ex = screen.export_x + screen.export_w / 2;
    int ey = screen.export_y + screen.export_h / 2;
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    tap(ex, ey);
    assert(f.export_calls == 1 && screen.export_attempts == 1 &&
           screen.export_ok == 1 && screen.export_errors == 0);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.report_saved_seen && screen.renders >= 2);

    f.export_result = 0;
    tap(ex, ey);
    assert(f.export_calls == 2 && screen.export_attempts == 2 &&
           screen.export_errors == 1 && screen.export_ok == 1);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.export_failed_seen);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_OK);
    unsigned collects = f.collect_calls;
    unsigned refreshes = screen.refreshes;
    tap(rx, ry);
    assert(f.collect_calls == collects + 1 &&
           screen.refreshes == refreshes + 1);
    assert(jr_statusscreen407_status(&screen) == JR_STATUSSCREEN407_OK);

    f.export_result = -1;
    tap(ex, ey);
    assert(f.export_calls == 3 && screen.export_attempts == 3 &&
           screen.export_unavailable == 1);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.usb_unconfigured_seen);
    assert(jr_statusscreen407_close(&screen) == 1);
    assert(jr_statusscreen407_open(&screen) == 1);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_READY);
    assert(jr_statusscreen407_close(&screen) == 1);

    reset_fake();
    ops.export_report = NULL;
    assert(jr_statusscreen407_init(&screen, &ops) == 0);
    assert(jr_statusscreen407_open(&screen) == 1);
    ex = screen.export_x + screen.export_w / 2;
    ey = screen.export_y + screen.export_h / 2;
    tap(ex, ey);
    assert(f.export_calls == 0 && screen.export_attempts == 1 &&
           screen.export_unavailable == 1 && screen.export_errors == 0);
    assert(jr_statusscreen407_feedback(&screen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.usb_unconfigured_seen);
    assert(jr_statusscreen407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_render_refresh_and_overall();
    test_collect_failure_and_timeout();
    test_export_report_feedback();
    puts("PASS statusscreen407: Device Status summary, card colours, "
         "refresh, report export feedback and timeout");
    return 0;
}
