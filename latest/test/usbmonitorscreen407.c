#include "../usb/usbmonitorscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    struct jr_usbmonitorscreen407_snapshot snap;
    int collect_result, collect_calls;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    unsigned green_circles, red_circles, yellow_circles;
    int header_seen, active_seen, disabled_seen, unavailable_seen;
    int touch_missing_seen, log_unavailable_seen, log_corrupt_seen;
    int no_events_seen;
    int dash_seen, front_seen, refresh_seen, exit_seen;
    int last_route_error_seen, last_ok_seen, last_disabled_seen;
    int last_io_error_seen;
    int time_2000_seen, time_1000_seen, time_none_seen;
    int probes4_seen, probes3_seen, trans2_seen, trans1_seen;
    int errors1_seen, errors0_seen, errors3_seen;
    int recent_seen, event_dash_err_seen, event_front_ok_seen;
    int export_result, export_calls;
    int export_label_seen, report_saved_seen, export_failed_seen;
    int unconfigured_seen;
    int reset_result, reset_calls;
    int reset_label_seen, confirm_reset_seen, counters_reset_seen;
    int reset_failed_seen, reset_unavailable_seen;
    int flap_warning_seen, flap_clear_seen;
};

static struct fake f;
static struct jr_usbmonitorscreen407 screen;
static struct jr_usbmonitorscreen407_ops ops;

static void clear_seen(void)
{
    f.header_seen = f.active_seen = f.disabled_seen = 0;
    f.unavailable_seen = f.touch_missing_seen = f.log_unavailable_seen = 0;
    f.log_corrupt_seen = f.no_events_seen = 0;
    f.dash_seen = f.front_seen = f.refresh_seen = f.exit_seen = 0;
    f.last_route_error_seen = f.last_ok_seen = f.last_disabled_seen = 0;
    f.last_io_error_seen = 0;
    f.time_2000_seen = f.time_1000_seen = f.time_none_seen = 0;
    f.probes4_seen = f.probes3_seen = f.trans2_seen = f.trans1_seen = 0;
    f.errors1_seen = f.errors0_seen = f.errors3_seen = 0;
    f.recent_seen = f.event_dash_err_seen = f.event_front_ok_seen = 0;
    f.export_label_seen = f.report_saved_seen = f.export_failed_seen = 0;
    f.unconfigured_seen = 0;
    f.reset_label_seen = f.confirm_reset_seen = f.counters_reset_seen = 0;
    f.reset_failed_seen = f.reset_unavailable_seen = 0;
    f.flap_warning_seen = f.flap_clear_seen = 0;
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_USBMONITORSCREEN407_BG);
    f.clear_calls++;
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
    assert(ctx == &f && cx >= 0 && cy >= 0 && radius > 0 && thickness > 0 &&
           filled);
    if (color == JR_USBMONITORSCREEN407_GREEN) f.green_circles++;
    else if (color == JR_USBMONITORSCREEN407_RED) f.red_circles++;
    else if (color == JR_USBMONITORSCREEN407_YELLOW) f.yellow_circles++;
    f.circle_calls++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "USB Port Monitor")) f.header_seen = 1;
    if (!strcmp(text, "MONITOR ACTIVE")) f.active_seen = 1;
    if (!strcmp(text, "MONITOR DISABLED")) f.disabled_seen = 1;
    if (!strcmp(text, "MONITOR UNAVAILABLE")) f.unavailable_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING")) f.touch_missing_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.log_unavailable_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.log_corrupt_seen = 1;
    if (!strcmp(text, "NO RECENT TRANSITIONS")) f.no_events_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.front_seen = 1;
    if (!strcmp(text, "REFRESH")) f.refresh_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "LAST: route error")) f.last_route_error_seen = 1;
    if (!strcmp(text, "LAST: ok")) f.last_ok_seen = 1;
    if (!strcmp(text, "LAST: disabled")) f.last_disabled_seen = 1;
    if (!strcmp(text, "LAST: io error")) f.last_io_error_seen = 1;
    if (!strcmp(text, "TIME: 2000ms")) f.time_2000_seen = 1;
    if (!strcmp(text, "TIME: 1000ms")) f.time_1000_seen = 1;
    if (!strcmp(text, "TIME: --")) f.time_none_seen = 1;
    if (!strcmp(text, "PROBES: 4")) f.probes4_seen = 1;
    if (!strcmp(text, "PROBES: 3")) f.probes3_seen = 1;
    if (!strcmp(text, "TRANS: 2")) f.trans2_seen = 1;
    if (!strcmp(text, "TRANS: 1")) f.trans1_seen = 1;
    if (!strcmp(text, "ERRORS: 1")) f.errors1_seen = 1;
    if (!strcmp(text, "ERRORS: 0")) f.errors0_seen = 1;
    if (!strcmp(text, "ERRORS: 3")) f.errors3_seen = 1;
    if (!strcmp(text, "RECENT TRANSITIONS")) f.recent_seen = 1;
    if (!strcmp(text, "DASHBOARD: route error T=2000ms"))
        f.event_dash_err_seen = 1;
    if (!strcmp(text, "FRONT: ok x2 T=1000ms"))
        f.event_front_ok_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.unconfigured_seen = 1;
    if (!strcmp(text, "RESET")) f.reset_label_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESET"))
        f.confirm_reset_seen = 1;
    if (!strcmp(text, "COUNTERS RESET")) f.counters_reset_seen = 1;
    if (!strcmp(text, "RESET FAILED")) f.reset_failed_seen = 1;
    if (!strcmp(text, "RESET UNAVAILABLE")) f.reset_unavailable_seen = 1;
    if (!strcmp(text, "FLAP: --")) f.flap_clear_seen = 1;
    if (!strcmp(text, "FLAP: 3 T=4000ms")) f.flap_warning_seen = 1;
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

