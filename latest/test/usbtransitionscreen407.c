#include "../usb/usbtransitionscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    struct jr_usbtransitionscreen407_snapshot snap;
    int read_result, read_calls;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    unsigned green_circles, red_circles, yellow_circles;
    int header_seen, exit_seen, prev_seen, filter_seen, next_seen;
    int filter_all_seen, filter_dash_seen, filter_front_seen;
    int showing8_seen, showing4_seen, showing0_seen;
    int page1of2_seen, page2of2_seen, page1of1_seen;
    int row_9_seen, row_8_seen, row_7_seen, row_6_seen, row_5_seen;
    int row_4_seen, row_2_seen, row_1_seen;
    int time_8000_seen, time_2000_seen, time_1000_seen;
    int log_unavailable_seen, log_corrupt_seen, no_events_seen;
    int no_transitions_seen, log_missing_seen, touch_missing_seen;
    int export_result, export_calls;
    int export_label_seen, report_saved_seen, export_failed_seen;
    int unconfigured_seen;
    int ports_clear_result, ports_clear_calls;
    int clear_label_seen, confirm_seen, clear_failed_seen;
    int stat_dash_seen, stat_front_seen;
    int stat_unavail_seen, stat_zero_seen, stat_notime_seen;
    int stat_unavail_front_seen, stat_zero_front_seen;
};

static struct fake f;
static struct jr_usbtransitionscreen407 screen;
static struct jr_usbtransitionscreen407_ops ops;

