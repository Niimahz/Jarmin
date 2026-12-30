#include "../usb/usbdiagscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    struct jr_usbdiag407_port src[JR_USBDIAGSCREEN407_PORTS];
    int collect_fail;
    unsigned collect_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    int header_seen, exit_seen, refresh_seen;
    int check_time_seen, check_none_seen;
    int dash_seen, front_seen;
    int route_ok_count, route_error_seen, route_pending_seen;
    int route_unavail_count;
    int gen11_seen, gen_none_seen;
    int ready_yes_cfg_seen, ready_no_cfg_seen, ready_none_seen;
    int guard_healthy_seen, guard_failed_seen, guard_retry_seen;
    int guard_unavail_seen;
    int counters_zero_seen, counters_values_seen, counters_none_seen;
    int lasterr_none_seen, lasterr_route_seen, lasterr_pending_seen;
    int lasterr_dash_unavail_seen, lasterr_front_unavail_seen;
    int lasterr_unavail_seen;
    int green_circles, red_circles, yellow_circles;
    int export_calls, export_result;
    int export_label_seen, report_saved_seen, export_failed_seen;
    int unconfigured_seen;
};

static struct fake f;
static struct jr_usbdiag407 screen;
static struct jr_usbdiag407_ops ops;

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_USBDIAGSCREEN407_BG);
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
    assert(ctx == &f && cx >= 0 && cy >= 0 && radius > 0 && thickness > 0);
    (void)filled;
    f.circle_calls++;
    if (color == JR_USBDIAGSCREEN407_GREEN) f.green_circles++;
    else if (color == JR_USBDIAGSCREEN407_RED) f.red_circles++;
    else if (color == JR_USBDIAGSCREEN407_YELLOW) f.yellow_circles++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "USB Port Diagnostics")) f.header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "REFRESH")) f.refresh_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.unconfigured_seen = 1;
    if (!strcmp(text, "LAST CHECK: T=1000ms") ||
        !strcmp(text, "LAST CHECK: T=2000ms")) f.check_time_seen = 1;
    if (!strcmp(text, "LAST CHECK: --")) f.check_none_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.front_seen = 1;
    if (!strcmp(text, "PORT0: OK")) f.route_ok_count++;
    if (!strcmp(text, "PORT0: ERROR")) f.route_error_seen = 1;
    if (!strcmp(text, "PORT0: PENDING")) f.route_pending_seen = 1;
    if (!strcmp(text, "PORT0: UNAVAILABLE")) f.route_unavail_count++;
    if (!strcmp(text, "GEN: 11")) f.gen11_seen = 1;
    if (!strcmp(text, "GEN: --")) f.gen_none_seen = 1;
    if (!strcmp(text, "READY: YES CFG=0x0440"))
        f.ready_yes_cfg_seen = 1;
    if (!strcmp(text, "READY: NO CFG=0x0040"))
        f.ready_no_cfg_seen = 1;
    if (!strcmp(text, "READY: --")) f.ready_none_seen = 1;
    if (!strcmp(text, "GUARD: HEALTHY")) f.guard_healthy_seen = 1;
    if (!strcmp(text, "GUARD: FAILED")) f.guard_failed_seen = 1;
    if (!strcmp(text, "GUARD: RETRY")) f.guard_retry_seen = 1;
    if (!strcmp(text, "GUARD: UNAVAILABLE")) f.guard_unavail_seen = 1;
    if (!strcmp(text, "COUNTERS: ERR=0 RST=0 FLT=0"))
        f.counters_zero_seen = 1;
    if (!strcmp(text, "COUNTERS: ERR=3 RST=2 FLT=1"))
        f.counters_values_seen = 1;
    if (!strcmp(text, "COUNTERS: --")) f.counters_none_seen = 1;
    if (!strcmp(text, "LAST ERR: none")) f.lasterr_none_seen = 1;
    if (!strcmp(text, "LAST ERR: route error"))
        f.lasterr_route_seen = 1;
    if (!strcmp(text, "LAST ERR: route pending"))
        f.lasterr_pending_seen = 1;
    if (!strcmp(text, "LAST ERR: dashboard unavailable"))
        f.lasterr_dash_unavail_seen = 1;
    if (!strcmp(text, "LAST ERR: front unavailable"))
        f.lasterr_front_unavail_seen = 1;
    if (!strcmp(text, "LAST ERR: unavailable"))
        f.lasterr_unavail_seen = 1;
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

