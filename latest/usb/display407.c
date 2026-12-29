#include "display407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void clear_touch(struct jr_display407 *d)
{
    if (d->touch_count) d->touches_dropped += d->touch_count;
    d->touch_head = d->touch_count = 0;
    d->touch_down = 0;
    d->touch_last_x = d->touch_last_y = 0;
}

static void clear_pending(struct jr_display407 *d)
{
    if (d->pending_len && d->pending_vcl) d->frames_dropped++;
    d->pending_len = 0;
    d->pending_vcl = 0;
}

static uint32_t idle_now(struct jr_display407 *d)
{
    if (!d || !d->ops || !d->ops->time_ms) return 0;
    return d->ops->time_ms(d->ops->ctx);
}

static void backlight_set(struct jr_display407 *d, unsigned level)
{
    if (!d || !d->idle_enabled || !d->ops || !d->ops->backlight) return;
    d->backlight_writes++;
    if (!d->ops->backlight(d->ops->ctx, level)) {
        d->backlight_errors++;
        return;
    }
    d->backlight_level = level;
}

static unsigned normal_brightness(struct jr_display407 *d)
{
    unsigned fallback = d->backlight_normal;
    if (!d->ambient_enabled) return fallback;
    unsigned level = 0;
    if (!d->ops->ambient_read ||
        !d->ops->ambient_read(d->ops->ctx, &level)) {
        d->ambient_errors++;
        return fallback;
    }
    d->ambient_reads++;
    if (level > 1000) {
        d->ambient_errors++;
        return fallback;
    }
    unsigned span = d->ambient_max - d->ambient_min;
    unsigned value = d->ambient_min + (span * level) / 1000u;
    if (value < d->ambient_min) value = d->ambient_min;
    if (value > d->ambient_max) value = d->ambient_max;
    return value;
}

static void idle_activity(struct jr_display407 *d)
{
    if (!d || !d->idle_enabled) return;
    d->last_activity_ms = idle_now(d);
    if (d->idle_state != JR_DISPLAY407_IDLE_AWAKE) {
        d->idle_state = JR_DISPLAY407_IDLE_AWAKE;
        backlight_set(d, normal_brightness(d));
        d->wake_count++;
    }
}

int jr_display407_idle_wake(struct jr_display407 *d)
{
    if (!d || !d->active || !d->ops || !d->idle_enabled) return 0;
    idle_activity(d);
    return 1;
}

int jr_display407_idle_inhibit(struct jr_display407 *d, int inhibit)
{
    if (!d || !d->active || !d->ops || !d->idle_enabled) return 0;
    int wanted = inhibit ? 1 : 0;
    if (wanted == d->idle_inhibited) return 1;
    d->idle_inhibited = wanted;
    if (wanted) {
        idle_activity(d);
    } else {
        d->last_activity_ms = idle_now(d);
    }
    return 1;
}

int jr_display407_idle_state(const struct jr_display407 *d)
{
    if (!d || !d->active || !d->idle_enabled) return JR_DISPLAY407_IDLE_AWAKE;
    return d->idle_state;
}

int jr_display407_idle_update(struct jr_display407 *d)
{
    if (!d || !d->active || !d->ops) return -1;
    if (!d->idle_enabled) return 0;
    uint32_t now = idle_now(d);
    if (d->idle_inhibited) {
        d->last_activity_ms = now;
        return 1;
    }
    if (!d->display_owned) return 1;
    uint32_t idle = now - d->last_activity_ms;
    if (d->idle_state == JR_DISPLAY407_IDLE_AWAKE &&
        idle >= d->idle_dim_ms) {
        d->idle_state = JR_DISPLAY407_IDLE_DIMMED;
        d->dim_count++;
        backlight_set(d, d->backlight_dim);
    }
    if (d->idle_state == JR_DISPLAY407_IDLE_DIMMED &&
        idle >= d->idle_off_ms) {
        d->idle_state = JR_DISPLAY407_IDLE_OFF;
        d->off_count++;
        backlight_set(d, 0);
    }
    if (d->idle_state == JR_DISPLAY407_IDLE_AWAKE) {
        unsigned target = normal_brightness(d);
        if (target != d->backlight_level) backlight_set(d, target);
    }
    return 1;
}

int jr_display407_idle_config_valid(unsigned normal, unsigned dim,
                                    uint32_t idle_dim_ms,
                                    uint32_t idle_off_ms)
{
    return normal >= 1 && normal <= 1000 && dim >= 1 && dim < normal &&
        idle_dim_ms && idle_off_ms > idle_dim_ms;
}

