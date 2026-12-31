#include "../usb/displaytestscreen407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int touch_available, touch_pressed, touch_fail;
    uint16_t touch_x, touch_y;
    unsigned clear_calls, fill_calls, line_calls, circle_calls, text_calls;
    unsigned present_calls;
    unsigned red_clears, green_clears, blue_clears, white_clears;
    unsigned black_clears;
    int header_seen, last_touch_seen, no_touch_seen, touch_missing_seen;
    int touches_zero_seen, touches_one_seen, touches_two_seen;
    int coord_seen, coord2_seen;
    int next_color_seen, exit_seen;
    int save_label_seen, report_saved_seen, save_failed_seen;
    int unconfigured_seen;
    int save_calls, save_result;
};

static struct fake f;
static struct jr_displaytest407 screen;
static struct jr_displaytest407_ops ops;

static void clear_cb(void *ctx, uint32_t color)
{
    assert(ctx == &f);
    f.clear_calls++;
    if (color == JR_DISPLAYTESTSCREEN407_RED) f.red_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_GREEN) f.green_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_BLUE) f.blue_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_WHITE) f.white_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_BLACK) f.black_clears++;
    else assert(0);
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
    (void)color;
    f.circle_calls++;
}

static void text_cb(void *ctx, int x, int y, const char *text, uint32_t color,
                    int scale)
{
    assert(ctx == &f && text && x >= 0 && y >= 0 && scale >= 1);
    (void)color;
    f.text_calls++;
    if (!strcmp(text, "Display & Touch Test")) f.header_seen = 1;
    if (!strcmp(text, "LAST TOUCH")) f.last_touch_seen = 1;
    if (!strcmp(text, "NO TOUCH YET")) f.no_touch_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING")) f.touch_missing_seen = 1;
    if (!strcmp(text, "TOUCHES: 0")) f.touches_zero_seen = 1;
    if (!strcmp(text, "TOUCHES: 1")) f.touches_one_seen = 1;
    if (!strcmp(text, "TOUCHES: 2")) f.touches_two_seen = 1;
    if (!strcmp(text, "X: 100 Y: 120")) f.coord_seen = 1;
    if (!strcmp(text, "X: 200 Y: 150")) f.coord2_seen = 1;
    if (!strcmp(text, "NEXT COLOR")) f.next_color_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.exit_seen = 1;
    if (!strcmp(text, "SAVE REPORT")) f.save_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.report_saved_seen = 1;
    if (!strcmp(text, "SAVE FAILED")) f.save_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.unconfigured_seen = 1;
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

static int save_report_cb(void *ctx)
{
    assert(ctx == &f);
    f.save_calls++;
    return f.save_result;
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
    ops.save_report = save_report_cb;
    ops.timeout_ms = 5000;
    f.now = 1000;
    f.save_result = 1;
}

static void tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_displaytest407_update(&screen) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_displaytest407_update(&screen) == 1);
}

static void test_init_validation(void)
{
    reset_fake();
    assert(jr_displaytest407_init(NULL, &ops) < 0);
    assert(jr_displaytest407_init(&screen, NULL) < 0);
    struct jr_displaytest407_ops bad = ops;
    bad.clear = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.fill_rect = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_line = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_circle = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.draw_text = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.present = NULL;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.width = 100;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    bad = ops;
    bad.height = 4097;
    assert(jr_displaytest407_init(&screen, &bad) < 0);
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(screen.active && screen.timeout_ms == 5000 &&
           jr_displaytest407_running(&screen) == 0);
    assert(jr_displaytest407_color(&screen) == 0 &&
           jr_displaytest407_touches(&screen) == 0);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_READY);
    assert(jr_displaytest407_feedback(NULL) ==
           JR_DISPLAYTEST407_FEEDBACK_READY);
    uint16_t x = 0, y = 0;
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 0);
    assert(jr_displaytest407_last_touch(&screen, NULL, &y) == 0);
    assert(jr_displaytest407_update(&screen) == 0);
    assert(jr_displaytest407_open(NULL) == 0);
    assert(jr_displaytest407_close(NULL) == 0);
    assert(jr_displaytest407_update(NULL) == -1);
    assert(!jr_displaytest407_running(NULL));
    assert(jr_displaytest407_color(NULL) == 0);
    assert(jr_displaytest407_touches(NULL) == 0);

    reset_fake();
    ops.timeout_ms = 0;
    ops.touch_read = NULL;
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(screen.timeout_ms == JR_DISPLAYTESTSCREEN407_DEFAULT_TIMEOUT_MS);
}