static int collect_cb(void *ctx, struct jr_usbdiag407_snapshot *out)
{
    assert(ctx == &f && out);
    f.collect_calls++;
    if (f.collect_fail) return 0;
    for (unsigned i = 0; i < JR_USBDIAGSCREEN407_PORTS; i++)
        out->ports[i] = f.src[i];
    return 1;
}

static int export_cb(void *ctx)
{
    assert(ctx == &f);
    f.export_calls++;
    return f.export_result;
}

static void set_healthy_port(unsigned slot)
{
    struct jr_usbdiag407_port *p = &f.src[slot];
    memset(p, 0, sizeof *p);
    p->available = 1;
    p->level = JR_USBDIAG407_OK;
    p->route = JR_USBDIAG407_ROUTE_OK;
    p->ready = 1;
    p->have_cfg = 1;
    p->cfg = 0x0440;
    p->slot = slot;
    p->generation = 11;
    p->guard_enabled = 1;
    p->guard_state = JR_USBGUARD407_HEALTHY;
    p->guard_errors = 0;
    p->guard_resets = 0;
    p->guard_faults = 0;
    strcpy(p->guard_name, "HEALTHY");
    strcpy(p->last_error, "none");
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
    ops.timeout_ms = 5000;
    f.now = 1000;
    f.export_result = 1;
    set_healthy_port(0);
    set_healthy_port(1);
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_usbdiag407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_usbdiag407_update(&screen) == 1);
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_usbdiag407_init(NULL, &ops) < 0);
    assert(jr_usbdiag407_init(&screen, NULL) < 0);
    struct jr_usbdiag407_ops bad = ops;
    bad.collect = NULL;
    assert(jr_usbdiag407_init(&screen, &bad) < 0);
    bad = ops;
    bad.touch_read = NULL;
    assert(jr_usbdiag407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_usbdiag407_init(&screen, &bad) < 0);
    bad = ops;
    bad.height = 4097;
    assert(jr_usbdiag407_init(&screen, &bad) < 0);
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 5000 &&
           jr_usbdiag407_running(&screen) == 0);
    assert(jr_usbdiag407_update(&screen) == 0);
    assert(jr_usbdiag407_open(NULL) == 0);
    assert(jr_usbdiag407_close(NULL) == 0);
    assert(jr_usbdiag407_update(NULL) == -1);
    assert(jr_usbdiag407_refresh(NULL) == 0);
    assert(!jr_usbdiag407_running(NULL));
    assert(jr_usbdiag407_feedback(NULL) == JR_USBDIAG407_FEEDBACK_READY);

    reset_fake();
    ops.timeout_ms = 0;
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == JR_USBDIAGSCREEN407_DEFAULT_TIMEOUT_MS);
}