int jr_display407_ambient_config_valid(unsigned ambient_min,
                                       unsigned ambient_max)
{
    return ambient_min >= 1 && ambient_max <= 1000 &&
        ambient_min <= ambient_max;
}

int jr_display407_configure_power(struct jr_display407 *d, unsigned normal,
                                  unsigned dim, uint32_t idle_dim_ms,
                                  uint32_t idle_off_ms, unsigned ambient_min,
                                  unsigned ambient_max)
{
    if (!d || !d->active || !d->ops ||
        !jr_display407_idle_config_valid(normal, dim, idle_dim_ms,
                                         idle_off_ms) ||
        !jr_display407_ambient_config_valid(ambient_min, ambient_max))
        return 0;
    d->backlight_normal = normal;
    d->backlight_dim = dim;
    d->idle_dim_ms = idle_dim_ms;
    d->idle_off_ms = idle_off_ms;
    d->ambient_min = ambient_min;
    d->ambient_max = ambient_max;
    if (!d->idle_enabled || !d->display_owned || d->idle_inhibited)
        return 1;
    if (d->idle_state == JR_DISPLAY407_IDLE_AWAKE) {
        unsigned target = normal_brightness(d);
        if (target != d->backlight_level) backlight_set(d, target);
    } else if (d->idle_state == JR_DISPLAY407_IDLE_DIMMED &&
               d->backlight_level != d->backlight_dim) {
        backlight_set(d, d->backlight_dim);
    }
    return 1;
}

int jr_display407_set_ambient_range(struct jr_display407 *d, unsigned min,
                                    unsigned max)
{
    if (!d || !d->active || !d->ops || !d->ambient_enabled ||
        min < 1 || max > 1000 || min > max) return 0;
    d->ambient_min = min;
    d->ambient_max = max;
    if (d->display_owned && d->idle_state == JR_DISPLAY407_IDLE_AWAKE &&
        !d->idle_inhibited) {
        unsigned target = normal_brightness(d);
        if (target != d->backlight_level) backlight_set(d, target);
    }
    return 1;
}

static float fixed_to_float(uint32_t q16)
{
    union { uint32_t u; float f; } v;
    if (q16 == 0) {
        v.u = 0;
        return v.f;
    }
    if (q16 >= 65536u) {
        v.u = 0x3f800000u;
        return v.f;
    }
    unsigned p = 0;
    uint32_t t = q16;
    while (t > 1) {
        t >>= 1;
        p++;
    }
    uint32_t exponent = 111u + p;
    uint32_t mantissa = (q16 << (23u - p)) & 0x7fffffu;
    v.u = (exponent << 23) | mantissa;
    return v.f;
}

/* num/den as Q16 without a division helper, for freestanding ARM builds. */
static uint32_t scale_q16(uint32_t num, uint32_t den)
{
    uint32_t q = 0, rem = num;
    for (unsigned i = 0; i < 16; i++) {
        q <<= 1;
        rem <<= 1;
        if (rem >= den) {
            rem -= den;
            q |= 1u;
        }
    }
    return q;
}

static uint32_t normalize_coord(uint16_t raw, uint16_t lo, uint16_t hi,
                                int invert)
{
    if (hi <= lo) return 0;
    uint32_t q;
    if (raw <= lo) q = 0;
    else if (raw >= hi) q = 65536u;
    else q = scale_q16((uint32_t)(raw - lo), (uint32_t)(hi - lo));
    return invert ? 65536u - q : q;
}

static void push_event(struct jr_display407 *d, unsigned phase,
                       uint32_t x, uint32_t y)
{
    if (d->touch_count >= JR_DISPLAY407_TOUCH_QUEUE) {
        d->touches_dropped++;
        return;
    }
    unsigned idx = (d->touch_head + d->touch_count) %
        JR_DISPLAY407_TOUCH_QUEUE;
    d->touch_queue[idx].kind = JR_DISPLAY407_TOUCH_KIND;
    d->touch_queue[idx].phase = phase;
    d->touch_queue[idx].pointer = 0;
    d->touch_queue[idx].x = fixed_to_float(x);
    d->touch_queue[idx].y = fixed_to_float(y);
    d->touch_count++;
    d->touch_events++;
}