static void clear_seen(void)
{
    f.header_seen = f.exit_seen = f.prev_seen = f.filter_seen = 0;
    f.next_seen = f.filter_all_seen = f.filter_dash_seen = 0;
    f.filter_front_seen = f.showing8_seen = f.showing4_seen = 0;
    f.showing0_seen = f.page1of2_seen = f.page2of2_seen = 0;
    f.page1of1_seen = f.row_9_seen = f.row_8_seen = f.row_7_seen = 0;
    f.row_6_seen = f.row_5_seen = f.row_4_seen = f.row_2_seen = 0;
    f.row_1_seen = f.time_8000_seen = f.time_2000_seen = 0;
    f.time_1000_seen = f.log_unavailable_seen = f.log_corrupt_seen = 0;
    f.no_events_seen = f.no_transitions_seen = f.log_missing_seen = 0;
    f.touch_missing_seen = 0;
    f.export_label_seen = f.report_saved_seen = f.export_failed_seen = 0;
    f.unconfigured_seen = 0;
    f.clear_label_seen = f.confirm_seen = f.clear_failed_seen = 0;
    f.stat_dash_seen = f.stat_front_seen = 0;
    f.stat_unavail_seen = f.stat_zero_seen = f.stat_notime_seen = 0;
    f.stat_unavail_front_seen = f.stat_zero_front_seen = 0;
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_USBTRANSITIONSCREEN407_BG);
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
    if (color == JR_USBTRANSITIONSCREEN407_GREEN) f.green_circles++;
    else if (color == JR_USBTRANSITIONSCREEN407_RED) f.red_circles++;
    else if (color == JR_USBTRANSITIONSCREEN407_YELLOW) f.yellow_circles++;
    f.circle_calls++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "USB Port Transitions")) f.header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "PREV")) f.prev_seen = 1;
    if (!strcmp(text, "FILTER")) f.filter_seen = 1;
    if (!strcmp(text, "NEXT")) f.next_seen = 1;
    if (!strcmp(text, "FILTER: ALL")) f.filter_all_seen = 1;
    if (!strcmp(text, "FILTER: DASHBOARD")) f.filter_dash_seen = 1;
    if (!strcmp(text, "FILTER: FRONT")) f.filter_front_seen = 1;
    if (!strcmp(text, "SHOWING: 8")) f.showing8_seen = 1;
    if (!strcmp(text, "SHOWING: 4")) f.showing4_seen = 1;
    if (!strcmp(text, "SHOWING: 0")) f.showing0_seen = 1;
    if (!strcmp(text, "PAGE 1/2")) f.page1of2_seen = 1;
    if (!strcmp(text, "PAGE 2/2")) f.page2of2_seen = 1;
    if (!strcmp(text, "PAGE 1/1")) f.page1of1_seen = 1;
    if (!strcmp(text, "#9 FRONT route error x3")) f.row_9_seen = 1;
    if (!strcmp(text, "#8 DASHBOARD ok x1")) f.row_8_seen = 1;
    if (!strcmp(text, "#7 FRONT pending x1")) f.row_7_seen = 1;
    if (!strcmp(text, "#6 DASHBOARD io error x1")) f.row_6_seen = 1;
    if (!strcmp(text, "#5 FRONT unavailable x1")) f.row_5_seen = 1;
    if (!strcmp(text, "#4 DASHBOARD ok x1")) f.row_4_seen = 1;
    if (!strcmp(text, "#2 DASHBOARD route error x2")) f.row_2_seen = 1;
    if (!strcmp(text, "#1 FRONT ok x1")) f.row_1_seen = 1;
    if (!strcmp(text, "T=8000ms C=3")) f.time_8000_seen = 1;
    if (!strcmp(text, "T=2000ms C=3")) f.time_2000_seen = 1;
    if (!strcmp(text, "T=1000ms C=1")) f.time_1000_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.log_unavailable_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.log_corrupt_seen = 1;
    if (!strcmp(text, "NO EVENTS LOGGED")) f.no_events_seen = 1;
    if (!strcmp(text, "NO PORT TRANSITIONS")) f.no_transitions_seen = 1;
    if (!strcmp(text, "LOG CALLBACK MISSING")) f.log_missing_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING")) f.touch_missing_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.unconfigured_seen = 1;
    if (!strcmp(text, "CLEAR")) f.clear_label_seen = 1;
    if (!strcmp(text, "CONFIRM")) f.confirm_seen = 1;
    if (!strcmp(text, "CLEAR FAILED")) f.clear_failed_seen = 1;
    if (!strcmp(text, "DASHBOARD: 4 EV, 2 ERR, LAST 7000ms"))
        f.stat_dash_seen = 1;
    if (!strcmp(text, "FRONT: 4 EV, 1 ERR, LAST 8000ms"))
        f.stat_front_seen = 1;
    if (!strcmp(text, "DASHBOARD: -- EV, -- ERR, LAST --"))
        f.stat_unavail_seen = 1;
    if (!strcmp(text, "DASHBOARD: 0 EV, 0 ERR, LAST --"))
        f.stat_zero_seen = 1;
    if (!strcmp(text, "FRONT: 0 EV, 0 ERR, LAST --"))
        f.stat_zero_front_seen = 1;
    if (!strcmp(text, "FRONT: -- EV, -- ERR, LAST --"))
        f.stat_unavail_front_seen = 1;
    if (!strcmp(text, "DASHBOARD: 4 EV, 2 ERR, LAST --"))
        f.stat_notime_seen = 1;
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
    return f.now;
}

static int read_cb(void *ctx, struct jr_usbtransitionscreen407_snapshot *out)
{
    assert(ctx == &f && out);
    f.read_calls++;
    if (f.read_result == 0) return 0;
    *out = f.snap;
    return 1;
}

static int export_cb(void *ctx)
{
    assert(ctx == &f);
    f.export_calls++;
    return f.export_result;
}

static int clear_ports_cb(void *ctx)
{
    assert(ctx == &f);
    f.ports_clear_calls++;
    if (!f.ports_clear_result) return 0;
    unsigned kept = 0;
    for (unsigned i = 0; i < f.snap.count &&
         i < JR_USBTRANSITIONSCREEN407_MAX_RECORDS; i++) {
        unsigned type = f.snap.records[i].type;
        if (type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT ||
            type == JR_EVENTLOG407_EVENT_FRONT_PORT)
            continue;
        f.snap.records[kept++] = f.snap.records[i];
    }
    f.snap.count = kept;
    return 1;
}

