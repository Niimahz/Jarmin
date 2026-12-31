#include "../usb/usbalertscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    struct jr_usbalertsscreen407_snapshot snap;
    int collect_result, collect_calls;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    int header_seen, active_seen, clear_seen, disabled_seen, unavailable_seen;
    int touch_missing_seen;
    int dash_seen, front_seen, refresh_seen, exit_seen, recent_seen;
    int count1_seen, count0_seen;
    int export_disabled_seen, no_export_seen, export_ok_seen, export_err_seen;
    int trigger_route_seen, trigger_none_seen;
    int state_ok_seen, state_err_seen, alert_err_seen, alert_none_seen;
    int flap_seen, flap_clear_seen;
    int port_export_none_seen, port_export_ok_seen, port_export_err_seen;
    int check_2000_seen, check_none_seen;
    int log_unavailable_seen, log_corrupt_seen, no_alerts_seen;
    int event_seen;
};

static struct fake f;
static struct jr_usbalertscreen407 screen;
static struct jr_usbalertscreen407_ops ops;

static void clear_seen(void)
{
    f.header_seen = f.active_seen = f.clear_seen = f.disabled_seen = 0;
    f.unavailable_seen = f.touch_missing_seen = 0;
    f.dash_seen = f.front_seen = f.refresh_seen = f.exit_seen = 0;
    f.recent_seen = f.count1_seen = f.count0_seen = 0;
    f.export_disabled_seen = f.no_export_seen = f.export_ok_seen = 0;
    f.export_err_seen = f.trigger_route_seen = f.trigger_none_seen = 0;
    f.state_ok_seen = f.state_err_seen = f.alert_err_seen = 0;
    f.alert_none_seen = f.flap_seen = f.flap_clear_seen = 0;
    f.port_export_none_seen = f.port_export_ok_seen = 0;
    f.port_export_err_seen = f.check_2000_seen = f.check_none_seen = 0;
    f.log_unavailable_seen = f.log_corrupt_seen = f.no_alerts_seen = 0;
    f.event_seen = 0;
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_USBALERTSCREEN407_BG);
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
    (void)color;
    f.circle_calls++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "USB Port Alerts")) f.header_seen = 1;
    if (!strcmp(text, "ALERTS ACTIVE")) f.active_seen = 1;
    if (!strcmp(text, "NO ACTIVE ALERTS")) f.clear_seen = 1;
    if (!strcmp(text, "MONITOR DISABLED")) f.disabled_seen = 1;
    if (!strcmp(text, "MONITOR UNAVAILABLE")) f.unavailable_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING")) f.touch_missing_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.front_seen = 1;
    if (!strcmp(text, "REFRESH")) f.refresh_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "RECENT ALERTS")) f.recent_seen = 1;
    if (!strcmp(text, "ACTIVE ALERTS: 1")) f.count1_seen = 1;
    if (!strcmp(text, "ACTIVE ALERTS: 0")) f.count0_seen = 1;
    if (!strcmp(text, "EXPORT DISABLED")) f.export_disabled_seen = 1;
    if (!strcmp(text, "NO EXPORT YET")) f.no_export_seen = 1;
    if (!strcmp(text, "LAST EXPORT: ok T=2000ms")) f.export_ok_seen = 1;
    if (!strcmp(text, "LAST EXPORT: usb-file-error T=2000ms"))
        f.export_err_seen = 1;
    if (!strcmp(text, "TRIGGER: route error")) f.trigger_route_seen = 1;
    if (!strcmp(text, "TRIGGER: --")) f.trigger_none_seen = 1;
    if (!strcmp(text, "STATE: ok")) f.state_ok_seen = 1;
    if (!strcmp(text, "STATE: route error")) f.state_err_seen = 1;
    if (!strcmp(text, "ALERT: route error")) f.alert_err_seen = 1;
    if (!strcmp(text, "ALERT: --")) f.alert_none_seen = 1;
    if (!strcmp(text, "FLAP: 3 T=4000ms")) f.flap_seen = 1;
    if (!strcmp(text, "FLAP: --")) f.flap_clear_seen = 1;
    if (!strcmp(text, "EXPORT: --")) f.port_export_none_seen = 1;
    if (!strcmp(text, "EXPORT: ok T=2000ms")) f.port_export_ok_seen = 1;
    if (!strcmp(text, "EXPORT: usb-file-error T=2000ms"))
        f.port_export_err_seen = 1;
    if (!strcmp(text, "CHECK: 2000ms")) f.check_2000_seen = 1;
    if (!strcmp(text, "CHECK: --")) f.check_none_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.log_unavailable_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.log_corrupt_seen = 1;
    if (!strcmp(text, "NO RECENT ALERTS")) f.no_alerts_seen = 1;
    if (!strcmp(text, "FRONT: route error x2 T=2000ms")) f.event_seen = 1;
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
    if (!f.touch_available) return 0;
    if (f.touch_fail) return -1;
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