static void process_touch(struct jr_display407 *d, uint16_t raw_x,
                          uint16_t raw_y, int pressed)
{
    uint32_t x = normalize_coord(raw_x, d->touch_x_min, d->touch_x_max,
                                 d->invert_x);
    uint32_t y = normalize_coord(raw_y, d->touch_y_min, d->touch_y_max,
                                 d->invert_y);
    if (d->swap_xy) {
        uint32_t t = x;
        x = y;
        y = t;
    }
    if (pressed) {
        if (!d->touch_down) {
            d->touch_down = 1;
            d->touch_last_x = x;
            d->touch_last_y = y;
            push_event(d, JR_DISPLAY407_PHASE_DOWN, x, y);
        } else if (x != d->touch_last_x || y != d->touch_last_y) {
            d->touch_last_x = x;
            d->touch_last_y = y;
            push_event(d, JR_DISPLAY407_PHASE_MOVE, x, y);
        }
    } else if (d->touch_down) {
        d->touch_down = 0;
        push_event(d, JR_DISPLAY407_PHASE_UP, d->touch_last_x,
                   d->touch_last_y);
    }
}

static int append_nal(struct jr_display407 *d, const uint8_t *nal, size_t len)
{
    if (!nal || !len || d->pending_len + 4 + len > d->scratch_capacity)
        return 0;
    uint8_t *p = d->scratch + d->pending_len;
    p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 1;
    for (size_t i = 0; i < len; i++) p[4 + i] = nal[i];
    d->pending_len += 4 + len;
    return 1;
}

static int finish_au(struct jr_display407 *d)
{
    size_t len = d->pending_len;
    int has_vcl = d->pending_vcl;
    d->pending_len = 0;
    d->pending_vcl = 0;
    if (!len || !has_vcl) return 1;
    uint32_t gen = d->generation;
    const uint8_t *rgb = NULL;
    unsigned ow = 0, oh = 0;
    int ok = d->ops->decode(d->ops->ctx, d->scratch, len,
                            d->width, d->height, &rgb, &ow, &oh) == 1;
    if (ok && d->display_owned && d->generation == gen && rgb &&
        ow == d->width && oh == d->height)
        ok = d->ops->present_rgb565(d->ops->ctx, rgb, ow, oh) == 1;
    else if (ok)
        ok = 0;
    if (ok) d->frames_presented++;
    else d->frames_dropped++;
    return ok;
}

static int process_nal(struct jr_display407 *d, const uint8_t *nal, size_t len)
{
    if (!nal || !len) return 0;
    unsigned type = nal[0] & 0x1f;
    if (nal[0] & 0x80) return 0;
    if (type == 9) { /* access unit delimiter */
        if (d->pending_vcl && !finish_au(d)) return 0;
        d->pending_len = 0;
        d->pending_vcl = 0;
        return 1;
    }
    if (type == 7 || type == 8) {
        if (d->pending_vcl && !finish_au(d)) return 0;
        return append_nal(d, nal, len);
    }
    if (type == 1 || type == 5) {
        int first_mb_zero = len >= 2 && (nal[1] & 0x80u);
        if (d->pending_vcl && first_mb_zero && !finish_au(d)) return 0;
        if (!append_nal(d, nal, len)) return 0;
        d->pending_vcl = 1;
        return 1;
    }
    return append_nal(d, nal, len);
}

static size_t start_code_at(const uint8_t *p, size_t len, size_t i,
                            size_t *code_len)
{
    if (i + 3 <= len && p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 1) {
        *code_len = 3;
        return 1;
    }
    if (i + 4 <= len && p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 0 &&
        p[i + 3] == 1) {
        *code_len = 4;
        return 1;
    }
    return 0;
}

static int parse_stream(struct jr_display407 *d, const uint8_t *data,
                        size_t len, int finalize)
{
    size_t i = 0;
    int found = 0;
    while (i < len) {
        size_t code = 0;
        if (!start_code_at(data, len, i, &code)) {
            i++;
            continue;
        }
        size_t start = i + code;
        size_t j = start;
        while (j + 3 <= len && !start_code_at(data, len, j, &code))
            j++;
        int next = j + 3 <= len;
        size_t end = next ? j : len;
        while (end > start && data[end - 1] == 0) end--;
        if (end > start && !process_nal(d, data + start, end - start))
            return 0;
        found = 1;
        if (!next) break;
        i = j;
    }
    if (!found && len && !process_nal(d, data, len)) return 0;
    if (finalize && d->pending_vcl && !finish_au(d)) return 0;
    return 1;
}

static int contains_start_code(const uint8_t *p, size_t len)
{
    size_t code = 0;
    for (size_t i = 0; i < len; i++)
        if (start_code_at(p, len, i, &code)) return 1;
    return 0;
}

