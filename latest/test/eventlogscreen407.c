#include "../usb/eventlogscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int src_available, src_corrupt;
    unsigned src_count;
    struct jr_eventlog407_record src_records[JR_EVENTLOGSCREEN407_MAX_RECORDS];
    int read_fail;
    unsigned read_calls;
    int clear_result;
    unsigned log_clear_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    int key_mask, key_fail;
    unsigned key_calls;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    int header_seen, healthy_seen, corrupt_seen, unavailable_seen;
    int records_seen, page1_seen, page2_seen, exit_seen, prev_seen, next_seen;
    int error_row_seen, warn_row_seen, info_row_seen;
    int time_code_seen, no_time_seen, no_events_seen, corrupt_msg_seen;
    int healthy_color_seen, corrupt_color_seen, unavailable_color_seen;
    int clear_button_seen, confirm_seen, clear_failed_seen;
};

static struct fake f;
static struct jr_eventlogscreen407 screen;
static struct jr_eventlogscreen407_ops ops;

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
static int keys_read_cb(void *ctx);
static int read_log_cb(void *ctx, struct jr_eventlogscreen407_snapshot *out);
static int clear_log_cb(void *ctx);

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
    ops.keys_read = keys_read_cb;
    ops.key_debounce_ms = 30;
    ops.read_log = read_log_cb;
    ops.clear_log = clear_log_cb;
    ops.timeout_ms = 5000;
    f.now = 100;
    f.src_available = 1;
    f.clear_result = 1;
}

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f && color == JR_EVENTLOGSCREEN407_BG);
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
    f.text_calls++;
    if (!strcmp(text, "Event Log")) f.header_seen = 1;
    if (!strcmp(text, "HEALTHY")) {
        f.healthy_seen = 1;
        if (color == JR_EVENTLOGSCREEN407_GREEN) f.healthy_color_seen = 1;
    }
    if (!strcmp(text, "CORRUPT")) {
        f.corrupt_seen = 1;
        if (color == JR_EVENTLOGSCREEN407_RED) f.corrupt_color_seen = 1;
    }
    if (!strcmp(text, "UNAVAILABLE")) {
        f.unavailable_seen = 1;
        if (color == JR_EVENTLOGSCREEN407_YELLOW)
            f.unavailable_color_seen = 1;
    }
    if (!strcmp(text, "RECORDS: 14")) f.records_seen = 1;
    if (!strcmp(text, "PAGE 1/3")) f.page1_seen = 1;
    if (!strcmp(text, "PAGE 2/3")) f.page2_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "PREV")) f.prev_seen = 1;
    if (!strcmp(text, "NEXT")) f.next_seen = 1;
    if (!strcmp(text, "#14 PND ERROR x2") &&
        color == JR_EVENTLOGSCREEN407_RED)
        f.error_row_seen = 1;
    if (!strcmp(text, "#13 ROUTE CHANGE x1") &&
        color == JR_EVENTLOGSCREEN407_YELLOW)
        f.warn_row_seen = 1;
    if (!strcmp(text, "#12 IPHONE CONNECT x1") &&
        color == JR_EVENTLOGSCREEN407_GREEN)
        f.info_row_seen = 1;
    if (!strcmp(text, "T=1400ms C=-5")) f.time_code_seen = 1;
    if (!strcmp(text, "T=-- C=0")) f.no_time_seen = 1;
    if (!strcmp(text, "NO EVENTS LOGGED")) f.no_events_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.corrupt_msg_seen = 1;
    if (!strcmp(text, "CLEAR")) f.clear_button_seen = 1;
    if (!strcmp(text, "CONFIRM")) f.confirm_seen = 1;
    if (!strcmp(text, "CLEAR FAILED")) f.clear_failed_seen = 1;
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

static int keys_read_cb(void *ctx)
{
    assert(ctx == &f);
    f.key_calls++;
    if (f.key_fail) return -1;
    return f.key_mask;
}

static int read_log_cb(void *ctx, struct jr_eventlogscreen407_snapshot *out)
{
    assert(ctx == &f && out);
    f.read_calls++;
    if (f.read_fail) return 0;
    out->available = f.src_available;
    out->corrupt = f.src_corrupt;
    unsigned count = f.src_count;
    if (count > JR_EVENTLOGSCREEN407_MAX_RECORDS)
        count = JR_EVENTLOGSCREEN407_MAX_RECORDS;
    out->count = count;
    for (unsigned i = 0; i < count; i++)
        out->records[i] = f.src_records[i];
    return 1;
}

static int clear_log_cb(void *ctx)
{
    assert(ctx == &f);
    f.log_clear_calls++;
    if (!f.clear_result) return 0;
    f.src_count = 0;
    f.src_corrupt = 0;
    f.src_available = 1;
    return 1;
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_eventlogscreen407_update(&screen) == 1);
}