static void test_render_refresh_and_ports(void)
{
    reset_fake();
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_refresh(&screen) == 1);
    assert(f.collect_calls == 1 && screen.refreshes == 1 &&
           screen.renders == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(jr_usbdiag407_running(&screen));
    assert(f.collect_calls == 2 && screen.refreshes == 2);
    assert(screen.renders == 1 && screen.present_errors == 0);
    assert(screen.have_time && screen.last_refresh_ms == 1000);
    assert(screen.ports[0].level == JR_USBDIAG407_OK &&
           screen.ports[1].level == JR_USBDIAG407_OK);
    assert(f.header_seen && f.exit_seen && f.refresh_seen);
    assert(f.dash_seen && f.front_seen);
    assert(f.check_time_seen);
    assert(f.route_ok_count >= 2);
    assert(f.gen11_seen && f.ready_yes_cfg_seen);
    assert(f.guard_healthy_seen && f.counters_zero_seen &&
           f.lasterr_none_seen);
    assert(f.green_circles >= 2 && f.red_circles == 0 &&
           f.yellow_circles == 0);
    assert(f.clear_calls == 1 && f.present_calls == 1);

    /* REFRESH re-reads both ports and shows errors/warnings with colours. */
    f.now = 2000;
    struct jr_usbdiag407_port *p0 = &f.src[0];
    p0->level = JR_USBDIAG407_ERROR;
    p0->route = JR_USBDIAG407_ROUTE_ERROR;
    p0->ready = 0;
    p0->cfg = 0x0040;
    p0->guard_state = JR_USBGUARD407_FAILED;
    p0->guard_errors = 3;
    p0->guard_resets = 2;
    p0->guard_faults = 1;
    strcpy(p0->guard_name, "FAILED");
    strcpy(p0->last_error, "route error");
    struct jr_usbdiag407_port *p1 = &f.src[1];
    p1->level = JR_USBDIAG407_WARN;
    p1->route = JR_USBDIAG407_ROUTE_PENDING;
    p1->ready = 0;
    p1->cfg = 0x0440;
    p1->guard_state = JR_USBGUARD407_RETRY_WAIT;
    p1->guard_errors = 1;
    p1->guard_resets = 0;
    p1->guard_faults = 0;
    strcpy(p1->guard_name, "RETRY");
    strcpy(p1->last_error, "route pending");
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    tap(rx, ry);
    assert(f.collect_calls == 3 && screen.refreshes == 3 &&
           screen.renders == 2);
    assert(screen.last_refresh_ms == 2000 && f.check_time_seen);
    assert(screen.ports[0].level == JR_USBDIAG407_ERROR &&
           screen.ports[0].route == JR_USBDIAG407_ROUTE_ERROR);
    assert(screen.ports[0].guard_errors == 3 &&
           screen.ports[0].guard_resets == 2 &&
           screen.ports[0].guard_faults == 1);
    assert(f.route_error_seen && f.route_pending_seen);
    assert(f.ready_no_cfg_seen);
    assert(f.guard_failed_seen && f.guard_retry_seen);
    assert(f.counters_values_seen);
    assert(f.lasterr_route_seen && f.lasterr_pending_seen);
    assert(f.red_circles >= 1 && f.yellow_circles >= 1);

    /* Unavailable ports keep explicit messages and draw yellow icons. */
    reset_fake();
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        memset(&f.src[slot], 0, sizeof f.src[slot]);
        f.src[slot].slot = slot;
        f.src[slot].level = JR_USBDIAG407_UNKNOWN;
        f.src[slot].route = JR_USBDIAG407_ROUTE_UNKNOWN;
        f.src[slot].guard_state = -1;
        if (slot == 0)
            strcpy(f.src[slot].last_error, "dashboard unavailable");
        else
            strcpy(f.src[slot].last_error, "front unavailable");
    }
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(f.route_unavail_count >= 2);
    assert(f.gen_none_seen && f.ready_none_seen);
    assert(f.guard_unavail_seen && f.counters_none_seen);
    assert(f.lasterr_dash_unavail_seen &&
           f.lasterr_front_unavail_seen);
    assert(f.yellow_circles >= 2 && f.red_circles == 0 &&
           f.green_circles == 0);
    assert(screen.ports[0].available == 0 &&
           screen.ports[1].available == 0);

    /* collect failure keeps the screen usable with unavailable rows. */
    reset_fake();
    f.collect_fail = 1;
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(screen.collect_errors == 1 && screen.refreshes == 0);
    assert(jr_usbdiag407_running(&screen));
    assert(screen.ports[0].level == JR_USBDIAG407_UNKNOWN &&
           screen.ports[0].available == 0);
    assert(!strcmp(screen.ports[0].last_error, "unavailable"));
    assert(!strcmp(screen.ports[0].guard_name, "UNAVAILABLE"));
    assert(f.lasterr_unavail_seen && f.guard_unavail_seen);
    assert(jr_usbdiag407_refresh(&screen) == 0 &&
           screen.collect_errors == 2);
    assert(jr_usbdiag407_close(&screen) == 1);
}

