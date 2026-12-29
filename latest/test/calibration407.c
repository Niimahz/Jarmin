#include "../usb/calibration407.h"
#include "../usb/settings407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct saved {
    uint16_t x_min, x_max, y_min, y_max;
    int swap_xy, invert_x, invert_y;
};

struct sample {
    uint16_t x, y;
    int pressed;
};

struct fake {
    int clear_calls, fill_calls, circle_calls, line_calls, text_calls;
    int present_calls;
    uint32_t clear_color;
    int orange_fills, gray_fills, green_fills;
    int green_lines, white_lines;
    int header_seen, hint_seen, success_seen;
    int max_radius, min_radius;
    int touch_read_calls, touch_error;
    struct sample samples[32];
    unsigned sample_count, sample_pos;
    int save_calls, save_fail_remaining;
    struct saved saved[4];
};

static struct fake f;
static struct jr_calibration407 cal;
static struct jr_calibration407_ops ops;

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    memset(&cal, 0, sizeof cal);
    memset(&ops, 0, sizeof ops);
    f.max_radius = 0;
    f.min_radius = 1000000;
}

static void clear_screen(void *ctx, uint32_t color)
{
    assert(ctx == &f);
    f.clear_calls++;
    f.clear_color = color;
}

static void fill_rect(void *ctx, int x, int y, int w, int h, uint32_t color)
{
    assert(ctx == &f && w > 0 && h > 0);
    (void)x;
    (void)y;
    f.fill_calls++;
    if (color == JR_CALIBRATION407_ORANGE) f.orange_fills++;
    else if (color == JR_CALIBRATION407_GREEN) f.green_fills++;
    else if (color == JR_CALIBRATION407_GRAY) f.gray_fills++;
}

static void draw_line(void *ctx, int x1, int y1, int x2, int y2, int thickness,
                      uint32_t color)
{
    assert(ctx == &f && thickness > 0);
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    f.line_calls++;
    if (color == JR_CALIBRATION407_GREEN) f.green_lines++;
    else if (color == JR_CALIBRATION407_WHITE) f.white_lines++;
}

static void draw_circle(void *ctx, int cx, int cy, int radius, int thickness,
                        int filled, uint32_t color)
{
    assert(ctx == &f && radius > 0);
    (void)cx;
    (void)cy;
    (void)thickness;
    f.circle_calls++;
    if (filled && color == JR_CALIBRATION407_ORANGE) f.orange_fills++;
    if (radius > f.max_radius) f.max_radius = radius;
    if (radius < f.min_radius) f.min_radius = radius;
}

static void draw_text(void *ctx, int x, int y, const char *text, uint32_t color,
                      int scale)
{
    assert(ctx == &f && text && scale >= 1 && x >= 0 && y >= 0);
    f.text_calls++;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "TOUCH CALIBRATION")) f.header_seen = 1;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "TOUCH EACH TARGET")) f.hint_seen = 1;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "CALIBRATION SAVED")) f.success_seen = 1;
}

static int present(void *ctx)
{
    assert(ctx == &f);
    f.present_calls++;
    return 1;
}

static int touch_read(void *ctx, uint16_t *x, uint16_t *y, int *pressed)
{
    assert(ctx == &f && x && y && pressed);
    f.touch_read_calls++;
    if (f.touch_error) return -1;
    if (f.sample_pos >= f.sample_count) return 0;
    const struct sample *s = &f.samples[f.sample_pos++];
    *x = s->x;
    *y = s->y;
    *pressed = s->pressed;
    return 1;
}

static int save_touch(void *ctx, uint16_t x_min, uint16_t x_max,
                      uint16_t y_min, uint16_t y_max, int swap_xy,
                      int invert_x, int invert_y)
{
    assert(ctx == &f && f.save_calls < 4);
    struct saved *s = &f.saved[f.save_calls];
    s->x_min = x_min;
    s->x_max = x_max;
    s->y_min = y_min;
    s->y_max = y_max;
    s->swap_xy = swap_xy;
    s->invert_x = invert_x;
    s->invert_y = invert_y;
    f.save_calls++;
    if (f.save_fail_remaining > 0) {
        f.save_fail_remaining--;
        return 0;
    }
    return 1;
}

static void fill_ops(void)
{
    ops.ctx = &f;
    ops.width = 320;
    ops.height = 240;
    ops.clear = clear_screen;
    ops.fill_rect = fill_rect;
    ops.draw_line = draw_line;
    ops.draw_circle = draw_circle;
    ops.draw_text = draw_text;
    ops.present = present;
    ops.touch_read = touch_read;
    ops.save_touch = save_touch;
    ops.timeout_ms = 1000;
    ops.success_ms = 300;
}

static void add_sample(uint16_t x, uint16_t y, int pressed)
{
    assert(f.sample_count < 32);
    f.samples[f.sample_count].x = x;
    f.samples[f.sample_count].y = y;
    f.samples[f.sample_count].pressed = pressed;
    f.sample_count++;
}

