#include "display_backend407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void copy_bytes(uint8_t *dst, const uint8_t *src, size_t n)
{
    for (size_t i = 0; i < n; i++) dst[i] = src[i];
}

/* Bitwise division avoids a libgcc helper in freestanding ARM builds. */
static uint32_t div_u32(uint32_t numerator, uint32_t denominator)
{
    if (!denominator) return 0;
    uint32_t quotient = 0, remainder = 0;
    for (unsigned i = 0; i < 32; i++) {
        uint32_t bit = 31u - i;
        remainder = (remainder << 1) | ((numerator >> bit) & 1u);
        if (remainder >= denominator) {
            remainder -= denominator;
            quotient |= 1u << bit;
        }
    }
    return quotient;
}

static int clip8(int v)
{
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

static int yuv_to_rgb565(int y, int u, int v, int full_range)
{
    int r, g, b;
    if (!full_range) {
        if (y < 16) y = 16;
        if (y > 235) y = 235;
        if (u < 16) u = 16;
        if (u > 240) u = 240;
        if (v < 16) v = 16;
        if (v > 240) v = 240;
        int c = y - 16;
        int d = u - 128;
        int e = v - 128;
        r = (298 * c + 409 * e + 128) >> 8;
        g = (298 * c - 100 * d - 208 * e + 128) >> 8;
        b = (298 * c + 516 * d + 128) >> 8;
    } else {
        int d = u - 128;
        int e = v - 128;
        r = y + ((359 * e + 128) >> 8);
        g = y - ((88 * d + 183 * e + 128) >> 8);
        b = y + ((454 * d + 128) >> 8);
    }
    r = clip8(r);
    g = clip8(g);
    b = clip8(b);
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

static int has_backlight(const struct jr_display_backend407 *d)
{
    return d && d->cfg.backlight_mask && d->cfg.backlight_max_duty;
}

static int has_ambient(const struct jr_display_backend407 *d)
{
    return d && d->cfg.adc_read &&
        d->cfg.ambient_raw_max > d->cfg.ambient_raw_min;
}

static uint32_t backend_now(struct jr_display_backend407 *d)
{
    if (!d || !d->cfg.time_ms) return 0;
    return d->cfg.time_ms(d->cfg.ctx);
}

static int valid_geometry(unsigned width, unsigned height)
{
    return width > 0 && height > 0 && width <= 16384 && height <= 16384;
}

static int display_configured(const struct jr_display_backend407_config *cfg)
{
    if (!cfg || !cfg->lcd_framebuffer || !valid_geometry(cfg->lcd_width,
                                                         cfg->lcd_height) ||
        !valid_geometry(cfg->max_width, cfg->max_height) ||
        cfg->max_width > cfg->lcd_width ||
        cfg->max_height > cfg->lcd_height ||
        cfg->lcd_stride < (size_t)cfg->lcd_width * 2u ||
        !cfg->rgb_scratch || !cfg->au_scratch || !cfg->au_scratch_size ||
        !cfg->decode_yuv420 || !cfg->touch_read_reg ||
        !cfg->touch_pressed_mask ||
        cfg->touch_x_max <= cfg->touch_x_min ||
        cfg->touch_y_max <= cfg->touch_y_min) return 0;
    if (cfg->rgb_scratch_size <
        (size_t)cfg->max_width * cfg->max_height * 2u) return 0;
    if (cfg->oem_backup &&
        cfg->oem_backup_size <
        (size_t)cfg->lcd_width * cfg->lcd_height * 2u) return 0;
    if (cfg->snapshot_reg_count > JR_DISPLAY_BACKEND407_SNAPSHOT_REGS)
        return 0;
    if (cfg->snapshot_reg_count && (!cfg->read32 || !cfg->write32))
        return 0;
    int backlight = cfg->backlight_reg || cfg->backlight_mask ||
        cfg->backlight_shift || cfg->backlight_max_duty;
    if (backlight) {
        if (!cfg->read32 || !cfg->write32 || !cfg->backlight_mask ||
            !cfg->backlight_max_duty || cfg->backlight_shift >= 32 ||
            cfg->backlight_max_duty > 4000000u ||
            cfg->backlight_max_duty >
                (cfg->backlight_mask >> cfg->backlight_shift) ||
            !jr_display407_idle_config_valid(cfg->backlight_normal,
                                             cfg->backlight_dim,
                                             cfg->idle_dim_ms,
                                             cfg->idle_off_ms)) return 0;
    }
    int ambient = cfg->adc_read || cfg->ambient_raw_min ||
        cfg->ambient_raw_max || cfg->ambient_min || cfg->ambient_max;
    if (ambient) {
        if (!cfg->adc_read ||
            cfg->ambient_raw_max <= cfg->ambient_raw_min ||
            !jr_display407_ambient_config_valid(cfg->ambient_min,
                                                cfg->ambient_max)) return 0;
    }
    int stall = cfg->video_stall_ms || cfg->video_recovery_limit;
    if (stall && (!cfg->video_stall_ms || !cfg->video_recovery_limit ||
                  cfg->video_recovery_limit > 32)) return 0;
    return 1;
}

int jr_display_backend407_init(struct jr_display_backend407 *d,
                               const struct jr_display_backend407_config *cfg)
{
    if (!d || !display_configured(cfg)) return -1;
    clear_bytes(d, sizeof *d);
    d->cfg = *cfg;
    struct jr_display407_ops *o = &d->ops;
    clear_bytes(o, sizeof *o);
    o->ctx = d;
    o->display_allowed = jr_display_backend407_display_allowed;
    o->display_restore = jr_display_backend407_display_restore;
    o->decode = jr_display_backend407_decode;
    o->present_rgb565 = jr_display_backend407_present_rgb565;
    o->touch_read = jr_display_backend407_touch_read;
    o->touch_x_min = cfg->touch_x_min;
    o->touch_x_max = cfg->touch_x_max;
    o->touch_y_min = cfg->touch_y_min;
    o->touch_y_max = cfg->touch_y_max;
    o->swap_xy = cfg->swap_xy ? 1 : 0;
    o->invert_x = cfg->invert_x ? 1 : 0;
    o->invert_y = cfg->invert_y ? 1 : 0;
    o->reset = jr_display_backend407_video_reset;
    o->flush = jr_display_backend407_video_flush;
    o->au_scratch = cfg->au_scratch;
    o->au_scratch_size = cfg->au_scratch_size;
    if (has_backlight(d)) {
        o->backlight = jr_display_backend407_backlight;
        o->backlight_normal = cfg->backlight_normal;
        o->backlight_dim = cfg->backlight_dim;
        o->idle_dim_ms = cfg->idle_dim_ms;
        o->idle_off_ms = cfg->idle_off_ms;
    }
    if (cfg->time_ms) o->time_ms = jr_display_backend407_time_ms;
    if (has_ambient(d)) {
        o->ambient_read = jr_display_backend407_ambient_read;
        o->ambient_min = cfg->ambient_min;
        o->ambient_max = cfg->ambient_max;
    }
    o->video_stall_ms = cfg->video_stall_ms;
    o->video_recovery_limit = cfg->video_recovery_limit;
    d->active = 1;
    d->initialized = 1;
    return 0;
}

const struct jr_display407_ops *jr_display_backend407_ops(
    struct jr_display_backend407 *d)
{
    return d && d->initialized ? &d->ops : NULL;
}

const struct jr_display_backend407_stats *jr_display_backend407_stats(
    const struct jr_display_backend407 *d)
{
    return d && d->initialized ? &d->stats : NULL;
}

int jr_display_backend407_active(const struct jr_display_backend407 *d)
{
    return d && d->initialized && d->active;
}

int jr_display_backend407_owned(const struct jr_display_backend407 *d)
{
    return d && d->initialized && d->owned;
}

static void snapshot_framebuffer(struct jr_display_backend407 *d)
{
    if (!d->cfg.oem_backup) return;
    for (unsigned y = 0; y < d->cfg.lcd_height; y++) {
        const uint8_t *src = d->cfg.lcd_framebuffer +
            (size_t)y * d->cfg.lcd_stride;
        uint8_t *dst = d->cfg.oem_backup +
            (size_t)y * d->cfg.lcd_width * 2u;
        copy_bytes(dst, src, (size_t)d->cfg.lcd_width * 2u);
    }
}

static void restore_framebuffer(struct jr_display_backend407 *d)
{
    if (!d->cfg.oem_backup) return;
    for (unsigned y = 0; y < d->cfg.lcd_height; y++) {
        uint8_t *dst = d->cfg.lcd_framebuffer +
            (size_t)y * d->cfg.lcd_stride;
        const uint8_t *src = d->cfg.oem_backup +
            (size_t)y * d->cfg.lcd_width * 2u;
        copy_bytes(dst, src, (size_t)d->cfg.lcd_width * 2u);
    }
}

int jr_display_backend407_display_allowed(void *ctx)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active) return 0;
    if (d->owned) return 1;
    const struct jr_display_backend407_config *cfg = &d->cfg;
    if (cfg->panel_acquire && !cfg->panel_acquire(cfg->ctx)) {
        d->stats.acquire_failures++;
        return 0;
    }
    unsigned count = 0;
    int ok = 1;
    for (unsigned i = 0; i < cfg->snapshot_reg_count; i++) {
        if (!cfg->read32 ||
            !cfg->read32(cfg->ctx, cfg->snapshot_regs[i],
                         &d->saved_regs[i])) {
            ok = 0;
            break;
        }
        count++;
    }
    if (ok && has_backlight(d)) {
        if (!cfg->read32 ||
            !cfg->read32(cfg->ctx, cfg->backlight_reg,
                         &d->saved_backlight)) ok = 0;
    }
    if (!ok) {
        if (cfg->panel_release) cfg->panel_release(cfg->ctx);
        d->stats.acquire_failures++;
        return 0;
    }
    d->saved_reg_count = count;
    d->saved_backlight_valid = has_backlight(d) ? 1 : 0;
    snapshot_framebuffer(d);
    d->owned = 1;
    d->have_present_time = 0;
    d->last_touch_down = 0;
    d->stats.acquire_count++;
    return 1;
}