static void set_record(unsigned index, uint32_t sequence, unsigned type,
                       int code, uint32_t timestamp, unsigned repeat)
{
    struct jr_eventlog407_record *r = &f.snap.records[index];
    memset(r, 0, sizeof *r);
    r->sequence = sequence;
    r->type = type;
    r->code = code;
    r->timestamp = timestamp;
    r->flags = JR_EVENTLOG407_FLAG_TIME;
    r->repeat = repeat;
}

static void fill_snapshot(void)
{
    memset(&f.snap, 0, sizeof f.snap);
    f.snap.available = 1;
    f.snap.corrupt = 0;
    f.snap.count = 9;
    set_record(0, 1, JR_EVENTLOG407_EVENT_FRONT_PORT,
               JR_EVENTLOG407_DASHBOARD_HEALTHY, 1000, 1);
    set_record(1, 2, JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR, 2000, 2);
    set_record(2, 3, JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0, 2500, 1);
    set_record(3, 4, JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
               JR_EVENTLOG407_DASHBOARD_HEALTHY, 3000, 1);
    set_record(4, 5, JR_EVENTLOG407_EVENT_FRONT_PORT,
               JR_EVENTLOG407_DASHBOARD_UNAVAILABLE, 4000, 1);
    set_record(5, 6, JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
               JR_EVENTLOG407_DASHBOARD_IO_ERROR, 5000, 1);
    set_record(6, 7, JR_EVENTLOG407_EVENT_FRONT_PORT,
               JR_EVENTLOG407_DASHBOARD_PENDING, 6000, 1);
    set_record(7, 8, JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
               JR_EVENTLOG407_DASHBOARD_HEALTHY, 7000, 1);
    set_record(8, 9, JR_EVENTLOG407_EVENT_FRONT_PORT,
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR, 8000, 3);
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
    ops.read_log = read_cb;
    ops.export_report = export_cb;
    ops.clear_ports = clear_ports_cb;
    ops.timeout_ms = 5000;
    f.now = 1000;
    f.read_result = 1;
    f.export_result = 1;
    f.ports_clear_result = 1;
    fill_snapshot();
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_usbtransitionscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_usbtransitionscreen407_update(&screen) == 1);
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_usbtransitionscreen407_init(NULL, &ops) < 0);
    assert(jr_usbtransitionscreen407_init(&screen, NULL) < 0);
    struct jr_usbtransitionscreen407_ops bad = ops;
    bad.clear = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.fill_rect = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_line = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_circle = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_text = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.present = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.height = 4097;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) < 0);
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(screen.active && screen.timeout_ms == 5000 &&
           !jr_usbtransitionscreen407_running(&screen));
    assert(jr_usbtransitionscreen407_open(NULL) == 0);
    assert(jr_usbtransitionscreen407_close(NULL) == 0);
    assert(jr_usbtransitionscreen407_update(NULL) == -1);
    assert(!jr_usbtransitionscreen407_running(NULL));

    reset_fake();
    ops.timeout_ms = 0;
    ops.touch_read = NULL;
    ops.read_log = NULL;
    bad = ops;
    assert(jr_usbtransitionscreen407_init(&screen, &bad) == 0);
    assert(screen.timeout_ms ==
           JR_USBTRANSITIONSCREEN407_DEFAULT_TIMEOUT_MS);
}