static int collect_cb(void *ctx, struct jr_usbalertsscreen407_snapshot *out)
{
    assert(ctx == &f && out);
    f.collect_calls++;
    if (f.collect_result != 1) return f.collect_result;
    *out = f.snap;
    return 1;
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
    f.collect_result = 1;
}

static void fill_active_snapshot(void)
{
    memset(&f.snap, 0, sizeof f.snap);
    f.snap.monitor_enabled = 1;
    f.snap.log_available = 1;
    f.snap.export_enabled = 1;
    f.snap.export_valid = 1;
    f.snap.export_ms = 2000;
    f.snap.export_result = 0;
    f.snap.export_trigger = 1;
    f.snap.exports = 1;
    f.snap.active_alerts = 1;
    f.snap.ports[0].state = 1;
    f.snap.ports[0].have_sample = 1;
    f.snap.ports[0].last_ms = 2000;
    f.snap.ports[1].state = 3;
    f.snap.ports[1].have_sample = 1;
    f.snap.ports[1].last_ms = 2000;
    f.snap.ports[1].alerts = 1;
    snprintf(f.snap.ports[1].last_alert,
             sizeof f.snap.ports[1].last_alert, "%s", "route error");
    f.snap.ports[1].export_valid = 1;
    f.snap.ports[1].export_ms = 2000;
    f.snap.ports[1].export_result = 0;
    f.snap.ports[1].export_trigger = 1;
    f.snap.alert_count = 1;
    f.snap.alerts[0].port = 1;
    f.snap.alerts[0].kind = JR_USBALERTSCREEN407_KIND_PORT;
    f.snap.alerts[0].code = 3;
    f.snap.alerts[0].have_time = 1;
    f.snap.alerts[0].timestamp = 2000;
    f.snap.alerts[0].repeat = 2;
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_usbalertscreen407_init(NULL, &ops) == -1);
    assert(jr_usbalertscreen407_init(&screen, NULL) == -1);
    struct jr_usbalertscreen407_ops bad = ops;
    bad.clear = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.fill_rect = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.draw_line = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.draw_circle = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.draw_text = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.present = NULL;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.width = 100;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    bad = ops;
    bad.height = 5000;
    assert(jr_usbalertscreen407_init(&screen, &bad) == -1);
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    assert(screen.active && screen.width == 640 && screen.height == 480);
    assert(screen.timeout_ms == JR_USBALERTSCREEN407_DEFAULT_TIMEOUT_MS);
    assert(!jr_usbalertscreen407_running(&screen));
    assert(jr_usbalertscreen407_running(NULL) == 0);
}