void jr_display_backend407_display_restore(void *ctx)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !d->owned) return;
    const struct jr_display_backend407_config *cfg = &d->cfg;
    uint32_t errors = 0;
    for (unsigned i = 0; i < d->saved_reg_count; i++) {
        if (!cfg->write32 ||
            !cfg->write32(cfg->ctx, cfg->snapshot_regs[i],
                          d->saved_regs[i])) errors++;
    }
    if (d->saved_backlight_valid) {
        if (!cfg->write32 ||
            !cfg->write32(cfg->ctx, cfg->backlight_reg,
                          d->saved_backlight)) errors++;
    }
    if (cfg->oem_backup) {
        restore_framebuffer(d);
        if (cfg->lcd_flush &&
            !cfg->lcd_flush(cfg->ctx, 0, 0, cfg->lcd_width,
                            cfg->lcd_height)) errors++;
    }
    if (cfg->panel_release) cfg->panel_release(cfg->ctx);
    d->owned = 0;
    d->saved_reg_count = 0;
    d->saved_backlight_valid = 0;
    d->have_present_time = 0;
    d->last_touch_down = 0;
    d->stats.restore_count++;
    d->stats.restore_errors += errors;
}

static int convert_yuv420(struct jr_display_backend407 *d,
                          const struct jr_display_backend407_yuv420 *frame,
                          unsigned width, unsigned height)
{
    if (!frame->y || !frame->u || !frame->v) return 0;
    if (frame->width != width || frame->height != height) return 0;
    if (frame->stride_y < width) return 0;
    unsigned chroma_width = (width + 1u) >> 1;
    if (frame->stride_uv < chroma_width) return 0;
    if ((size_t)width * height * 2u > d->cfg.rgb_scratch_size) return 0;
    uint8_t *dst = d->cfg.rgb_scratch;
    for (unsigned y = 0; y < height; y++) {
        const uint8_t *row_y = frame->y + (size_t)y * frame->stride_y;
        const uint8_t *row_u = frame->u +
            (size_t)(y >> 1) * frame->stride_uv;
        const uint8_t *row_v = frame->v +
            (size_t)(y >> 1) * frame->stride_uv;
        for (unsigned x = 0; x < width; x++) {
            int rgb = yuv_to_rgb565(row_y[x], row_u[x >> 1],
                                    row_v[x >> 1], frame->full_range);
            *dst++ = (uint8_t)(rgb & 0xff);
            *dst++ = (uint8_t)(rgb >> 8);
        }
    }
    return 1;
}