static void test_render_paging_filter(void)
{
    reset_fake();
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(jr_usbtransitionscreen407_running(&screen));
    assert(f.read_calls == 1 && screen.count == 9 &&
           screen.shown_count == 8 && screen.page_count == 2 &&
           screen.page == 0 && screen.available && !screen.corrupt);
    assert(f.header_seen && f.exit_seen && f.prev_seen && f.filter_seen &&
           f.next_seen && f.filter_all_seen && f.showing8_seen &&
           f.page1of2_seen);
    assert(f.row_9_seen && f.row_8_seen && f.row_7_seen && f.row_6_seen &&
           f.row_5_seen && f.time_8000_seen);
    assert(!f.row_4_seen && !f.row_2_seen && !f.row_1_seen);
    assert(f.red_circles == 2 && f.green_circles == 1 &&
           f.yellow_circles == 2);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].errors == 2 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].have_time &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].last_ms ==
               7000);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].errors == 1 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].have_time &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].last_ms ==
               8000);
    assert(f.stat_dash_seen && f.stat_front_seen);

    int px = screen.prev_x + screen.prev_w / 2;
    int py = screen.prev_y + screen.prev_h / 2;
    int nx = screen.next_x + screen.next_w / 2;
    int ny = screen.next_y + screen.next_h / 2;
    int fx = screen.filter_x + screen.filter_w / 2;
    int fy = screen.filter_y + screen.filter_h / 2;
    assert(px > 0 && py > 0 && nx > px && fx > px && fy > 0);

    /* PREV on the first page keeps the page unchanged. */
    tap(px, py);
    assert(screen.page == 0 && screen.page_changes == 0);

    /* NEXT shows the oldest remaining port rows, then stops at the end. */
    clear_seen();
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == 1);
    assert(f.page2of2_seen && f.row_4_seen && f.row_2_seen &&
           f.time_2000_seen && f.row_1_seen && f.time_1000_seen);
    assert(!f.row_9_seen);
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == 1);
    tap(px, py);
    assert(screen.page == 0 && screen.page_changes == 2);

    /* FILTER cycles ALL -> DASHBOARD -> FRONT -> ALL and resets paging. */
    clear_seen();
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD);
    assert(screen.shown_count == 4 && screen.page_count == 1 &&
           screen.page == 0 && screen.filter_changes == 1);
    assert(f.filter_dash_seen && f.showing4_seen && f.page1of1_seen &&
           f.row_8_seen && f.row_6_seen && f.row_2_seen);
    assert(!f.row_9_seen && !f.row_1_seen);
    assert(f.stat_dash_seen && f.stat_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].errors == 2 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].errors == 1);
    clear_seen();
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_FRONT);
    assert(screen.shown_count == 4 && screen.page_count == 1 &&
           screen.filter_changes == 2);
    assert(f.filter_front_seen && f.showing4_seen && f.row_9_seen &&
           f.row_7_seen && f.row_5_seen && f.row_1_seen);
    assert(!f.row_8_seen);
    assert(f.stat_dash_seen && f.stat_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].last_ms ==
               8000);
    clear_seen();
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_ALL);
    assert(screen.shown_count == 8 && screen.page_count == 2 &&
           screen.page == 0 && screen.filter_changes == 3);
    assert(f.filter_all_seen && f.showing8_seen && f.page1of2_seen);
    assert(f.stat_dash_seen && f.stat_front_seen);

    /* Tapping elsewhere does nothing. */
    unsigned pages = screen.page_changes;
    unsigned filters = screen.filter_changes;
    tap(320, 200);
    assert(screen.page_changes == pages && screen.filter_changes == filters);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);
    assert(jr_usbtransitionscreen407_close(&screen) == 0);
    assert(jr_usbtransitionscreen407_update(&screen) == 0);
}