static void fill_fixture_records(void)
{
    f.src_count = 14;
    for (unsigned i = 0; i < f.src_count; i++) {
        struct jr_eventlog407_record *r = &f.src_records[i];
        r->sequence = i + 1;
        r->timestamp = 1000 + i * 100;
        r->code = 0;
        r->type = JR_EVENTLOG407_EVENT_IPHONE_CONNECT;
        r->flags = JR_EVENTLOG407_FLAG_TIME;
        r->repeat = 1;
    }
    f.src_records[11].type = JR_EVENTLOG407_EVENT_IPHONE_CONNECT;
    f.src_records[11].timestamp = 1200;
    f.src_records[12].type = JR_EVENTLOG407_EVENT_ROUTE_CHANGE;
    f.src_records[12].code = 2;
    f.src_records[13].type = JR_EVENTLOG407_EVENT_PND_ERROR;
    f.src_records[13].code = -5;
    f.src_records[13].timestamp = 1400;
    f.src_records[13].repeat = 2;
    f.src_records[0].flags = 0;
    f.src_records[0].timestamp = 0;
    f.src_records[0].code = 0;
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_eventlogscreen407_init(NULL, &ops) < 0);
    assert(jr_eventlogscreen407_init(&screen, NULL) < 0);
    struct jr_eventlogscreen407_ops bad = ops;
    bad.read_log = NULL;
    assert(jr_eventlogscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.touch_read = NULL;
    assert(jr_eventlogscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.clear_log = NULL;
    assert(jr_eventlogscreen407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_eventlogscreen407_init(&screen, &bad) < 0);
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == 5000 && screen.key_debounce_ms == 30 &&
           jr_eventlogscreen407_running(&screen) == 0);
    assert(jr_eventlogscreen407_update(&screen) == 0);
    assert(jr_eventlogscreen407_open(NULL) == 0);
    assert(jr_eventlogscreen407_close(NULL) == 0);
    assert(jr_eventlogscreen407_update(NULL) == -1);
    assert(!jr_eventlogscreen407_running(NULL));

    reset_fake();
    ops.timeout_ms = 0;
    ops.key_debounce_ms = 0;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == JR_EVENTLOGSCREEN407_DEFAULT_TIMEOUT_MS);
    assert(screen.key_debounce_ms == 20);
}