static int collect_cb(void *ctx, struct jr_usbmonitorscreen407_snapshot *out)
{
    assert(ctx == &f && out);
    f.collect_calls++;
    if (!f.collect_result) return 0;
    *out = f.snap;
    return 1;
}

static int export_cb(void *ctx)
{
    assert(ctx == &f);
    f.export_calls++;
    return f.export_result;
}

static int reset_cb(void *ctx)
{
    assert(ctx == &f);
    f.reset_calls++;
    return f.reset_result;
}

static void fill_snapshot(void)
{
    memset(&f.snap, 0, sizeof f.snap);
    f.snap.monitor_enabled = 1;
    f.snap.log_available = 1;
    f.snap.ports[0].state = 3;
    f.snap.ports[0].have_sample = 1;
    f.snap.ports[0].last_ms = 2000;
    f.snap.ports[0].probes = 4;
    f.snap.ports[0].transitions = 2;
    f.snap.ports[0].errors = 1;
    f.snap.ports[1].state = 1;
    f.snap.ports[1].have_sample = 1;
    f.snap.ports[1].last_ms = 1000;
    f.snap.ports[1].probes = 3;
    f.snap.ports[1].transitions = 1;
    f.snap.ports[1].errors = 0;
    f.snap.event_count = 2;
    f.snap.events[0].port = 0;
    f.snap.events[0].state = 3;
    f.snap.events[0].timestamp = 2000;
    f.snap.events[0].have_time = 1;
    f.snap.events[0].repeat = 1;
    f.snap.events[1].port = 1;
    f.snap.events[1].state = 1;
    f.snap.events[1].timestamp = 1000;
    f.snap.events[1].have_time = 1;
    f.snap.events[1].repeat = 2;
}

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
    ops.reset_counters = reset_cb;
    ops.timeout_ms = 5000;
    f.now = 1000;
    f.collect_result = 1;
    f.export_result = 1;
    f.reset_result = 1;
    fill_snapshot();
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_usbmonitorscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_usbmonitorscreen407_update(&screen) == 1);
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_usbmonitorscreen407_init(NULL, &ops) < 0);
    assert(jr_usbmonitorscreen407_init(&screen, NULL) < 0);
    struct jr_usbmonitorscreen407_ops bad = ops;
    bad.clear = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.fill_rect = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_line = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_circle = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_text = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.present = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.height = 4097;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) < 0);
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(screen.active && screen.timeout_ms == 5000 &&
           !jr_usbmonitorscreen407_running(&screen));
    assert(jr_usbmonitorscreen407_open(NULL) == 0);
    assert(jr_usbmonitorscreen407_close(NULL) == 0);
    assert(jr_usbmonitorscreen407_refresh(NULL) == 0);
    assert(jr_usbmonitorscreen407_update(NULL) == -1);
    assert(!jr_usbmonitorscreen407_running(NULL));

    reset_fake();
    ops.timeout_ms = 0;
    ops.touch_read = NULL;
    ops.collect = NULL;
    bad = ops;
    assert(jr_usbmonitorscreen407_init(&screen, &bad) == 0);
    assert(screen.timeout_ms == JR_USBMONITORSCREEN407_DEFAULT_TIMEOUT_MS);
}