static void test_open_color_cycle_and_touch(void)
{
    reset_fake();
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(jr_displaytest407_running(&screen));
    assert(jr_displaytest407_color(&screen) == 0);
    assert(jr_displaytest407_touches(&screen) == 0);
    assert(f.clear_calls == 1 && f.red_clears == 1);
    assert(f.header_seen && f.last_touch_seen && f.no_touch_seen &&
           f.touches_zero_seen && f.next_color_seen && f.save_label_seen &&
           f.exit_seen);
    assert(f.present_calls == 1 && screen.renders == 1);
    assert(f.circle_calls == 0 && f.line_calls == 0);

    /* Touch in the test area records the position and advances the colour. */
    tap(100, 120);
    assert(jr_displaytest407_color(&screen) == 1);
    assert(jr_displaytest407_touches(&screen) == 1);
    uint16_t x = 0, y = 0;
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 1);
    assert(x == 100 && y == 120);
    assert(f.green_clears == 1 && f.coord_seen && f.touches_one_seen);
    assert(f.circle_calls == 1 && f.line_calls == 2);
    assert(screen.renders == 2);

    tap(200, 150);
    assert(jr_displaytest407_color(&screen) == 2);
    assert(jr_displaytest407_touches(&screen) == 2);
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 1);
    assert(x == 200 && y == 150);
    assert(f.blue_clears == 1 && f.coord2_seen && f.touches_two_seen);
    assert(f.circle_calls == 2 && f.line_calls == 4);

    /* The NEXT COLOR touch button cycles colour too. */
    int bx = screen.next_x + screen.next_w / 2;
    int by = screen.next_y + screen.next_h / 2;
    assert(bx > 0 && by > 0 && screen.next_w > 0 && screen.next_h > 0);
    tap(bx, by);
    assert(jr_displaytest407_color(&screen) == 3);
    assert(jr_displaytest407_touches(&screen) == 3);
    assert(f.white_clears == 1);

    tap(50, 50);
    assert(jr_displaytest407_color(&screen) == 4);
    assert(f.black_clears == 1);
    tap(60, 60);
    assert(jr_displaytest407_color(&screen) == 0);
    assert(jr_displaytest407_touches(&screen) == 5);
    assert(f.red_clears == 2 && screen.color_changes == 5);

    /* A held touch advances once; a further pressed sample is ignored. */
    f.touch_available = 1;
    f.touch_x = 80;
    f.touch_y = 80;
    f.touch_pressed = 1;
    assert(jr_displaytest407_update(&screen) == 1);
    assert(jr_displaytest407_color(&screen) == 1 &&
           jr_displaytest407_touches(&screen) == 6);
    f.touch_available = 1;
    f.touch_pressed = 1;
    assert(jr_displaytest407_update(&screen) == 1);
    assert(jr_displaytest407_color(&screen) == 1 &&
           jr_displaytest407_touches(&screen) == 6);
    f.touch_available = 1;
    f.touch_pressed = 0;
    assert(jr_displaytest407_update(&screen) == 1);

    f.touch_fail = 1;
    assert(jr_displaytest407_update(&screen) == -1);
    assert(screen.touch_errors == 1);
    assert(jr_displaytest407_running(&screen));
    f.touch_fail = 0;

    /* Reopening starts a fresh session with red and no touches. */
    assert(jr_displaytest407_close(&screen) == 1);
    assert(jr_displaytest407_close(&screen) == 0);
    assert(jr_displaytest407_update(&screen) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(jr_displaytest407_color(&screen) == 0);
    assert(jr_displaytest407_touches(&screen) == 0);
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 0);
    assert(f.circle_calls == 6 && f.line_calls == 12);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_READY);
    assert(jr_displaytest407_close(&screen) == 1);
}