static void test_render_rows_and_paging(void)
{
    reset_fake();
    fill_fixture_records();
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(jr_eventlogscreen407_running(&screen));
    assert(screen.available && !screen.corrupt && screen.count == 14);
    assert(screen.page == 0 && screen.page_count == 3);
    assert(f.read_calls == 1 && screen.snapshot_errors == 0);
    assert(f.header_seen && f.healthy_seen && f.healthy_color_seen &&
           f.records_seen && f.page1_seen && f.exit_seen &&
           f.prev_seen && f.next_seen);
    assert(f.error_row_seen && f.warn_row_seen && f.info_row_seen);
    assert(f.time_code_seen);
    assert(f.fill_calls >= 10 && f.circle_calls == 6 &&
           f.present_calls == 1 && f.clear_calls == 1);
    assert(screen.present_errors == 0);

    int nx = screen.next_x + screen.next_w / 2;
    int ny = screen.next_y + screen.next_h / 2;
    int px = screen.prev_x + screen.prev_w / 2;
    int py = screen.prev_y + screen.prev_h / 2;
    tap(nx, ny);
    assert(screen.page == 1 && screen.page_changes == 1 &&
           f.page2_seen);
    tap(nx, ny);
    assert(screen.page == 2 && screen.page_changes == 2);
    tap(nx, ny);
    assert(screen.page == 2 && screen.page_changes == 2);
    tap(px, py);
    assert(screen.page == 1 && screen.page_changes == 3);
    tap(px, py);
    tap(px, py);
    assert(screen.page == 0 && screen.page_changes == 4);

    /* Touch outside the buttons does not change pages. */
    tap((int)screen.width / 2, screen.next_y + 2);
    assert(screen.page == 0 && screen.page_changes == 4);

    /* Physical page keys are debounced and change pages without repeats. */
    f.now = 1000;
    f.key_mask = JR_EVENTLOGSCREEN407_KEY_NEXT;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1029;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(screen.page == 0);
    f.now = 1030;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(screen.page == 1 && screen.key_events == 1 &&
           screen.page_changes == 5);
    f.now = 1100;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(screen.page == 1 && screen.key_events == 1);
    f.key_mask = 0;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1200;
    f.key_mask = JR_EVENTLOGSCREEN407_KEY_PREV;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1230;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(screen.page == 0 && screen.key_events == 2 &&
           screen.page_changes == 6);

    /* A short bounce before the debounce window does not page. */
    f.key_mask = 0;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1300;
    f.key_mask = JR_EVENTLOGSCREEN407_KEY_NEXT;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1310;
    f.key_mask = 0;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    f.now = 1330;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(screen.page == 0 && screen.key_events == 2);
    f.key_fail = 1;
    assert(jr_eventlogscreen407_update(&screen) == -1);
    assert(screen.key_errors == 1);
    f.key_fail = 0;
    f.touch_fail = 1;
    assert(jr_eventlogscreen407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
    assert(jr_eventlogscreen407_close(&screen) == 1);
    assert(!jr_eventlogscreen407_running(&screen));
    assert(jr_eventlogscreen407_close(&screen) == 0);
}

static void tap_clear(void)
{
    int x = screen.clear_x + screen.clear_w / 2;
    int y = screen.clear_y + screen.clear_h / 2;
    tap(x, y);
}

static void test_clear_action(void)
{
    reset_fake();
    fill_fixture_records();
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(f.clear_button_seen);
    assert(screen.clear_x > screen.prev_x &&
           screen.clear_x + screen.clear_w <= screen.next_x);

    tap_clear();
    assert(screen.clear_pending && f.log_clear_calls == 0 &&
           screen.count == 14);
    assert(f.confirm_seen);
    tap((int)screen.width / 2, (int)screen.height / 2);
    assert(!screen.clear_pending && f.log_clear_calls == 0 &&
           screen.count == 14 && screen.page_count == 3);

    tap_clear();
    assert(screen.clear_pending);
    tap_clear();
    assert(f.log_clear_calls == 1 && screen.clear_attempts == 1 &&
           screen.clear_ok == 1 && screen.clear_errors == 0 &&
           !screen.clear_pending && !screen.clear_failed);
    assert(screen.count == 0 && screen.available && !screen.corrupt &&
           screen.page_count == 1 && screen.page == 0);
    assert(f.no_events_seen && f.read_calls == 2);
    assert(jr_eventlogscreen407_close(&screen) == 1);

    reset_fake();
    fill_fixture_records();
    f.clear_result = 0;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    tap_clear();
    assert(screen.clear_pending);
    tap_clear();
    assert(f.log_clear_calls == 1 && screen.clear_attempts == 1 &&
           screen.clear_ok == 0 && screen.clear_errors == 1 &&
           screen.clear_failed && !screen.clear_pending);
    assert(screen.count == 14 && screen.page_count == 3 &&
           f.clear_failed_seen);
    f.clear_result = 1;
    tap_clear();
    assert(screen.clear_pending && !screen.clear_failed);
    tap_clear();
    assert(screen.clear_attempts == 2 && screen.clear_ok == 1 &&
           screen.clear_errors == 1 && !screen.clear_failed &&
           screen.count == 0 && f.no_events_seen);
}

static void test_messages_and_status(void)
{
    /* Empty but healthy log. */
    reset_fake();
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(f.no_events_seen && f.healthy_seen && f.healthy_color_seen);
    assert(screen.count == 0 && screen.page_count == 1 &&
           screen.page == 0 && screen.available && !screen.corrupt);
    assert(jr_eventlogscreen407_close(&screen) == 1);

    /* Corrupt log without records. */
    reset_fake();
    f.src_corrupt = 1;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(f.corrupt_seen && f.corrupt_color_seen && f.corrupt_msg_seen);
    assert(screen.corrupt && screen.available);
    assert(jr_eventlogscreen407_close(&screen) == 1);

    /* Unconfigured/unavailable log. */
    reset_fake();
    f.src_available = 0;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(f.unavailable_seen && f.unavailable_color_seen);
    assert(!screen.available && screen.count == 0 &&
           screen.snapshot_errors == 0);
    assert(jr_eventlogscreen407_close(&screen) == 1);

    /* Failed snapshot callback still shows a clear unavailable message. */
    reset_fake();
    f.read_fail = 1;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(f.unavailable_seen && screen.snapshot_errors == 1);
    assert(!screen.available && jr_eventlogscreen407_close(&screen) == 1);
}

static void test_timeout_and_no_time(void)
{
    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    assert(screen.opened_ms == 100);
    f.now = 199;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(jr_eventlogscreen407_running(&screen));
    f.now = 200;
    assert(jr_eventlogscreen407_update(&screen) == 0);
    assert(screen.timeouts == 1 && !jr_eventlogscreen407_running(&screen));

    reset_fake();
    ops.time_ms = NULL;
    assert(jr_eventlogscreen407_init(&screen, &ops) == 0);
    assert(jr_eventlogscreen407_open(&screen) == 1);
    f.now = 999999;
    assert(jr_eventlogscreen407_update(&screen) == 1);
    assert(jr_eventlogscreen407_running(&screen));
    assert(jr_eventlogscreen407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_render_rows_and_paging();
    test_clear_action();
    test_messages_and_status();
    test_timeout_and_no_time();
    puts("PASS eventlogscreen407: Event Log rendering, severity colours, "
         "paging, empty/corrupt messages, keys and timeout");
    return 0;
}