static void test_render_active_alerts(void)
{
    reset_fake();
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    fill_active_snapshot();
    f.now = 5000;
    clear_seen();
    assert(jr_usbalertscreen407_open(&screen) == 1);
    assert(jr_usbalertscreen407_running(&screen));
    assert(screen.available && screen.refreshes == 1 &&
           screen.renders == 1);
    assert(f.collect_calls == 1 && f.text_calls > 0 &&
           f.present_calls == 1);
    assert(f.header_seen && f.active_seen && f.dash_seen && f.front_seen &&
           f.refresh_seen && f.exit_seen && f.recent_seen);
    assert(f.count1_seen && f.export_ok_seen && f.trigger_route_seen);
    assert(f.state_ok_seen && f.state_err_seen && f.alert_err_seen &&
           f.alert_none_seen && f.flap_clear_seen);
    assert(f.port_export_none_seen && f.port_export_ok_seen &&
           f.check_2000_seen && f.event_seen);
    assert(screen.snapshot.ports[1].state == 3 &&
           screen.snapshot.export_valid &&
           screen.snapshot.alert_count == 1);

    /* Export failure and flapping warning are shown red/yellow with the
     * file result and the flap count/time. */
    f.snap.export_result = -2;
    f.snap.ports[0].export_valid = 1;
    f.snap.ports[0].export_ms = 2000;
    f.snap.ports[0].export_result = -2;
    f.snap.ports[0].flapping = 1;
    f.snap.ports[0].flap_count = 3;
    f.snap.ports[0].flap_last_ms = 4000;
    f.now = 6000;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(f.export_err_seen && f.port_export_err_seen && f.flap_seen);
    assert(screen.renders == 2);

    /* No export configured yet, no history events and a cleared alert state. */
    f.snap.export_enabled = 0;
    f.snap.export_valid = 0;
    f.snap.ports[0].state = 1;
    f.snap.ports[0].flapping = 0;
    f.snap.ports[0].export_valid = 0;
    f.snap.ports[1].state = 1;
    f.snap.ports[1].export_valid = 0;
    f.snap.ports[1].last_alert[0] = 0;
    f.snap.alert_count = 0;
    f.now = 7000;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(f.clear_seen && f.count0_seen && f.flap_clear_seen &&
           f.no_alerts_seen && f.port_export_none_seen &&
           f.export_disabled_seen);

    /* Export configured but no attempt yet: explicit empty rows. */
    f.snap.export_enabled = 1;
    f.snap.export_valid = 0;
    f.snap.ports[0].have_sample = 0;
    f.snap.ports[1].have_sample = 0;
    f.now = 7500;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(f.no_export_seen && f.trigger_none_seen && f.check_none_seen);

    /* Monitor disabled, missing history and corrupt log messages. */
    f.snap.monitor_enabled = 0;
    f.snap.log_available = 0;
    f.now = 8000;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(f.disabled_seen && f.log_unavailable_seen);
    f.snap.log_available = 1;
    f.snap.log_corrupt = 1;
    f.now = 9000;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(f.log_corrupt_seen);

    /* Missing collect callback reports the unavailable state. */
    f.collect_result = 0;
    f.now = 10000;
    clear_seen();
    assert(jr_usbalertscreen407_refresh(&screen) == 0);
    assert(!screen.available && screen.collect_errors == 1);
    assert(f.unavailable_seen && f.count0_seen);
    f.collect_result = 1;

    /* Missing touch callback is reported and touch polling is a no-op. */
    ops.touch_read = NULL;
    f.now = 11000;
    clear_seen();
    (void)jr_usbalertscreen407_refresh(&screen);
    assert(f.touch_missing_seen);
    assert(jr_usbalertscreen407_update(&screen) == 1);
    assert(screen.touch_events == 0);
    ops.touch_read = touch_read_cb;

    /* Snapshot values are normalized before rendering. */
    f.snap.ports[0].state = 99;
    f.snap.alert_count = JR_USBALERTSCREEN407_MAX_ALERTS + 3;
    f.snap.alerts[0].kind = 9;
    f.snap.alerts[0].repeat = 0;
    f.snap.alerts[0].port = 7;
    f.now = 12000;
    assert(jr_usbalertscreen407_refresh(&screen) == 1);
    assert(screen.snapshot.ports[0].state == 0 &&
           screen.snapshot.alert_count ==
               JR_USBALERTSCREEN407_MAX_ALERTS &&
           screen.snapshot.alerts[0].kind ==
               JR_USBALERTSCREEN407_KIND_PORT &&
           screen.snapshot.alerts[0].repeat == 1 &&
           screen.snapshot.alerts[0].port == 0);
}