static void add_point(uint16_t x, uint16_t y)
{
    add_sample(x, y, 1);
    add_sample(x, y, 0);
}

static void defaults_saved(const struct saved *s)
{
    assert(s->x_min == 0 && s->x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           s->y_min == 0 && s->y_max == JR_SETTINGS407_DEFAULT_Y_MAX);
    assert(s->swap_xy == 0 && s->invert_x == 0 && s->invert_y == 0);
}

static void test_init(void)
{
    reset_env();
    fill_ops();
    assert(jr_calibration407_init(NULL, &ops) < 0);
    assert(jr_calibration407_init(&cal, NULL) < 0);
    struct jr_calibration407_ops bad = ops;
    bad.clear = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.fill_rect = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.draw_line = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.draw_circle = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.draw_text = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.present = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.touch_read = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.save_touch = NULL;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.timeout_ms = 0;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.success_ms = 0;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.width = 63;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    bad = ops;
    bad.height = 47;
    assert(jr_calibration407_init(&cal, &bad) < 0);
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(cal.active && cal.state == JR_CALIBRATION407_IDLE);
    assert(!jr_calibration407_running(&cal));
    assert(jr_calibration407_state(&cal) == JR_CALIBRATION407_IDLE);
    assert(jr_calibration407_result(&cal) == JR_CALIBRATION407_RESULT_NONE);
    assert(jr_calibration407_update(&cal, 0) == 0);
    assert(jr_calibration407_running(NULL) == 0);
    assert(jr_calibration407_state(NULL) == JR_CALIBRATION407_IDLE);
    assert(jr_calibration407_result(NULL) == JR_CALIBRATION407_RESULT_NONE);
}

static void test_valid_sequence(void)
{
    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 100) == 1);
    assert(cal.state == JR_CALIBRATION407_ACTIVE &&
           jr_calibration407_running(&cal));
    assert(f.clear_calls == 1 && f.clear_color == JR_CALIBRATION407_BG);
    assert(f.header_seen && f.hint_seen);
    assert(f.circle_calls == 8 && f.orange_fills >= 1);
    assert(f.line_calls >= 8 && f.white_lines >= 6);
    assert(f.fill_calls >= 4 && f.orange_fills >= 1 &&
           f.gray_fills >= 3);
    assert(f.max_radius > f.min_radius);
    assert(f.present_calls == 1 && f.save_calls == 0);

    int present = f.present_calls;
    const uint16_t xs[4] = {100, 900, 110, 890};
    const uint16_t ys[4] = {200, 210, 1800, 1790};
    for (unsigned i = 0; i < 3; i++) {
        add_point(xs[i], ys[i]);
        assert(jr_calibration407_update(&cal, 200 + i * 100) == 1);
        assert(cal.state == JR_CALIBRATION407_ACTIVE);
        assert(cal.target_index == i + 1 && cal.samples == i + 1);
        assert(f.present_calls == present + (int)i + 1);
    }
    add_point(xs[3], ys[3]);
    assert(jr_calibration407_update(&cal, 500) == 1);
    assert(cal.state == JR_CALIBRATION407_SUCCESS);
    assert(jr_calibration407_running(&cal));
    assert(jr_calibration407_result(&cal) ==
           JR_CALIBRATION407_RESULT_SAVED);
    assert(cal.completed == 1 && cal.samples == 4 && f.save_calls == 1);
    assert(f.saved[0].x_min == 105 && f.saved[0].x_max == 895 &&
           f.saved[0].y_min == 205 && f.saved[0].y_max == 1795);
    assert(f.saved[0].swap_xy == 0 && f.saved[0].invert_x == 0 &&
           f.saved[0].invert_y == 0);
    assert(f.success_seen && f.green_lines >= 2 &&
           f.present_calls == present + 4);
    assert(jr_calibration407_update(&cal, 799) == 1);
    assert(cal.state == JR_CALIBRATION407_SUCCESS);
    assert(jr_calibration407_update(&cal, 800) == 0);
    assert(cal.state == JR_CALIBRATION407_DONE &&
           !jr_calibration407_running(&cal));
    assert(jr_calibration407_result(&cal) ==
           JR_CALIBRATION407_RESULT_SAVED);
    assert(f.present_calls == present + 4);
}

static void test_swapped_inverted(void)
{
    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 0) == 1);
    add_point(200, 900);
    assert(jr_calibration407_update(&cal, 100) == 1);
    add_point(210, 100);
    assert(jr_calibration407_update(&cal, 200) == 1);
    add_point(1800, 890);
    assert(jr_calibration407_update(&cal, 300) == 1);
    add_point(1790, 110);
    assert(jr_calibration407_update(&cal, 400) == 1);
    assert(cal.state == JR_CALIBRATION407_SUCCESS &&
           cal.result == JR_CALIBRATION407_RESULT_SAVED);
    assert(f.save_calls == 1 && f.saved[0].swap_xy == 1 &&
           f.saved[0].invert_x == 1 && f.saved[0].invert_y == 0);
    assert(f.saved[0].x_min == 105 && f.saved[0].x_max == 895 &&
           f.saved[0].y_min == 205 && f.saved[0].y_max == 1795);
}