int jr_display_backend407_decode(void *ctx, const uint8_t *au, size_t len,
                                 unsigned width, unsigned height,
                                 const uint8_t **rgb, unsigned *ow,
                                 unsigned *oh)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !rgb || !ow || !oh ||
        !au || !len || !width || !height) return 0;
    if (width > d->cfg.max_width || height > d->cfg.max_height ||
        width > d->cfg.lcd_width || height > d->cfg.lcd_height) {
        d->stats.convert_failures++;
        return 0;
    }
    uint32_t start = backend_now(d);
    struct jr_display_backend407_yuv420 frame;
    clear_bytes(&frame, sizeof frame);
    d->stats.decoder_calls++;
    int rc = d->cfg.decode_yuv420(d->cfg.ctx, au, len, width, height, &frame);
    if (rc != 1) {
        d->stats.decoder_failures++;
        return 0;
    }
    if (!convert_yuv420(d, &frame, width, height)) {
        d->stats.convert_failures++;
        return 0;
    }
    uint32_t end = backend_now(d);
    uint32_t elapsed = end - start;
    d->stats.convert_calls++;
    d->stats.last_decode_ms = elapsed;
    if (elapsed > d->stats.max_decode_ms)
        d->stats.max_decode_ms = elapsed;
    d->stats.last_width = width;
    d->stats.last_height = height;
    *rgb = d->cfg.rgb_scratch;
    *ow = width;
    *oh = height;
    return 1;
}