static void test_render_cards_events_and_refresh(void)
{
    reset_fake();
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(jr_usbmonitorscreen407_running(&screen));
    assert(f.collect_calls == 1 && screen.refreshes == 1 &&
           screen.available);
    assert(f.clear_calls == 1 && f.present_calls == 1 &&
           screen.renders == 1);
    assert(f.header_seen && f.active_seen && f.dash_seen && f.front_seen &&
           f.refresh_seen && f.exit_seen && f.recent_seen);
    assert(f.last_route_error_seen && f.last_ok_seen &&
           f.time_2000_seen && f.time_1000_seen &&
           f.probes4_seen && f.probes3_seen &&
           f.trans2_seen && f.trans1_seen &&
           f.errors1_seen && f.errors0_seen);
    assert(f.event_dash_err_seen && f.event_front_ok_seen);
    assert(f.green_circles == 1 && f.red_circles == 1 &&
           f.yellow_circles == 0);
    assert(!screen.snapshot.log_corrupt);

    /* REFRESH reads a new snapshot without touching external state. */
    clear_seen();
    fill_snapshot();
    f.snap.ports[1].state = 6;
    f.snap.ports[1].errors = 3;
    f.snap.event_count = 1;
    f.snap.events[0].port = 1;
    f.snap.events[0].state = 6;
    f.snap.events[0].timestamp = 3000;
    f.snap.events[0].have_time = 1;
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    assert(rx > 0 && ry > 0 && screen.refresh_w > 0 &&
           screen.refresh_h > 0);
    tap(rx, ry);
    assert(f.collect_calls == 2 && screen.refreshes == 2);
    assert(f.last_io_error_seen && f.errors3_seen);
    assert(!f.event_front_ok_seen);
    assert(screen.renders >= 2);
    assert(jr_usbmonitorscreen407_running(&screen));
    assert(jr_usbmonitorscreen407_close(&screen) == 1);
    assert(jr_usbmonitorscreen407_close(&screen) == 0);
    assert(jr_usbmonitorscreen407_update(&screen) == 0);
}

static void test_missing_messages_and_timeout(void)
{
    /* Monitor disabled keeps explicit message and disabled card rows. */
    reset_fake();
    f.snap.monitor_enabled = 0;
    f.snap.ports[0].state = 0;
    f.snap.ports[0].have_sample = 0;
    f.snap.ports[1].state = 0;
    f.snap.ports[1].have_sample = 0;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.disabled_seen && f.last_disabled_seen && f.time_none_seen);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Missing log and corrupt log messages. */
    reset_fake();
    f.snap.log_available = 0;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.log_unavailable_seen);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    reset_fake();
    f.snap.log_corrupt = 1;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.log_corrupt_seen);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Empty event list shows the no-transition message. */
    reset_fake();
    f.snap.event_count = 0;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.no_events_seen);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Missing collect callback and failed collect show unavailable. */
    reset_fake();
    ops.collect = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.unavailable_seen && !screen.available &&
           screen.collect_errors == 1);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    reset_fake();
    f.collect_result = 0;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.unavailable_seen && !screen.available &&
           screen.collect_errors == 1);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Missing touch callback still opens and shows the clear message. */
    reset_fake();
    ops.touch_read = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.touch_missing_seen);
    assert(jr_usbmonitorscreen407_update(&screen) == 1);
    assert(screen.touch_errors == 0);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Timeout closes the screen; touch error is reported. */
    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    f.now = 199;
    assert(jr_usbmonitorscreen407_update(&screen) == 1);
    f.now = 200;
    assert(jr_usbmonitorscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1 &&
           !jr_usbmonitorscreen407_running(&screen));
    f.touch_fail = 1;
    f.now = 300;
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(jr_usbmonitorscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
}