int jr_display407_init(struct jr_display407 *d,
                       const struct jr_display407_ops *ops)
{
    if (!d || !ops || !ops->display_allowed || !ops->display_restore ||
        !ops->decode || !ops->present_rgb565 || !ops->touch_read ||
        !ops->au_scratch || !ops->au_scratch_size ||
        ops->touch_x_max <= ops->touch_x_min ||
        ops->touch_y_max <= ops->touch_y_min) return -1;
    int idle_requested = ops->backlight || ops->backlight_normal ||
        ops->backlight_dim || ops->idle_dim_ms || ops->idle_off_ms ||
        ops->ambient_read || ops->ambient_min || ops->ambient_max;
    if (idle_requested) {
        if (!ops->backlight || !ops->time_ms ||
            !jr_display407_idle_config_valid(ops->backlight_normal,
                                             ops->backlight_dim,
                                             ops->idle_dim_ms,
                                             ops->idle_off_ms)) return -1;
    }
    int ambient_requested = ops->ambient_read || ops->ambient_min ||
        ops->ambient_max;
    if (ambient_requested) {
        if (!ops->ambient_read ||
            !jr_display407_ambient_config_valid(ops->ambient_min,
                                                ops->ambient_max)) return -1;
    }
    int stall_requested = ops->video_stall_ms || ops->video_recovery_limit;
    if (stall_requested) {
        if (!ops->video_stall_ms || !ops->video_recovery_limit ||
            ops->video_recovery_limit > 32) return -1;
    }
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->touch_x_min = ops->touch_x_min;
    d->touch_x_max = ops->touch_x_max;
    d->touch_y_min = ops->touch_y_min;
    d->touch_y_max = ops->touch_y_max;
    d->swap_xy = ops->swap_xy ? 1 : 0;
    d->invert_x = ops->invert_x ? 1 : 0;
    d->invert_y = ops->invert_y ? 1 : 0;
    d->scratch = ops->au_scratch;
    d->scratch_capacity = ops->au_scratch_size;
    d->idle_enabled = idle_requested ? 1 : 0;
    d->idle_state = JR_DISPLAY407_IDLE_AWAKE;
    d->backlight_normal = ops->backlight_normal;
    d->backlight_dim = ops->backlight_dim;
    d->idle_dim_ms = ops->idle_dim_ms;
    d->idle_off_ms = ops->idle_off_ms;
    if (d->idle_enabled) d->backlight_level = ops->backlight_normal;
    d->ambient_enabled = ambient_requested ? 1 : 0;
    d->ambient_min = ops->ambient_min;
    d->ambient_max = ops->ambient_max;
    d->video_stall_ms = ops->video_stall_ms;
    d->video_recovery_limit = ops->video_recovery_limit;
    d->video_stall_enabled =
        (stall_requested && ops->time_ms) ? 1 : 0;
    d->active = 1;
    return 0;
}

int jr_display407_calibrate(struct jr_display407 *d, uint16_t x_min,
                            uint16_t x_max, uint16_t y_min, uint16_t y_max,
                            int swap_xy, int invert_x, int invert_y)
{
    if (!d || !d->active || x_max <= x_min || y_max <= y_min) return 0;
    d->touch_x_min = x_min;
    d->touch_x_max = x_max;
    d->touch_y_min = y_min;
    d->touch_y_max = y_max;
    d->swap_xy = swap_xy ? 1 : 0;
    d->invert_x = invert_x ? 1 : 0;
    d->invert_y = invert_y ? 1 : 0;
    return 1;
}

static void video_stall_clear(struct jr_display407 *d)
{
    d->video_stalled = 0;
    d->video_stall_attempts = 0;
}

static void video_stall_stop(struct jr_display407 *d)
{
    d->video_stall_watch = 0;
    video_stall_clear(d);
    d->video_last_ms = 0;
}

static void video_stall_mark_frame(struct jr_display407 *d)
{
    if (!d->video_stall_enabled || !d->video_stall_watch) return;
    if (d->video_stalled) d->video_recoveries++;
    video_stall_clear(d);
    d->video_last_ms = idle_now(d);
}

int jr_display407_display_allowed(void *ctx)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active || !d->ops || !d->ops->display_allowed) return 0;
    if (!d->ops->display_allowed(d->ops->ctx)) return 0;
    d->display_owned = 1;
    d->generation++;
    clear_pending(d);
    clear_touch(d);
    video_stall_stop(d);
    if (d->idle_enabled) {
        d->idle_state = JR_DISPLAY407_IDLE_AWAKE;
        d->last_activity_ms = idle_now(d);
        backlight_set(d, normal_brightness(d));
    }
    return 1;
}