int jr_display_backend407_present_rgb565(void *ctx, const uint8_t *pixels,
                                         unsigned width, unsigned height)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !d->owned || !pixels ||
        !valid_geometry(width, height)) {
        if (d && d->initialized) d->stats.present_failures++;
        return 0;
    }
    const struct jr_display_backend407_config *cfg = &d->cfg;
    if (width > cfg->lcd_width || height > cfg->lcd_height) {
        d->stats.present_failures++;
        return 0;
    }
    uint32_t start = backend_now(d);
    for (unsigned y = 0; y < height; y++) {
        uint8_t *dst = cfg->lcd_framebuffer + (size_t)y * cfg->lcd_stride;
        const uint8_t *src = pixels + (size_t)y * width * 2u;
        if (cfg->lcd_big_endian_pixels) {
            for (unsigned x = 0; x < width; x++) {
                dst[x * 2u] = src[x * 2u + 1u];
                dst[x * 2u + 1u] = src[x * 2u];
            }
        } else {
            copy_bytes(dst, src, (size_t)width * 2u);
        }
    }
    if (cfg->lcd_flush &&
        !cfg->lcd_flush(cfg->ctx, 0, 0, width, height)) {
        d->stats.present_failures++;
        return 0;
    }
    uint32_t end = backend_now(d);
    uint32_t elapsed = end - start;
    d->stats.present_calls++;
    d->stats.last_present_ms = elapsed;
    if (elapsed > d->stats.max_present_ms)
        d->stats.max_present_ms = elapsed;
    d->stats.total_present_ms += elapsed;
    if (d->have_present_time) {
        uint32_t interval = end - d->last_present_time;
        d->stats.last_frame_interval_ms = interval;
        if (interval > d->stats.max_frame_interval_ms)
            d->stats.max_frame_interval_ms = interval;
    }
    d->have_present_time = 1;
    d->last_present_time = end;
    d->stats.last_width = width;
    d->stats.last_height = height;
    return 1;
}