static void test_export_report_button(void)
{
    /* EXPORT REPORT calls the callback and shows success feedback while the
     * snapshot, REFRESH and close behaviour stay unchanged. */
    reset_fake();
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_READY);
    assert(jr_usbmonitorscreen407_feedback(NULL) ==
           JR_USBMONITORSCREEN407_FEEDBACK_READY);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.export_label_seen);
    int ex = screen.export_x + screen.export_w / 2;
    int ey = screen.export_y + screen.export_h / 2;
    assert(ex > 0 && ey > 0 && screen.export_w > 0 &&
           screen.export_h > 0);
    unsigned collect_before = (unsigned)f.collect_calls;
    f.export_result = 1;
    tap(ex, ey);
    assert(f.export_calls == 1);
    assert(screen.export_attempts == 1 && screen.export_ok == 1 &&
           screen.export_errors == 0 && screen.export_unavailable == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.report_saved_seen);
    assert((unsigned)f.collect_calls == collect_before);
    assert(jr_usbmonitorscreen407_running(&screen));

    /* USB file failure gives the failed feedback and keeps REFRESH working. */
    f.export_result = 0;
    tap(ex, ey);
    assert(f.export_calls == 2);
    assert(screen.export_attempts == 2 && screen.export_ok == 1 &&
           screen.export_errors == 1);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.export_failed_seen);
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    assert(rx > ex);
    tap(rx, ry);
    assert((unsigned)f.collect_calls == collect_before + 1);
    assert(jr_usbmonitorscreen407_running(&screen));

    /* Missing USB path/callback result gives the unavailable feedback. */
    f.export_result = -1;
    tap(ex, ey);
    assert(screen.export_attempts == 3 && screen.export_unavailable == 1);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen);

    /* Timeout still closes the screen after an export error. */
    f.now = 6000;
    assert(jr_usbmonitorscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1);
    assert(jr_usbmonitorscreen407_close(&screen) == 0);

    /* Opening again clears the feedback; a missing export callback reports
     * unavailable without touching the snapshot. */
    reset_fake();
    ops.export_report = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    ex = screen.export_x + screen.export_w / 2;
    ey = screen.export_y + screen.export_h / 2;
    tap(ex, ey);
    assert(screen.export_attempts == 1 && screen.export_unavailable == 1 &&
           screen.export_ok == 0 && screen.export_errors == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen);
    assert(screen.refreshes == 1 && screen.snapshot.event_count == 2);
    assert(jr_usbmonitorscreen407_running(&screen));
    assert(jr_usbmonitorscreen407_close(&screen) == 1);
}