static void test_missing_and_timeout(void)
{
    /* Missing read_log callback shows the clear message. */
    reset_fake();
    ops.read_log = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.log_missing_seen && !screen.available &&
           screen.shown_count == 0 && screen.page_count == 1);
    assert(f.stat_unavail_seen && f.stat_unavail_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 0 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].errors == 0 &&
           !screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].have_time);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Failed read and unavailable snapshot show LOG UNAVAILABLE. */
    reset_fake();
    f.read_result = 0;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.log_unavailable_seen && !screen.available &&
           screen.snapshot_errors == 1);
    assert(f.stat_unavail_seen && f.stat_unavail_front_seen);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    reset_fake();
    f.snap.available = 0;
    f.snap.count = 0;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.log_unavailable_seen && !screen.available &&
           screen.snapshot_errors == 0);
    assert(f.stat_unavail_seen && f.stat_unavail_front_seen);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Corrupt/empty/no-port-event logs show distinct messages. */
    reset_fake();
    f.snap.corrupt = 1;
    f.snap.count = 0;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.log_corrupt_seen);
    assert(f.stat_unavail_seen && f.stat_unavail_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 0 &&
           !screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].have_time);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    reset_fake();
    f.snap.count = 0;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.no_events_seen);
    assert(f.stat_zero_seen && f.stat_zero_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 0 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 0);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    reset_fake();
    memset(&f.snap, 0, sizeof f.snap);
    f.snap.available = 1;
    f.snap.count = 2;
    set_record(0, 1, JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0, 1000, 1);
    set_record(1, 2, JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 1, 2000, 1);
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.no_transitions_seen && screen.shown_count == 0);
    assert(f.stat_zero_seen && f.stat_zero_front_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 0 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 0);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Records without clock flags keep safe placeholders for last time. */
    reset_fake();
    for (unsigned i = 0; i < f.snap.count; i++) f.snap.records[i].flags = 0;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.stat_notime_seen);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].errors == 2 &&
           !screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].have_time &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].last_ms == 0);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 4 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].errors == 1 &&
           !screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].have_time &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].last_ms == 0);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Missing touch callback shows the clear message without error. */
    reset_fake();
    ops.touch_read = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.touch_missing_seen);
    assert(jr_usbtransitionscreen407_update(&screen) == 1);
    assert(screen.touch_errors == 0);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Timeout closes the screen; touch error is reported. */
    reset_fake();
    ops.timeout_ms = 100;
    f.now = 500;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    f.now = 599;
    assert(jr_usbtransitionscreen407_update(&screen) == 1);
    f.now = 600;
    assert(jr_usbtransitionscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1 &&
           !jr_usbtransitionscreen407_running(&screen));
    f.touch_fail = 1;
    f.now = 700;
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(jr_usbtransitionscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
}

static void test_export_report_button(void)
{
    reset_fake();
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_READY);
    assert(jr_usbtransitionscreen407_feedback(NULL) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_READY);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.export_label_seen);
    int ex = screen.export_x + screen.export_w / 2;
    int ey = screen.export_y + screen.export_h / 2;
    int fx = screen.filter_x + screen.filter_w / 2;
    int fy = screen.filter_y + screen.filter_h / 2;
    int nx = screen.next_x + screen.next_w / 2;
    int ny = screen.next_y + screen.next_h / 2;
    assert(ex > 0 && ey > 0 && screen.export_w > 0 &&
           screen.export_h > 0 && fx > 0 && fy > 0 && nx > 0 && ny > 0);

    /* Export uses the active filter and leaves paging/filter untouched. */
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           screen.filter_changes == 1 && screen.shown_count == 4 &&
           screen.page_count == 1);
    unsigned read_before = (unsigned)f.read_calls;
    unsigned pages = screen.page_changes;
    unsigned filters = screen.filter_changes;
    f.export_result = 1;
    tap(ex, ey);
    assert(f.export_calls == 1);
    assert(screen.export_attempts == 1 && screen.export_ok == 1 &&
           screen.export_errors == 0 && screen.export_unavailable == 0);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.report_saved_seen);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           screen.page == 0 && screen.page_changes == pages &&
           screen.filter_changes == filters);
    assert((unsigned)f.read_calls == read_before);
    assert(jr_usbtransitionscreen407_running(&screen));

    /* USB file error shows failed feedback; paging and filter still work. */
    f.export_result = 0;
    tap(ex, ey);
    assert(f.export_calls == 2);
    assert(screen.export_attempts == 2 && screen.export_ok == 1 &&
           screen.export_errors == 1);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.export_failed_seen);
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_FRONT &&
           screen.filter_changes == filters + 1);
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_ALL &&
           screen.page_count == 2);
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == pages + 1);
    assert(jr_usbtransitionscreen407_running(&screen));

    /* Missing path/callback result shows the unavailable feedback. */
    f.export_result = -1;
    tap(ex, ey);
    assert(screen.export_attempts == 3 &&
           screen.export_unavailable == 1);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen);
    assert(screen.page == 1 && jr_usbtransitionscreen407_running(&screen));

    /* Timeout still closes after a USB error. */
    f.now = 6000;
    assert(jr_usbtransitionscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1);
    assert(jr_usbtransitionscreen407_close(&screen) == 0);

    /* Opening again clears feedback; missing callback reports unavailable
     * without breaking paging or the displayed rows. */
    reset_fake();
    ops.export_report = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    ex = screen.export_x + screen.export_w / 2;
    ey = screen.export_y + screen.export_h / 2;
    nx = screen.next_x + screen.next_w / 2;
    ny = screen.next_y + screen.next_h / 2;
    f.unconfigured_seen = 0;
    tap(ex, ey);
    assert(screen.export_attempts == 1 && screen.export_unavailable == 1 &&
           screen.export_ok == 0 && screen.export_errors == 0);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.unconfigured_seen && screen.shown_count == 8);
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == 1);
    assert(jr_usbtransitionscreen407_running(&screen));
    assert(jr_usbtransitionscreen407_close(&screen) == 1);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_READY);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);
}