int jr_display_backend407_touch_read(void *ctx, uint16_t *x, uint16_t *y,
                                     int *pressed)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !x || !y || !pressed)
        return -1;
    const struct jr_display_backend407_config *cfg = &d->cfg;
    uint16_t status = 0;
    if (!cfg->touch_read_reg ||
        !cfg->touch_read_reg(cfg->ctx, cfg->touch_status_reg, &status)) {
        d->stats.touch_errors++;
        return -1;
    }
    int raw = (status & cfg->touch_pressed_mask) ? 1 : 0;
    int down = cfg->touch_pressed_active_low ? !raw : raw;
    if (!down) {
        if (!d->last_touch_down) return 0;
        d->last_touch_down = 0;
        *x = d->last_touch_x;
        *y = d->last_touch_y;
        *pressed = 0;
        d->stats.touch_reads++;
        return 1;
    }
    uint16_t raw_x = 0, raw_y = 0;
    if (!cfg->touch_read_reg(cfg->ctx, cfg->touch_x_reg, &raw_x) ||
        !cfg->touch_read_reg(cfg->ctx, cfg->touch_y_reg, &raw_y)) {
        d->stats.touch_errors++;
        return -1;
    }
    if (cfg->touch_x_mask) raw_x &= cfg->touch_x_mask;
    if (cfg->touch_y_mask) raw_y &= cfg->touch_y_mask;
    if (!d->last_touch_down) d->stats.touch_presses++;
    d->last_touch_down = 1;
    d->last_touch_x = raw_x;
    d->last_touch_y = raw_y;
    d->stats.touch_reads++;
    *x = raw_x;
    *y = raw_y;
    *pressed = 1;
    return 1;
}

void jr_display_backend407_video_reset(void *ctx)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized) return;
    if (d->cfg.decoder_reset) d->cfg.decoder_reset(d->cfg.ctx);
    d->have_present_time = 0;
    d->last_touch_down = 0;
}

void jr_display_backend407_video_flush(void *ctx)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized) return;
    if (d->cfg.decoder_flush) d->cfg.decoder_flush(d->cfg.ctx);
    d->have_present_time = 0;
    d->last_touch_down = 0;
}

int jr_display_backend407_backlight(void *ctx, unsigned level)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !has_backlight(d)) return 0;
    if (level > 1000) {
        d->stats.backlight_errors++;
        return 0;
    }
    const struct jr_display_backend407_config *cfg = &d->cfg;
    uint32_t current = 0;
    if (!cfg->read32 || !cfg->read32(cfg->ctx, cfg->backlight_reg,
                                     &current)) {
        d->stats.backlight_errors++;
        return 0;
    }
    uint32_t duty = div_u32(cfg->backlight_max_duty * level, 1000u);
    uint32_t field = (duty << cfg->backlight_shift) & cfg->backlight_mask;
    uint32_t value = (current & ~cfg->backlight_mask) | field;
    if (!cfg->write32 ||
        !cfg->write32(cfg->ctx, cfg->backlight_reg, value)) {
        d->stats.backlight_errors++;
        return 0;
    }
    d->stats.backlight_writes++;
    return 1;
}

uint32_t jr_display_backend407_time_ms(void *ctx)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized) return 0;
    return backend_now(d);
}

int jr_display_backend407_ambient_read(void *ctx, unsigned *level)
{
    struct jr_display_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !level || !has_ambient(d))
        return 0;
    const struct jr_display_backend407_config *cfg = &d->cfg;
    uint16_t raw = 0;
    if (!cfg->adc_read ||
        !cfg->adc_read(cfg->ctx, cfg->ambient_channel, &raw)) {
        d->stats.ambient_errors++;
        return 0;
    }
    d->stats.ambient_reads++;
    if (raw <= cfg->ambient_raw_min) {
        *level = 0;
        return 1;
    }
    if (raw >= cfg->ambient_raw_max) {
        *level = 1000;
        return 1;
    }
    uint32_t span = (uint32_t)cfg->ambient_raw_max -
        cfg->ambient_raw_min;
    uint32_t scaled = div_u32((uint32_t)(raw - cfg->ambient_raw_min) *
                              1000u, span);
    if (scaled > 1000) scaled = 1000;
    *level = scaled;
    return 1;
}

void jr_display_backend407_shutdown(struct jr_display_backend407 *d)
{
    if (!d || !d->initialized || !d->active) return;
    if (d->owned) jr_display_backend407_display_restore(d);
    d->active = 0;
}