static void test_invalid_input_and_save_failure(void)
{
    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 0) == 1);
    for (unsigned i = 0; i < 3; i++) {
        add_point(500, 500);
        assert(jr_calibration407_update(&cal, 100 + i * 10) == 1);
    }
    add_point(500, 500);
    assert(jr_calibration407_update(&cal, 130) == 0);
    assert(cal.state == JR_CALIBRATION407_DONE &&
           cal.result == JR_CALIBRATION407_RESULT_FALLBACK);
    assert(cal.invalid == 1 && cal.fallbacks == 1 && f.save_calls == 1);
    defaults_saved(&f.saved[0]);
    assert(jr_calibration407_update(&cal, 5000) == 0);

    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 0) == 1);
    const uint16_t bx[4] = {100, 900, 500, 890};
    const uint16_t by[4] = {200, 210, 1800, 1790};
    for (unsigned i = 0; i < 3; i++) {
        add_point(bx[i], by[i]);
        assert(jr_calibration407_update(&cal, 100 + i * 10) == 1);
    }
    add_point(bx[3], by[3]);
    assert(jr_calibration407_update(&cal, 130) == 0);
    assert(cal.state == JR_CALIBRATION407_DONE &&
           cal.result == JR_CALIBRATION407_RESULT_FALLBACK);
    assert(cal.invalid == 1 && f.save_calls == 1);
    defaults_saved(&f.saved[0]);

    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    f.save_fail_remaining = 1;
    assert(jr_calibration407_start(&cal, 0) == 1);
    const uint16_t vx[4] = {100, 900, 110, 890};
    const uint16_t vy[4] = {200, 210, 1800, 1790};
    for (unsigned i = 0; i < 3; i++) {
        add_point(vx[i], vy[i]);
        assert(jr_calibration407_update(&cal, 100 + i * 10) == 1);
    }
    add_point(vx[3], vy[3]);
    assert(jr_calibration407_update(&cal, 130) == 0);
    assert(cal.state == JR_CALIBRATION407_DONE &&
           cal.result == JR_CALIBRATION407_RESULT_FALLBACK);
    assert(cal.save_errors == 1 && cal.fallbacks == 1 &&
           f.save_calls == 2);
    assert(f.saved[0].x_max == 895);
    defaults_saved(&f.saved[1]);
}

static void test_timeout_and_restart(void)
{
    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 100) == 1);
    assert(jr_calibration407_update(&cal, 1099) == 1);
    assert(cal.state == JR_CALIBRATION407_ACTIVE);
    assert(jr_calibration407_update(&cal, 1100) == 0);
    assert(cal.state == JR_CALIBRATION407_DONE &&
           cal.result == JR_CALIBRATION407_RESULT_FALLBACK);
    assert(cal.timeouts == 1 && cal.fallbacks == 1 && f.save_calls == 1);
    defaults_saved(&f.saved[0]);
    assert(jr_calibration407_update(&cal, 5000) == 0);

    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    const uint16_t vx[4] = {100, 900, 110, 890};
    const uint16_t vy[4] = {200, 210, 1800, 1790};
    assert(jr_calibration407_start(&cal, 2000) == 1);
    assert(cal.state == JR_CALIBRATION407_ACTIVE && cal.samples == 0 &&
           cal.result == JR_CALIBRATION407_RESULT_NONE);
    for (unsigned i = 0; i < 3; i++) {
        add_point(vx[i], vy[i]);
        assert(jr_calibration407_update(&cal, 2100 + i * 10) == 1);
    }
    add_point(vx[3], vy[3]);
    assert(jr_calibration407_update(&cal, 2130) == 1);
    assert(cal.state == JR_CALIBRATION407_SUCCESS &&
           cal.result == JR_CALIBRATION407_RESULT_SAVED &&
           f.save_calls == 1);

    reset_env();
    fill_ops();
    assert(jr_calibration407_init(&cal, &ops) == 0);
    assert(jr_calibration407_start(&cal, 0) == 1);
    f.touch_error = 1;
    assert(jr_calibration407_update(&cal, 10) == 1);
    assert(cal.read_errors == 1 && cal.state == JR_CALIBRATION407_ACTIVE);
}

int main(void)
{
    test_init();
    test_valid_sequence();
    test_swapped_inverted();
    test_invalid_input_and_save_failure();
    test_timeout_and_restart();
    puts("PASS calibration407: LCD calibration targets, computed ranges, "
         "saved calibration, invalid/timeout fallback");
    return 0;
}