void jr_display407_display_restore(void *ctx)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active || !d->ops) return;
    d->display_owned = 0;
    d->generation++;
    clear_pending(d);
    clear_touch(d);
    video_stall_stop(d);
    if (d->idle_enabled) {
        d->idle_inhibited = 0;
        d->idle_state = JR_DISPLAY407_IDLE_AWAKE;
        d->last_activity_ms = idle_now(d);
        backlight_set(d, normal_brightness(d));
    }
    if (d->ops->flush) d->ops->flush(d->ops->ctx);
    d->ops->display_restore(d->ops->ctx);
}

int jr_display407_video_config(void *ctx, int width, int height, int fps,
                               const uint8_t *extra, size_t extra_length)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active || !d->display_owned || !d->ops ||
        width <= 0 || height <= 0 || fps <= 0 ||
        (!extra && extra_length)) return 0;
    d->width = (unsigned)width;
    d->height = (unsigned)height;
    d->fps = (unsigned)fps;
    d->generation++;
    d->pending_len = 0;
    d->pending_vcl = 0;
    clear_touch(d);
    if (extra && extra_length &&
        contains_start_code(extra, extra_length) &&
        !parse_stream(d, extra, extra_length, 0)) return 0;
    if (d->video_stall_enabled) {
        d->video_stall_watch = 1;
        video_stall_clear(d);
        d->video_last_ms = idle_now(d);
    } else {
        video_stall_stop(d);
    }
    return 1;
}

int jr_display407_video_frame(void *ctx, const uint8_t *data, size_t length)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active || !d->display_owned || !d->ops ||
        !d->width || !d->height || !data || !length) return 0;
    idle_activity(d);
    int ok = parse_stream(d, data, length, 1) ? 1 : 0;
    if (ok) video_stall_mark_frame(d);
    return ok;
}

void jr_display407_video_reset(void *ctx)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active) return;
    clear_pending(d);
    clear_touch(d);
    video_stall_stop(d);
    d->width = d->height = d->fps = 0;
    d->generation++;
    if (d->ops && d->ops->reset) d->ops->reset(d->ops->ctx);
}

void jr_display407_video_flush(void *ctx)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active) return;
    clear_pending(d);
    clear_touch(d);
    d->generation++;
    d->flush_count++;
    if (d->ops && d->ops->flush) d->ops->flush(d->ops->ctx);
}

int jr_display407_video_stall_update(struct jr_display407 *d)
{
    if (!d || !d->active || !d->ops) return -1;
    if (!d->video_stall_enabled) return 0;
    if (!d->display_owned || !d->video_stall_watch) return 0;
    uint32_t now = idle_now(d);
    if ((uint32_t)(now - d->video_last_ms) < d->video_stall_ms) return 0;
    if (!d->video_stalled) {
        d->video_stalled = 1;
        d->video_stall_attempts = 0;
        d->video_stalls++;
    }
    if (d->video_stall_attempts >= d->video_recovery_limit) return 0;
    d->video_stall_attempts++;
    d->video_recovery_attempts++;
    clear_pending(d);
    clear_touch(d);
    d->generation++;
    if (d->ops->reset) d->ops->reset(d->ops->ctx);
    if (d->ops->flush) d->ops->flush(d->ops->ctx);
    d->flush_count++;
    d->video_last_ms = now;
    return 1;
}

int jr_display407_poll(void *ctx, struct rhb_event *events, unsigned count)
{
    struct jr_display407 *d = ctx;
    if (!d || !d->active || !d->ops || !d->ops->touch_read) return -1;
    if (!events && count) return -1;
    if (!d->display_owned) return 0;
    for (unsigned i = 0; i < JR_DISPLAY407_TOUCH_QUEUE; i++) {
        uint16_t x = 0, y = 0;
        int pressed = 0;
        int rc = d->ops->touch_read(d->ops->ctx, &x, &y, &pressed);
        if (rc < 0) return -1;
        if (rc == 0) break;
        idle_activity(d);
        process_touch(d, x, y, pressed);
    }
    unsigned out = 0;
    while (out < count && d->touch_count) {
        const struct rhb_event *src = &d->touch_queue[d->touch_head];
        struct rhb_event *dst = &events[out++];
        dst->kind = src->kind;
        dst->phase = src->phase;
        dst->pointer = src->pointer;
        dst->x = src->x;
        dst->y = src->y;
        d->touch_head = (d->touch_head + 1) % JR_DISPLAY407_TOUCH_QUEUE;
        d->touch_count--;
    }
    return (int)out;
}