static void test_refresh_touch_and_timeout(void)
{
    reset_fake();
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    fill_active_snapshot();
    f.now = 1000;
    assert(jr_usbalertscreen407_open(&screen) == 1);
    assert(screen.refreshes == 1);
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    assert(rx > 0 && ry > 0);

    /* A tap inside REFRESH re-collects the snapshot exactly once. */
    f.snap.ports[1].state = 1;
    f.snap.active_alerts = 0;
    f.collect_calls = 0;
    f.now = 2000;
    f.touch_available = 1;
    f.touch_x = (uint16_t)rx;
    f.touch_y = (uint16_t)ry;
    f.touch_pressed = 1;
    assert(jr_usbalertscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_pressed = 0;
    f.touch_x = 4;
    f.touch_y = 4;
    assert(jr_usbalertscreen407_update(&screen) == 1);
    assert(screen.refreshes == 2 && f.collect_calls == 1);
    assert(screen.touch_events == 2 && screen.touch_errors == 0);
    assert(screen.snapshot.ports[1].state == 1 &&
           screen.snapshot.active_alerts == 0);

    /* A tap elsewhere does not re-read. */
    f.touch_available = 1;
    f.touch_x = 4;
    f.touch_y = 4;
    f.touch_pressed = 1;
    f.now = 3000;
    assert(jr_usbalertscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_pressed = 0;
    assert(jr_usbalertscreen407_update(&screen) == 1);
    assert(screen.refreshes == 2);

    /* Touch read errors surface as -1 without closing the screen. */
    f.touch_available = 1;
    f.touch_fail = 1;
    assert(jr_usbalertscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1 && jr_usbalertscreen407_running(&screen));
    f.touch_fail = 0;

    /* Timeout closes the screen once the configured window elapses. */
    screen.opened_ms = 1000;
    f.now = 1000 + screen.timeout_ms - 1;
    assert(jr_usbalertscreen407_update(&screen) == 1);
    f.now = 1000 + screen.timeout_ms;
    assert(jr_usbalertscreen407_update(&screen) == 0);
    assert(!jr_usbalertscreen407_running(&screen) &&
           screen.timeouts == 1);
    assert(jr_usbalertscreen407_update(&screen) == 0);

    /* Reopen and close through the API. */
    assert(jr_usbalertscreen407_open(&screen) == 1);
    assert(jr_usbalertscreen407_close(&screen) == 1);
    assert(jr_usbalertscreen407_close(&screen) == 0);
    assert(!jr_usbalertscreen407_running(&screen));
    assert(jr_usbalertscreen407_close(NULL) == 0);
    assert(jr_usbalertscreen407_update(NULL) == -1);

    /* Without a clock the timeout is not enforced. */
    reset_fake();
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    ops.time_ms = NULL;
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    fill_active_snapshot();
    assert(jr_usbalertscreen407_open(&screen) == 1);
    for (unsigned i = 0; i < 4; i++)
        assert(jr_usbalertscreen407_update(&screen) == 1);
    assert(!screen.have_time && screen.timeouts == 0);

    /* Explicit timeout option is used when given. */
    ops.time_ms = time_cb;
    ops.timeout_ms = 2500;
    assert(jr_usbalertscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 2500);
}

int main(void)
{
    test_init_validation();
    test_render_active_alerts();
    test_refresh_touch_and_timeout();
    puts("PASS usbalertscreen407: alert summary, both port cards, recent "
         "alerts, REFRESH, timeout, OEM exit and missing-callback messages");
    return 0;
}
