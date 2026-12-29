#include "calibration407.h"
#include "settings407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_length(const char *s)
{
    int n = 0;
    while (s && s[n]) n++;
    return n;
}

int jr_calibration407_init(struct jr_calibration407 *c,
                           const struct jr_calibration407_ops *ops)
{
    if (!c || !ops || !ops->clear || !ops->fill_rect ||
        !ops->draw_line || !ops->draw_circle || !ops->draw_text ||
        !ops->present || !ops->touch_read || !ops->save_touch ||
        !ops->timeout_ms || !ops->success_ms ||
        ops->width < 64 || ops->width > 4096 ||
        ops->height < 48 || ops->height > 4096) return -1;
    clear_bytes(c, sizeof *c);
    c->ops = ops;
    c->active = 1;
    c->state = JR_CALIBRATION407_IDLE;
    return 0;
}

int jr_calibration407_state(const struct jr_calibration407 *c)
{
    return c && c->active ? c->state : JR_CALIBRATION407_IDLE;
}

int jr_calibration407_result(const struct jr_calibration407 *c)
{
    return c && c->active ? c->result : JR_CALIBRATION407_RESULT_NONE;
}

int jr_calibration407_running(const struct jr_calibration407 *c)
{
    if (!c || !c->active) return 0;
    return c->state == JR_CALIBRATION407_ACTIVE ||
        c->state == JR_CALIBRATION407_SUCCESS;
}

static int centered_x(int screen_w, const char *text, int scale)
{
    int width = text_length(text) * 6 * scale;
    int x = (screen_w - width) >> 1;
    return x > 0 ? x : 0;
}

static void draw_progress(struct jr_calibration407 *c, int bar_y, int bar_h,
                          int done, int current)
{
    int w = (int)c->ops->width;
    int margin = w >> 3;
    int bar_w = w - (margin << 1);
    if (bar_w < 12) return;
    int gap = 2;
    int seg = (bar_w - gap * (JR_CALIBRATION407_TARGETS - 1)) >> 2;
    if (seg < 1) seg = 1;
    for (int i = 0; i < JR_CALIBRATION407_TARGETS; i++) {
        int x = margin + i * (seg + gap);
        uint32_t color = JR_CALIBRATION407_GRAY;
        if (i < done) color = JR_CALIBRATION407_GREEN;
        else if (i == current) color = JR_CALIBRATION407_ORANGE;
        c->ops->fill_rect(c->ops->ctx, x, bar_y, seg, bar_h, color);
    }
}

static void draw_active(struct jr_calibration407 *c)
{
    if (!c || !c->ops) return;
    const struct jr_calibration407_ops *o = c->ops;
    int w = (int)o->width, h = (int)o->height;
    int scale = w >= 320 ? 2 : 1;
    o->clear(o->ctx, JR_CALIBRATION407_BG);
    int header_y = h >> 5;
    if (header_y < 2) header_y = 2;
    o->draw_text(o->ctx, centered_x(w, "TOUCH CALIBRATION", scale),
                 header_y, "TOUCH CALIBRATION", JR_CALIBRATION407_WHITE,
                 scale);
    int hint_y = header_y + 9 * scale;
    o->draw_text(o->ctx, centered_x(w, "TOUCH EACH TARGET", 1), hint_y,
                 "TOUCH EACH TARGET", JR_CALIBRATION407_WHITE, 1);
    int bar_h = h >> 6;
    if (bar_h < 4) bar_h = 4;
    int bar_y = hint_y + 12;
    draw_progress(c, bar_y, bar_h, (int)c->target_index,
                  (int)c->target_index);
    int radius = (w < h ? w : h) >> 4;
    if (radius < 6) radius = 6;
    int active_radius = radius + (radius >> 1);
    int xs[JR_CALIBRATION407_TARGETS] = {
        w >> 3, w - (w >> 3), w >> 3, w - (w >> 3)
    };
    int ys[JR_CALIBRATION407_TARGETS] = {
        bar_y + bar_h + (h >> 3), bar_y + bar_h + (h >> 3),
        h - (h >> 3), h - (h >> 3)
    };
    for (unsigned i = 0; i < JR_CALIBRATION407_TARGETS; i++) {
        int cx = xs[i], cy = ys[i];
        int active = i == c->target_index;
        int r = active ? active_radius : radius;
        if (active) {
            o->draw_circle(o->ctx, cx, cy, r, 0, 1,
                           JR_CALIBRATION407_ORANGE);
            o->draw_circle(o->ctx, cx, cy, radius > 2 ? radius - 2 : 1, 0,
                           1, JR_CALIBRATION407_WHITE);
        } else {
            o->draw_circle(o->ctx, cx, cy, r, 2, 0,
                           JR_CALIBRATION407_WHITE);
            o->draw_circle(o->ctx, cx, cy, r + 4, 2, 0,
                           JR_CALIBRATION407_ORANGE);
        }
        uint32_t cross = active ? JR_CALIBRATION407_ORANGE
                                : JR_CALIBRATION407_WHITE;
        o->draw_line(o->ctx, cx - r, cy, cx + r, cy, 2, cross);
        o->draw_line(o->ctx, cx, cy - r, cx, cy + r, 2, cross);
    }
    if (o->present(o->ctx) != 1) c->present_errors++;
}