static void test_clear_action(void)
{
    reset_fake();
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    assert(f.clear_label_seen);
    assert(screen.clear_x > screen.export_x &&
           screen.clear_x + screen.clear_w <= (int)screen.width &&
           screen.clear_y >= 0 && screen.clear_w > 0 &&
           screen.clear_h > 0);
    int cx = screen.clear_x + screen.clear_w / 2;
    int cy = screen.clear_y + screen.clear_h / 2;
    int fx = screen.filter_x + screen.filter_w / 2;
    int fy = screen.filter_y + screen.filter_h / 2;
    int nx = screen.next_x + screen.next_w / 2;
    int ny = screen.next_y + screen.next_h / 2;
    assert(cx > 0 && cy > 0 && fx > 0 && fy > 0 && nx > 0 && ny > 0);

    /* First tap arms the confirmation, tapping elsewhere cancels without
     * changing the log or the displayed list. */
    unsigned reads = (unsigned)f.read_calls;
    tap(cx, cy);
    assert(screen.clear_pending && f.ports_clear_calls == 0 &&
           f.confirm_seen && screen.count == 9 &&
           screen.shown_count == 8 && (unsigned)f.read_calls == reads);
    clear_seen();
    tap(320, 200);
    assert(!screen.clear_pending && f.ports_clear_calls == 0 &&
           screen.count == 9 && screen.shown_count == 8 &&
           (unsigned)f.read_calls == reads && f.clear_label_seen);

    /* Confirmed clear removes only dashboard/front port events, reloads the
     * snapshot and shows NO PORT TRANSITIONS. */
    clear_seen();
    tap(cx, cy);
    assert(screen.clear_pending && f.confirm_seen);
    tap(cx, cy);
    assert(!screen.clear_pending && !screen.clear_failed &&
           screen.clear_attempts == 1 && screen.clear_ok == 1 &&
           screen.clear_errors == 0 && f.ports_clear_calls == 1);
    assert((unsigned)f.read_calls == reads + 1);
    assert(f.snap.count == 1 &&
           f.snap.records[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT);
    assert(screen.count == 1 && screen.shown_count == 0 &&
           screen.available && !screen.corrupt);
    assert(screen.stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD].total == 0 &&
           screen.stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT].total == 0);
    assert(f.no_transitions_seen && !f.no_events_seen);
    assert(jr_usbtransitionscreen407_feedback(&screen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_READY);
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           screen.filter_changes == 1 && screen.shown_count == 0);
    assert(jr_usbtransitionscreen407_running(&screen));
    assert(jr_usbtransitionscreen407_close(&screen) == 1);

    /* Clearing a log that held only port events still shows NO PORT
     * TRANSITIONS. */
    reset_fake();
    memset(&f.snap, 0, sizeof f.snap);
    f.snap.available = 1;
    f.snap.count = 2;
    set_record(0, 1, JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
               JR_EVENTLOG407_DASHBOARD_HEALTHY, 1000, 1);
    set_record(1, 2, JR_EVENTLOG407_EVENT_FRONT_PORT,
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR, 2000, 1);
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    cx = screen.clear_x + screen.clear_w / 2;
    cy = screen.clear_y + screen.clear_h / 2;
    clear_seen();
    tap(cx, cy);
    tap(cx, cy);
    assert(screen.clear_ok == 1 && screen.count == 0 &&
           screen.shown_count == 0);
    assert(f.snap.count == 0);
    assert(f.no_transitions_seen && !f.no_events_seen);

    /* Write failure keeps the displayed rows, shows CLEAR FAILED and leaves
     * paging/filter/close working. */
    reset_fake();
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    cx = screen.clear_x + screen.clear_w / 2;
    cy = screen.clear_y + screen.clear_h / 2;
    fx = screen.filter_x + screen.filter_w / 2;
    fy = screen.filter_y + screen.filter_h / 2;
    nx = screen.next_x + screen.next_w / 2;
    ny = screen.next_y + screen.next_h / 2;
    f.ports_clear_result = 0;
    reads = (unsigned)f.read_calls;
    clear_seen();
    tap(cx, cy);
    tap(cx, cy);
    assert(!screen.clear_pending && screen.clear_failed &&
           screen.clear_attempts == 1 && screen.clear_ok == 0 &&
           screen.clear_errors == 1 && f.ports_clear_calls == 1);
    assert(f.clear_failed_seen);
    assert(screen.count == 9 && screen.shown_count == 8 &&
           (unsigned)f.read_calls == reads);
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == 1);
    tap(fx, fy);
    assert(screen.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           screen.filter_changes == 1);
    assert(jr_usbtransitionscreen407_running(&screen));
    f.ports_clear_result = 1;
    tap(cx, cy);
    assert(screen.clear_pending && !screen.clear_failed);
    tap(cx, cy);
    assert(!screen.clear_pending && !screen.clear_failed &&
           screen.clear_attempts == 2 && screen.clear_ok == 1 &&
           screen.clear_errors == 1);
    assert(screen.shown_count == 0 && f.no_transitions_seen);
    assert(jr_usbtransitionscreen407_running(&screen));

    /* Missing clear callback fails safely without breaking paging or close. */
    reset_fake();
    ops.clear_ports = NULL;
    assert(jr_usbtransitionscreen407_init(&screen, &ops) == 0);
    assert(jr_usbtransitionscreen407_open(&screen) == 1);
    cx = screen.clear_x + screen.clear_w / 2;
    cy = screen.clear_y + screen.clear_h / 2;
    nx = screen.next_x + screen.next_w / 2;
    ny = screen.next_y + screen.next_h / 2;
    clear_seen();
    tap(cx, cy);
    tap(cx, cy);
    assert(screen.clear_failed && screen.clear_errors == 1 &&
           screen.clear_ok == 0 && screen.count == 9 &&
           screen.shown_count == 8);
    assert(f.clear_failed_seen);
    unsigned pages = screen.page_changes;
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == pages + 1);
    assert(jr_usbtransitionscreen407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_render_paging_filter();
    test_missing_and_timeout();
    test_export_report_button();
    test_clear_action();
    puts("PASS usbtransitionscreen407: port transition list, per-port stats, "
         "paging, ALL/DASHBOARD/FRONT filter, EXPORT REPORT feedback, CLEAR "
         "confirmation, timeout and missing log/callback messages");
    return 0;
}