static void test_reset_counters_confirm(void)
{
    /* RESET requires a second tap; a tap elsewhere cancels without change. */
    reset_fake();
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.reset_label_seen);
    int sx = screen.reset_x + screen.reset_w / 2;
    int sy = screen.reset_y + screen.reset_h / 2;
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    assert(sx > 0 && sy > 0 && rx > sx && ry > 0);
    struct jr_usbmonitorscreen407_snapshot before = screen.snapshot;
    unsigned collect_before = (unsigned)f.collect_calls;
    tap(sx, sy);
    assert(f.reset_calls == 0 && screen.reset_pending == 1);
    assert(f.confirm_reset_seen);
    assert(!memcmp(&before, &screen.snapshot, sizeof before));
    tap(320, 200);
    assert(screen.reset_pending == 0 && f.reset_calls == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_READY);
    assert(!memcmp(&before, &screen.snapshot, sizeof before));
    assert((unsigned)f.collect_calls == collect_before);

    /* Confirming resets the displayed counters and keeps last state/time. */
    tap(sx, sy);
    tap(sx, sy);
    assert(f.reset_calls == 1);
    assert(screen.reset_attempts == 1 && screen.reset_ok == 1 &&
           screen.reset_errors == 0 && screen.reset_unavailable == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK);
    assert(f.counters_reset_seen);
    assert((unsigned)f.collect_calls == collect_before);
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        assert(screen.snapshot.ports[slot].probes == 0 &&
               screen.snapshot.ports[slot].transitions == 0 &&
               screen.snapshot.ports[slot].errors == 0);
        assert(screen.snapshot.ports[slot].state ==
                   before.ports[slot].state &&
               screen.snapshot.ports[slot].have_sample ==
                   before.ports[slot].have_sample &&
               screen.snapshot.ports[slot].last_ms ==
                   before.ports[slot].last_ms);
    }
    assert(screen.snapshot.event_count == before.event_count &&
           screen.snapshot.monitor_enabled &&
           screen.snapshot.log_available);
    assert(jr_usbmonitorscreen407_running(&screen));

    /* Source error and missing callback show explicit feedback without
     * breaking REFRESH or closing. */
    f.reset_result = 0;
    tap(sx, sy);
    tap(sx, sy);
    assert(f.reset_calls == 2);
    assert(screen.reset_attempts == 2 && screen.reset_errors == 1);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED);
    assert(f.reset_failed_seen);
    assert(jr_usbmonitorscreen407_running(&screen));
    f.reset_result = -1;
    tap(sx, sy);
    tap(sx, sy);
    assert(screen.reset_attempts == 3 && screen.reset_unavailable == 1);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE);
    assert(f.reset_unavailable_seen);
    tap(rx, ry);
    assert((unsigned)f.collect_calls == collect_before + 1);
    assert(jr_usbmonitorscreen407_running(&screen));

    /* Closing clears a pending confirmation and opening starts clean. */
    tap(sx, sy);
    assert(screen.reset_pending == 1);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);
    assert(screen.reset_pending == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(screen.reset_pending == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_READY);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);

    /* Missing reset callback reports unavailable and leaves the snapshot. */
    reset_fake();
    ops.reset_counters = NULL;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    sx = screen.reset_x + screen.reset_w / 2;
    sy = screen.reset_y + screen.reset_h / 2;
    before = screen.snapshot;
    tap(sx, sy);
    tap(sx, sy);
    assert(screen.reset_attempts == 1 && screen.reset_unavailable == 1 &&
           screen.reset_ok == 0 && screen.reset_errors == 0);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE);
    assert(f.reset_unavailable_seen);
    assert(!memcmp(&before, &screen.snapshot, sizeof before));
    assert(screen.refreshes == 1 && screen.renders >= 2);
    assert(jr_usbmonitorscreen407_running(&screen));
    assert(jr_usbmonitorscreen407_close(&screen) == 1);
}

static void test_flap_warning_render(void)
{
    /* A flapping port shows its warning count/time and a red status icon
     * while a stable port shows the clear row. */
    reset_fake();
    f.snap.ports[0].state = 1;
    f.snap.ports[1].state = 1;
    f.snap.ports[1].flapping = 1;
    f.snap.ports[1].flap_count = 3;
    f.snap.ports[1].flap_last_ms = 4000;
    assert(jr_usbmonitorscreen407_init(&screen, &ops) == 0);
    assert(jr_usbmonitorscreen407_open(&screen) == 1);
    assert(f.flap_warning_seen && f.flap_clear_seen);
    assert(f.green_circles == 1 && f.red_circles == 1 &&
           f.yellow_circles == 0);
    assert(screen.snapshot.ports[1].flapping == 1 &&
           screen.snapshot.ports[1].flap_count == 3 &&
           screen.snapshot.ports[1].flap_last_ms == 4000);

    /* Reset clears the warning/counter while keeping the last state/time. */
    int sx = screen.reset_x + screen.reset_w / 2;
    int sy = screen.reset_y + screen.reset_h / 2;
    tap(sx, sy);
    tap(sx, sy);
    assert(jr_usbmonitorscreen407_feedback(&screen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK);
    assert(!screen.snapshot.ports[1].flapping &&
           screen.snapshot.ports[1].flap_count == 0 &&
           screen.snapshot.ports[1].flap_last_ms == 0);
    assert(screen.snapshot.ports[1].state == 1 &&
           screen.snapshot.ports[1].have_sample &&
           screen.snapshot.ports[1].last_ms == 1000);
    assert(screen.snapshot.ports[0].state == 1 &&
           !screen.snapshot.ports[0].flapping);
    assert(jr_usbmonitorscreen407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_render_cards_events_and_refresh();
    test_missing_messages_and_timeout();
    test_export_report_button();
    test_reset_counters_confirm();
    test_flap_warning_render();
    puts("PASS usbmonitorscreen407: both port cards, recent transitions, "
         "REFRESH, EXPORT REPORT feedback, RESET confirmation, flap warning, "
         "timeout and missing callback/log messages");
    return 0;
}