static void draw_success(struct jr_calibration407 *c)
{
    const struct jr_calibration407_ops *o = c->ops;
    int w = (int)o->width, h = (int)o->height;
    int scale = w >= 320 ? 2 : 1;
    o->clear(o->ctx, JR_CALIBRATION407_BG);
    int cx = w >> 1, cy = h >> 2;
    int size = (w < h ? w : h) >> 3;
    if (size < 8) size = 8;
    int thick = size >> 3;
    if (thick < 3) thick = 3;
    o->draw_line(o->ctx, cx - size, cy, cx - (size >> 2),
                 cy + (size >> 1), thick, JR_CALIBRATION407_GREEN);
    o->draw_line(o->ctx, cx - (size >> 2), cy + (size >> 1),
                 cx + size, cy - (size >> 1), thick,
                 JR_CALIBRATION407_GREEN);
    const char *text = "CALIBRATION SAVED";
    int text_y = cy + size;
    o->draw_text(o->ctx, centered_x(w, text, scale), text_y, text,
                 JR_CALIBRATION407_WHITE, scale);
    o->fill_rect(o->ctx, w >> 3, h - (h >> 4), w - ((w >> 3) << 1),
                 h >> 6, JR_CALIBRATION407_GREEN);
    if (o->present(o->ctx) != 1) c->present_errors++;
}

int jr_calibration407_start(void *ctx, uint32_t now_ms)
{
    struct jr_calibration407 *c = ctx;
    if (!c || !c->active || !c->ops) return 0;
    c->state = JR_CALIBRATION407_ACTIVE;
    c->result = JR_CALIBRATION407_RESULT_NONE;
    c->target_index = 0;
    c->touch_down = 0;
    c->samples = 0;
    c->started_ms = now_ms;
    c->success_started_ms = 0;
    clear_bytes(c->raw_x, sizeof c->raw_x);
    clear_bytes(c->raw_y, sizeof c->raw_y);
    draw_active(c);
    return 1;
}

static int abs_value(int32_t v)
{
    return v < 0 ? (int)(-v) : (int)v;
}

static int valid_calibration(const uint16_t xs[JR_CALIBRATION407_TARGETS],
                             const uint16_t ys[JR_CALIBRATION407_TARGETS],
                             int swap, int *x_min, int *x_max, int *y_min,
                             int *y_max)
{
    int32_t left_x = ((int32_t)xs[0] + xs[2]) >> 1;
    int32_t right_x = ((int32_t)xs[1] + xs[3]) >> 1;
    int32_t top_y = ((int32_t)ys[0] + ys[1]) >> 1;
    int32_t bottom_y = ((int32_t)ys[2] + ys[3]) >> 1;
    int32_t left_y = ((int32_t)ys[0] + ys[2]) >> 1;
    int32_t right_y = ((int32_t)ys[1] + ys[3]) >> 1;
    int32_t top_x = ((int32_t)xs[0] + xs[1]) >> 1;
    int32_t bottom_x = ((int32_t)xs[2] + xs[3]) >> 1;
    int32_t xlo, xhi, ylo, yhi;
    int32_t hx, vx, hy, vy;
    if (!swap) {
        xlo = left_x < right_x ? left_x : right_x;
        xhi = left_x > right_x ? left_x : right_x;
        ylo = top_y < bottom_y ? top_y : bottom_y;
        yhi = top_y > bottom_y ? top_y : bottom_y;
        hx = right_x - left_x;
        vx = bottom_x - top_x;
        hy = right_y - left_y;
        vy = bottom_y - top_y;
        int xspan = (int)(xhi - xlo), yspan = (int)(yhi - ylo);
        if (xspan < JR_CALIBRATION407_MIN_SPAN ||
            yspan < JR_CALIBRATION407_MIN_SPAN) return 0;
        if (abs_value(xs[0] - xs[2]) > (xspan >> 1) ||
            abs_value(xs[1] - xs[3]) > (xspan >> 1) ||
            abs_value(ys[0] - ys[1]) > (yspan >> 1) ||
            abs_value(ys[2] - ys[3]) > (yspan >> 1)) return 0;
        if (abs_value(hx) <= abs_value(vx) ||
            abs_value(vy) <= abs_value(hy)) return 0;
    } else {
        xlo = left_y < right_y ? left_y : right_y;
        xhi = left_y > right_y ? left_y : right_y;
        ylo = top_x < bottom_x ? top_x : bottom_x;
        yhi = top_x > bottom_x ? top_x : bottom_x;
        hx = right_x - left_x;
        vx = bottom_x - top_x;
        hy = right_y - left_y;
        vy = bottom_y - top_y;
        int xspan = (int)(xhi - xlo), yspan = (int)(yhi - ylo);
        if (xspan < JR_CALIBRATION407_MIN_SPAN ||
            yspan < JR_CALIBRATION407_MIN_SPAN) return 0;
        if (abs_value(ys[0] - ys[2]) > (xspan >> 1) ||
            abs_value(ys[1] - ys[3]) > (xspan >> 1) ||
            abs_value(xs[0] - xs[1]) > (yspan >> 1) ||
            abs_value(xs[2] - xs[3]) > (yspan >> 1)) return 0;
        if (abs_value(hy) <= abs_value(hx) ||
            abs_value(vx) <= abs_value(vy)) return 0;
    }
    *x_min = (int)xlo;
    *x_max = (int)xhi;
    *y_min = (int)ylo;
    *y_max = (int)yhi;
    return 1;
}