static void test_save_report_button(void)
{
    reset_fake();
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(screen.save_w > 0 && screen.save_h > 0);
    assert(screen.next_x + screen.next_w <= screen.save_x);
    tap(100, 120);
    tap(200, 150);
    assert(jr_displaytest407_color(&screen) == 2);
    assert(jr_displaytest407_touches(&screen) == 2);
    uint16_t x = 0, y = 0;
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 1);
    assert(x == 200 && y == 150);
    int sx = screen.save_x + screen.save_w / 2;
    int sy = screen.save_y + screen.save_h / 2;

    /* SAVE REPORT triggers the callback without counting as a test touch or
     * changing the selected colour. */
    f.save_result = 1;
    tap(sx, sy);
    assert(f.save_calls == 1);
    assert(screen.save_attempts == 1 && screen.save_ok == 1 &&
           screen.save_errors == 0 && screen.save_unavailable == 0);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_OK);
    assert(f.report_saved_seen);
    assert(jr_displaytest407_color(&screen) == 2);
    assert(jr_displaytest407_touches(&screen) == 2);
    assert(jr_displaytest407_last_touch(&screen, &x, &y) == 1 &&
           x == 200 && y == 150);

    f.save_result = 0;
    tap(sx, sy);
    assert(f.save_calls == 2);
    assert(screen.save_attempts == 2 && screen.save_errors == 1);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_FAILED);
    assert(f.save_failed_seen);
    assert(jr_displaytest407_color(&screen) == 2);

    f.save_result = -1;
    tap(sx, sy);
    assert(f.save_calls == 3);
    assert(screen.save_attempts == 3 && screen.save_unavailable == 1);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(f.unconfigured_seen);

    /* A USB save failure does not stop colour cycling, closing or reopen. */
    tap(80, 80);
    assert(jr_displaytest407_color(&screen) == 3);
    assert(jr_displaytest407_touches(&screen) == 3);
    assert(jr_displaytest407_running(&screen));
    assert(jr_displaytest407_close(&screen) == 1);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_READY);
    assert(jr_displaytest407_color(&screen) == 0);

    /* Without a save callback the button reports USB not configured. */
    reset_fake();
    ops.save_report = NULL;
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    sx = screen.save_x + screen.save_w / 2;
    sy = screen.save_y + screen.save_h / 2;
    tap(sx, sy);
    assert(screen.save_attempts == 1 && screen.save_unavailable == 1 &&
           screen.save_ok == 0 && screen.save_errors == 0);
    assert(jr_displaytest407_feedback(&screen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(jr_displaytest407_running(&screen));
    assert(jr_displaytest407_close(&screen) == 1);
}

static void test_timeout_and_missing_touch(void)
{
    /* Without a platform clock the timeout is not enforced. */
    reset_fake();
    ops.time_ms = NULL;
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(!screen.have_time && screen.opened_ms == 0);
    f.now = 999999;
    assert(jr_displaytest407_update(&screen) == 1);
    assert(jr_displaytest407_running(&screen));
    assert(jr_displaytest407_close(&screen) == 1);

    reset_fake();
    ops.timeout_ms = 100;
    f.now = 100;
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(screen.opened_ms == 100);
    f.now = 199;
    assert(jr_displaytest407_update(&screen) == 1);
    assert(jr_displaytest407_running(&screen));
    f.now = 200;
    assert(jr_displaytest407_update(&screen) == 0);
    assert(screen.timeouts == 1 && screen.timed_out &&
           !jr_displaytest407_running(&screen));
    assert(jr_displaytest407_close(&screen) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(!screen.timed_out);

    /* Missing touch callback: screen still opens and shows the message. */
    reset_fake();
    ops.touch_read = NULL;
    assert(jr_displaytest407_init(&screen, &ops) == 0);
    assert(jr_displaytest407_open(&screen) == 1);
    assert(f.header_seen && f.touch_missing_seen && f.touches_zero_seen);
    assert(jr_displaytest407_update(&screen) == 1);
    assert(screen.touch_events == 0 && screen.touch_errors == 0 &&
           screen.renders == 1 && jr_displaytest407_color(&screen) == 0);
    assert(jr_displaytest407_running(&screen));
    assert(jr_displaytest407_close(&screen) == 1);
}

int main(void)
{
    test_init_validation();
    test_open_color_cycle_and_touch();
    test_save_report_button();
    test_timeout_and_missing_touch();
    puts("PASS displaytestscreen407: colour cycle, touch marker and count, "
         "NEXT COLOR, SAVE REPORT feedback, timeout, missing touch callback "
         "and OEM exit hint");
    return 0;
}