static void test_timeout_and_touch_error(void)
{
    reset_fake();
    ops.time_ms = NULL;
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(!screen.have_time && screen.last_refresh_ms == 0);
    assert(f.check_none_seen);
    f.now = 999999;
    assert(jr_usbdiag407_update(&screen) == 1);
    assert(jr_usbdiag407_running(&screen));
    assert(jr_usbdiag407_close(&screen) == 1);

    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(screen.opened_ms == 100);
    f.now = 199;
    assert(jr_usbdiag407_update(&screen) == 1);
    assert(jr_usbdiag407_running(&screen));
    f.now = 200;
    assert(jr_usbdiag407_update(&screen) == 0);
    assert(screen.timeouts == 1 && !jr_usbdiag407_running(&screen));

    reset_fake();
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    f.touch_fail = 1;
    assert(jr_usbdiag407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
    assert(jr_usbdiag407_close(&screen) == 1);
    assert(jr_usbdiag407_close(&screen) == 0);
}

static void test_export_report_feedback(void)
{
    reset_fake();
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(f.export_label_seen && f.refresh_seen && f.exit_seen);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_READY);
    int ex = screen.export_x + screen.export_w / 2;
    int ey = screen.export_y + screen.export_h / 2;
    int rx = screen.refresh_x + screen.refresh_w / 2;
    int ry = screen.refresh_y + screen.refresh_h / 2;
    unsigned collects = f.collect_calls;
    unsigned refreshes = screen.refreshes;
    tap(ex, ey);
    assert(f.export_calls == 1 && screen.export_attempts == 1 &&
           screen.export_ok == 1 && screen.export_errors == 0);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_OK);
    assert(f.report_saved_seen && screen.renders >= 2);
    assert(f.collect_calls == collects && screen.refreshes == refreshes);
    assert(jr_usbdiag407_running(&screen));

    f.export_result = 0;
    tap(ex, ey);
    assert(f.export_calls == 2 && screen.export_attempts == 2 &&
           screen.export_errors == 1 && screen.export_ok == 1);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_FAILED);
    assert(f.export_failed_seen);
    assert(f.collect_calls == collects && screen.refreshes == refreshes);
    tap(rx, ry);
    assert(f.collect_calls == collects + 1 &&
           screen.refreshes == refreshes + 1);
    assert(jr_usbdiag407_running(&screen));

    f.export_result = -1;
    tap(ex, ey);
    assert(f.export_calls == 3 && screen.export_attempts == 3 &&
           screen.export_unavailable == 1);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen);
    assert(jr_usbdiag407_close(&screen) == 1);
    assert(jr_usbdiag407_open(&screen) == 1);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_READY);
    assert(jr_usbdiag407_close(&screen) == 1);

    reset_fake();
    ops.export_report = NULL;
    assert(jr_usbdiag407_init(&screen, &ops) == 0);
    assert(jr_usbdiag407_open(&screen) == 1);
    ex = screen.export_x + screen.export_w / 2;
    ey = screen.export_y + screen.export_h / 2;
    tap(ex, ey);
    assert(f.export_calls == 0 && screen.export_attempts == 1 &&
           screen.export_unavailable == 1 && screen.export_errors == 0);
    assert(jr_usbdiag407_feedback(&screen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen);
    assert(jr_usbdiag407_running(&screen));
    assert(jr_usbdiag407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_render_refresh_and_ports();
    test_timeout_and_touch_error();
    test_export_report_feedback();
    puts("PASS usbdiagscreen407: USB port cards, read-only rows, colours, "
         "refresh, export feedback, unavailable messages and timeout");
    return 0;
}