static void fallback(struct jr_calibration407 *c)
{
    c->result = JR_CALIBRATION407_RESULT_FALLBACK;
    c->fallbacks++;
    c->state = JR_CALIBRATION407_DONE;
    if (c->ops->save_touch(c->ops->ctx, 0,
                           JR_SETTINGS407_DEFAULT_X_MAX, 0,
                           JR_SETTINGS407_DEFAULT_Y_MAX, 0, 0, 0) != 1)
        c->save_errors++;
}

static void finish_samples(struct jr_calibration407 *c, uint32_t now_ms)
{
    int left_sum_x = (int)c->raw_x[0] + (int)c->raw_x[2];
    int right_sum_x = (int)c->raw_x[1] + (int)c->raw_x[3];
    int left_sum_y = (int)c->raw_y[0] + (int)c->raw_y[2];
    int right_sum_y = (int)c->raw_y[1] + (int)c->raw_y[3];
    int hx = right_sum_x - left_sum_x;
    int hy = right_sum_y - left_sum_y;
    int swap = abs_value(hy) > abs_value(hx);
    int x_min = 0, x_max = 0, y_min = 0, y_max = 0;
    if (!valid_calibration(c->raw_x, c->raw_y, swap, &x_min, &x_max,
                           &y_min, &y_max)) {
        c->invalid++;
        fallback(c);
        return;
    }
    int invert_x = 0, invert_y = 0;
    if (!swap) {
        invert_x = ((int)c->raw_x[1] + c->raw_x[3]) <
            ((int)c->raw_x[0] + c->raw_x[2]);
        invert_y = ((int)c->raw_y[2] + c->raw_y[3]) <
            ((int)c->raw_y[0] + c->raw_y[1]);
    } else {
        invert_x = ((int)c->raw_y[1] + c->raw_y[3]) <
            ((int)c->raw_y[0] + c->raw_y[2]);
        invert_y = ((int)c->raw_x[2] + c->raw_x[3]) <
            ((int)c->raw_x[0] + c->raw_x[1]);
    }
    if (c->ops->save_touch(c->ops->ctx, (uint16_t)x_min, (uint16_t)x_max,
                           (uint16_t)y_min, (uint16_t)y_max, swap,
                           invert_x, invert_y) != 1) {
        c->save_errors++;
        fallback(c);
        return;
    }
    c->result = JR_CALIBRATION407_RESULT_SAVED;
    c->completed++;
    c->state = JR_CALIBRATION407_SUCCESS;
    c->success_started_ms = now_ms;
    draw_success(c);
}

int jr_calibration407_update(void *ctx, uint32_t now_ms)
{
    struct jr_calibration407 *c = ctx;
    if (!c || !c->active || !c->ops) return -1;
    if (c->state == JR_CALIBRATION407_IDLE ||
        c->state == JR_CALIBRATION407_DONE) return 0;
    if (c->state == JR_CALIBRATION407_SUCCESS) {
        if ((uint32_t)(now_ms - c->success_started_ms) >=
            c->ops->success_ms) {
            c->state = JR_CALIBRATION407_DONE;
            return 0;
        }
        return 1;
    }
    if ((uint32_t)(now_ms - c->started_ms) >= c->ops->timeout_ms) {
        c->timeouts++;
        fallback(c);
        return 0;
    }
    for (unsigned i = 0; i < 8 && c->state == JR_CALIBRATION407_ACTIVE; i++) {
        uint16_t x = 0, y = 0;
        int pressed = 0;
        int rc = c->ops->touch_read(c->ops->ctx, &x, &y, &pressed);
        if (rc < 0) {
            c->read_errors++;
            break;
        }
        if (rc == 0) break;
        if (!pressed) {
            c->touch_down = 0;
            continue;
        }
        if (c->touch_down) continue;
        c->touch_down = 1;
        if (c->target_index >= JR_CALIBRATION407_TARGETS) continue;
        c->raw_x[c->target_index] = x;
        c->raw_y[c->target_index] = y;
        c->samples++;
        c->target_index++;
        if (c->target_index >= JR_CALIBRATION407_TARGETS) {
            finish_samples(c, now_ms);
            break;
        }
        draw_active(c);
    }
    if (c->state == JR_CALIBRATION407_ACTIVE) return 1;
    if (c->state == JR_CALIBRATION407_SUCCESS) return 1;
    return 0;
}
