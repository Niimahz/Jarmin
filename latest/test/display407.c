#include "../usb/display407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

struct sample {
    uint16_t x, y;
    int pressed;
};

struct fake {
    int allow;
    int restore_calls, flush_calls, reset_calls;
    int restore_in_decode;
    int decode_result, decode_calls;
    unsigned out_w, out_h;
    unsigned char first_au[256];
    size_t first_au_len;
    unsigned char last_au[256];
    size_t last_au_len;
    unsigned char pixels[64];
    int present_calls, present_result;
    const uint8_t *present_pixels;
    unsigned present_w, present_h;
    struct sample samples[32];
    unsigned sample_count, sample_pos;
    int touch_error_at;
    unsigned touch_reads;
    int backlight_calls, backlight_fail;
    unsigned backlight_value;
    unsigned backlight_log[32], backlight_log_count;
    uint32_t now;
    unsigned ambient_level;
    int ambient_fail, ambient_calls;
    struct jr_display407 *dev;
};

struct env {
    struct jr_display407 d;
    struct fake f;
    struct jr_display407_ops ops;
    uint8_t scratch[512];
};

static struct env e;

static int cb_display_allowed(void *ctx)
{
    struct fake *f = ctx;
    return f->allow;
}

static void cb_display_restore(void *ctx)
{
    struct fake *f = ctx;
    f->restore_calls++;
}

static int cb_decode(void *ctx, const uint8_t *au, size_t len,
                     unsigned width, unsigned height, const uint8_t **rgb,
                     unsigned *ow, unsigned *oh)
{
    struct fake *f = ctx;
    f->decode_calls++;
    assert(au && len && len <= sizeof f->last_au);
    if (f->decode_calls == 1) {
        memcpy(f->first_au, au, len);
        f->first_au_len = len;
    }
    memcpy(f->last_au, au, len);
    f->last_au_len = len;
    assert(width > 0 && height > 0);
    if (f->restore_in_decode) {
        jr_display407_display_restore(f->dev);
        f->restore_in_decode = 0;
    }
    if (!f->decode_result) return 0;
    *rgb = f->pixels;
    *ow = f->out_w ? f->out_w : width;
    *oh = f->out_h ? f->out_h : height;
    return 1;
}

static int cb_present(void *ctx, const uint8_t *pixels, unsigned width,
                      unsigned height)
{
    struct fake *f = ctx;
    f->present_calls++;
    f->present_pixels = pixels;
    f->present_w = width;
    f->present_h = height;
    return f->present_result;
}

static int cb_touch(void *ctx, uint16_t *x, uint16_t *y, int *pressed)
{
    struct fake *f = ctx;
    f->touch_reads++;
    if (f->touch_error_at >= 0 &&
        f->sample_pos == (unsigned)f->touch_error_at) return -1;
    if (f->sample_pos >= f->sample_count) return 0;
    const struct sample *s = &f->samples[f->sample_pos++];
    *x = s->x;
    *y = s->y;
    *pressed = s->pressed;
    return 1;
}

static void cb_flush(void *ctx)
{
    struct fake *f = ctx;
    f->flush_calls++;
}

static void cb_reset(void *ctx)
{
    struct fake *f = ctx;
    f->reset_calls++;
}

static int cb_backlight(void *ctx, unsigned level)
{
    struct fake *f = ctx;
    f->backlight_calls++;
    if (f->backlight_fail) return 0;
    f->backlight_value = level;
    if (f->backlight_log_count < 32)
        f->backlight_log[f->backlight_log_count++] = level;
    return 1;
}

static uint32_t cb_time(void *ctx)
{
    struct fake *f = ctx;
    return f->now;
}

static int cb_ambient(void *ctx, unsigned *level)
{
    struct fake *f = ctx;
    f->ambient_calls++;
    if (!f->ambient_fail) *level = f->ambient_level;
    return f->ambient_fail ? 0 : 1;
}

static void fill_ops(struct env *v, int invert_x, int invert_y, int swap_xy,
                     size_t scratch_size)
{
    memset(v, 0, sizeof *v);
    struct jr_display407_ops *o = &v->ops;
    o->ctx = &v->f;
    o->display_allowed = cb_display_allowed;
    o->display_restore = cb_display_restore;
    o->decode = cb_decode;
    o->present_rgb565 = cb_present;
    o->touch_read = cb_touch;
    o->touch_x_min = 0;
    o->touch_x_max = 1000;
    o->touch_y_min = 0;
    o->touch_y_max = 2000;
    o->swap_xy = swap_xy;
    o->invert_x = invert_x;
    o->invert_y = invert_y;
    o->reset = cb_reset;
    o->flush = cb_flush;
    o->au_scratch = v->scratch;
    o->au_scratch_size = scratch_size ? scratch_size : sizeof v->scratch;
    v->f.allow = 1;
    v->f.decode_result = 1;
    v->f.present_result = 1;
    v->f.touch_error_at = -1;
    v->f.dev = &v->d;
}

static void setup(struct env *v)
{
    fill_ops(v, 0, 0, 0, 0);
    assert(jr_display407_init(&v->d, &v->ops) == 0);
    assert(jr_display407_display_allowed(&v->d) == 1);
    assert(jr_display407_video_config(&v->d, 320, 240, 30, NULL, 0) == 1);
}

static void add_sample(struct env *v, uint16_t x, uint16_t y, int pressed)
{
    assert(v->f.sample_count < sizeof v->f.samples / sizeof v->f.samples[0]);
    struct sample *s = &v->f.samples[v->f.sample_count++];
    s->x = x;
    s->y = y;
    s->pressed = pressed;
}

static size_t put_nal(uint8_t *dst, size_t at, const uint8_t *nal, size_t len)
{
    dst[at++] = 0;
    dst[at++] = 0;
    dst[at++] = 0;
    dst[at++] = 1;
    memcpy(dst + at, nal, len);
    return at + len;
}

static int nearf(float a, float b)
{
    float d = a - b;
    if (d < 0) d = -d;
    return d < 0.0001f;
}

static const uint8_t sps[] = {0x67, 0x42, 0x00, 0x1f};
static const uint8_t pps[] = {0x68, 0xce, 0x3c, 0x80};
static const uint8_t idr[] = {0x65, 0x88, 0x84, 0x01};
static const uint8_t idr_cont[] = {0x65, 0x00, 0x11};
static const uint8_t pslice[] = {0x41, 0x9a, 0x22};
static const uint8_t aud[] = {0x09, 0xf0};

static void test_init(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    assert(jr_display407_init(NULL, &v.ops) < 0);
    assert(jr_display407_init(&v.d, NULL) < 0);
    struct jr_display407_ops bad = v.ops;
    bad.display_allowed = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.display_restore = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.decode = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.present_rgb565 = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.touch_read = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.au_scratch = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.au_scratch_size = 0;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.touch_x_max = bad.touch_x_min;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.touch_y_max = bad.touch_y_min;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.backlight_normal = 1000;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.backlight = cb_backlight;
    bad.backlight_normal = 1000;
    bad.backlight_dim = 250;
    bad.idle_dim_ms = 1000;
    bad.idle_off_ms = 2000;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad.time_ms = cb_time;
    bad.backlight_normal = 0;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad.backlight_normal = 1000;
    bad.backlight_dim = 1000;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad.backlight_dim = 250;
    bad.idle_off_ms = 1000;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad.idle_off_ms = 2000;
    assert(jr_display407_init(&v.d, &bad) == 0);
    assert(v.d.idle_enabled && v.d.idle_state == JR_DISPLAY407_IDLE_AWAKE &&
           v.d.backlight_level == 1000);
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(v.d.active && v.d.ops == &v.ops && v.d.scratch == v.scratch &&
           v.d.scratch_capacity == sizeof v.scratch);
    assert(!v.d.display_owned && v.d.generation == 0 &&
           v.d.width == 0 && v.d.height == 0 && v.d.fps == 0);
}

static void test_ownership_config(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 0);
    assert(jr_display407_video_frame(&v.d, idr, sizeof idr) == 0);
    struct rhb_event ev;
    assert(jr_display407_poll(&v.d, &ev, 1) == 0 && v.f.touch_reads == 0);
    assert(jr_display407_poll(NULL, &ev, 1) == -1);
    assert(jr_display407_poll(&v.d, NULL, 1) == -1);

    v.f.allow = 0;
    assert(jr_display407_display_allowed(&v.d) == 0);
    assert(!v.d.display_owned);
    v.f.allow = 1;
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.d.display_owned && v.d.generation == 1);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.d.generation == 2);

    assert(jr_display407_video_config(&v.d, 0, 240, 30, NULL, 0) == 0);
    assert(jr_display407_video_config(&v.d, 320, 0, 30, NULL, 0) == 0);
    assert(jr_display407_video_config(&v.d, 320, 240, 0, NULL, 0) == 0);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 4) == 0);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);
    assert(v.d.width == 320 && v.d.height == 240 && v.d.fps == 30);
    assert(v.d.generation == 3);
    assert(jr_display407_video_frame(&v.d, NULL, 4) == 0);
    assert(jr_display407_video_frame(&v.d, idr, 0) == 0);
    assert(jr_display407_poll(&v.d, NULL, 0) == 0);
    assert(jr_display407_poll(NULL, NULL, 0) == -1);
}

static void test_annexb_aus(void)
{
    setup(&e);
    uint8_t extra[64];
    size_t n = 0;
    n = put_nal(extra, n, sps, sizeof sps);
    n = put_nal(extra, n, pps, sizeof pps);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, extra, n) == 1);
    assert(e.d.pending_len == (4 + sizeof sps) + (4 + sizeof pps));
    assert(e.d.pending_vcl == 0);

    uint8_t frame[64];
    size_t fn = put_nal(frame, 0, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, fn) == 1);
    assert(e.f.decode_calls == 1);
    size_t expect = (4 + sizeof sps) + (4 + sizeof pps) +
        (4 + sizeof idr);
    assert(e.f.last_au_len == expect);
    assert(!memcmp(e.f.last_au, extra, n));
    assert(!memcmp(e.f.last_au + n, frame, fn));
    assert(e.f.present_calls == 1 && e.f.present_pixels == e.f.pixels);
    assert(e.f.present_w == 320 && e.f.present_h == 240);
    assert(e.d.frames_presented == 1 && e.d.frames_dropped == 0);
    assert(e.d.pending_len == 0 && e.d.pending_vcl == 0);

    setup(&e);
    uint8_t stream[128];
    n = 0;
    n = put_nal(stream, n, aud, sizeof aud);
    n = put_nal(stream, n, sps, sizeof sps);
    n = put_nal(stream, n, pps, sizeof pps);
    n = put_nal(stream, n, idr, sizeof idr);
    n = put_nal(stream, n, idr_cont, sizeof idr_cont);
    n = put_nal(stream, n, aud, sizeof aud);
    n = put_nal(stream, n, pslice, sizeof pslice);
    assert(jr_display407_video_frame(&e.d, stream, n) == 1);
    assert(e.f.decode_calls == 2);
    assert(e.f.present_calls == 2);
    size_t au1 = (4 + sizeof sps) + (4 + sizeof pps) +
        (4 + sizeof idr) + (4 + sizeof idr_cont);
    assert(e.f.first_au_len == au1);
    assert(e.f.first_au[4] == 0x67);
    assert(e.f.first_au[au1 - sizeof idr_cont] == 0x65);
    assert(e.f.last_au_len == 4 + sizeof pslice);
    assert(e.f.last_au[4] == 0x41);
    assert(e.d.frames_presented == 2);

    setup(&e);
    uint8_t raw[8] = {0x65, 0x88, 0x01, 0x02};
    assert(jr_display407_video_frame(&e.d, raw, 4) == 1);
    assert(e.f.decode_calls == 1 && e.f.last_au_len == 8);
    assert(e.f.last_au[0] == 0 && e.f.last_au[1] == 0 &&
           e.f.last_au[2] == 0 && e.f.last_au[3] == 1);
    assert(!memcmp(e.f.last_au + 4, raw, 4));

    uint8_t forbidden[4] = {0xe5, 0x88, 0x01, 0x02};
    assert(jr_display407_video_frame(&e.d, forbidden, 4) == 0);
    assert(e.f.decode_calls == 1);
    assert(e.d.frames_dropped == 0);
    assert(e.d.pending_len == 0 && e.d.pending_vcl == 0);

    uint8_t avcc[4] = {1, 0x42, 0x00, 0x1f};
    assert(jr_display407_video_config(&e.d, 320, 240, 30, avcc, sizeof avcc) == 1);
    assert(e.d.pending_len == 0 && e.d.pending_vcl == 0);
}

static void test_decode_failures(void)
{
    setup(&e);
    e.f.decode_result = 0;
    uint8_t frame[16];
    size_t n = put_nal(frame, 0, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, n) == 0);
    assert(e.f.present_calls == 0 && e.d.frames_dropped == 1);
    assert(e.d.frames_presented == 0);

    setup(&e);
    e.f.out_w = 640;
    n = put_nal(frame, 0, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, n) == 0);
    assert(e.f.present_calls == 0 && e.d.frames_dropped == 1);

    setup(&e);
    e.f.present_result = 0;
    n = put_nal(frame, 0, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, n) == 0);
    assert(e.f.present_calls == 1 && e.d.frames_dropped == 1);

    setup(&e);
    e.f.restore_in_decode = 1;
    n = put_nal(frame, 0, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, n) == 0);
    assert(e.f.present_calls == 0);
    assert(e.d.frames_dropped == 1);
    assert(!e.d.display_owned);
    assert(e.f.restore_calls == 1 && e.f.flush_calls == 1);
}

static void test_scratch_limit(void)
{
    fill_ops(&e, 0, 0, 0, 16);
    assert(jr_display407_init(&e.d, &e.ops) == 0);
    assert(jr_display407_display_allowed(&e.d) == 1);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, NULL, 0) == 1);
    uint8_t frame[64];
    size_t n = 0;
    n = put_nal(frame, n, sps, sizeof sps);
    n = put_nal(frame, n, pps, sizeof pps);
    n = put_nal(frame, n, idr, sizeof idr);
    assert(jr_display407_video_frame(&e.d, frame, n) == 0);
    assert(e.f.decode_calls == 0 && e.d.frames_dropped == 0);
    assert(e.d.pending_len == 16 && e.d.pending_vcl == 0);
}

static void queue_two_events(void)
{
    add_sample(&e, 250, 500, 1);
    add_sample(&e, 500, 1000, 1);
    assert(jr_display407_poll(&e.d, NULL, 0) == 0);
    assert(e.d.touch_count == 2);
}

static void test_flush_restore_reset(void)
{
    setup(&e);
    uint8_t extra[32];
    size_t n = 0;
    n = put_nal(extra, n, sps, sizeof sps);
    n = put_nal(extra, n, idr, sizeof idr);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, extra, n) == 1);
    assert(e.d.pending_len == n && e.d.pending_vcl == 1);
    queue_two_events();
    uint32_t gen = e.d.generation;
    jr_display407_video_flush(&e.d);
    assert(e.d.pending_len == 0 && e.d.pending_vcl == 0);
    assert(e.d.touch_count == 0 && e.d.touch_down == 0);
    assert(e.d.frames_dropped == 1 && e.d.touches_dropped == 2);
    assert(e.d.generation == gen + 1 && e.d.flush_count == 1);
    assert(e.f.flush_calls == 1 && e.f.restore_calls == 0);
    struct rhb_event ev;
    unsigned reads = e.f.touch_reads;
    assert(jr_display407_poll(&e.d, &ev, 1) == 0);
    assert(e.f.touch_reads == reads + 1);

    setup(&e);
    n = 0;
    n = put_nal(extra, n, sps, sizeof sps);
    n = put_nal(extra, n, idr, sizeof idr);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, extra, n) == 1);
    queue_two_events();
    gen = e.d.generation;
    jr_display407_display_restore(&e.d);
    assert(!e.d.display_owned);
    assert(e.f.restore_calls == 1 && e.f.flush_calls == 1);
    assert(e.d.pending_len == 0 && e.d.touch_count == 0);
    assert(e.d.frames_dropped == 1 && e.d.touches_dropped == 2);
    assert(e.d.generation == gen + 1);
    reads = e.f.touch_reads;
    assert(jr_display407_poll(&e.d, &ev, 1) == 0);
    assert(e.f.touch_reads == reads);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, NULL, 0) == 0);
    assert(jr_display407_video_frame(&e.d, extra, n) == 0);

    setup(&e);
    n = 0;
    n = put_nal(extra, n, sps, sizeof sps);
    n = put_nal(extra, n, idr, sizeof idr);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, extra, n) == 1);
    queue_two_events();
    gen = e.d.generation;
    jr_display407_video_reset(&e.d);
    assert(e.d.width == 0 && e.d.height == 0 && e.d.fps == 0);
    assert(e.d.pending_len == 0 && e.d.touch_count == 0);
    assert(e.d.frames_dropped == 1 && e.d.touches_dropped == 2);
    assert(e.d.generation == gen + 1 && e.f.reset_calls == 1);
    assert(jr_display407_video_frame(&e.d, extra, n) == 0);

    setup(&e);
    n = 0;
    n = put_nal(extra, n, sps, sizeof sps);
    n = put_nal(extra, n, idr, sizeof idr);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, extra, n) == 1);
    queue_two_events();
    gen = e.d.generation;
    assert(jr_display407_display_allowed(&e.d) == 1);
    assert(e.d.pending_len == 0 && e.d.touch_count == 0);
    assert(e.d.frames_dropped == 1 && e.d.touches_dropped == 2);
    assert(e.d.generation == gen + 1 && e.d.display_owned);
}

static void test_touch_calibration(void)
{
    setup(&e);
    add_sample(&e, 250, 500, 1);
    add_sample(&e, 250, 500, 1);
    add_sample(&e, 500, 1000, 1);
    add_sample(&e, 500, 1000, 0);
    add_sample(&e, 0, 0, 0);
    add_sample(&e, 0, 0, 1);
    add_sample(&e, 2000, 2000, 1);
    add_sample(&e, 2000, 2000, 0);
    struct rhb_event ev[8];
    memset(ev, 0, sizeof ev);
    assert(jr_display407_poll(&e.d, ev, 8) == 6);
    assert(ev[0].kind == JR_DISPLAY407_TOUCH_KIND &&
           ev[0].phase == JR_DISPLAY407_PHASE_DOWN &&
           ev[0].pointer == 0 && ev[0].x == 0.25f && ev[0].y == 0.25f);
    assert(ev[1].phase == JR_DISPLAY407_PHASE_MOVE &&
           ev[1].x == 0.5f && ev[1].y == 0.5f);
    assert(ev[2].phase == JR_DISPLAY407_PHASE_UP &&
           ev[2].x == 0.5f && ev[2].y == 0.5f);
    assert(ev[3].phase == JR_DISPLAY407_PHASE_DOWN &&
           ev[3].x == 0.0f && ev[3].y == 0.0f);
    assert(ev[4].phase == JR_DISPLAY407_PHASE_MOVE &&
           ev[4].x == 1.0f && ev[4].y == 1.0f);
    assert(ev[5].phase == JR_DISPLAY407_PHASE_UP &&
           ev[5].x == 1.0f && ev[5].y == 1.0f);
    assert(!e.d.touch_down);
    assert(e.d.touch_events == 6 && e.d.touches_dropped == 0);
    assert(jr_display407_poll(&e.d, ev, 8) == 0);

    fill_ops(&e, 1, 1, 1, 0);
    assert(jr_display407_init(&e.d, &e.ops) == 0);
    assert(jr_display407_display_allowed(&e.d) == 1);
    assert(jr_display407_video_config(&e.d, 320, 240, 30, NULL, 0) == 1);
    add_sample(&e, 250, 1500, 1);
    assert(jr_display407_poll(&e.d, ev, 1) == 1);
    assert(ev[0].phase == JR_DISPLAY407_PHASE_DOWN &&
           ev[0].x == 0.25f && ev[0].y == 0.75f);
}

static void test_touch_queue_and_errors(void)
{
    setup(&e);
    for (unsigned i = 0; i < 12; i++)
        add_sample(&e, (uint16_t)(i * 50), 0, 1);
    assert(jr_display407_poll(&e.d, NULL, 0) == 0);
    assert(e.d.touch_count == 8);
    assert(jr_display407_poll(&e.d, NULL, 0) == 0);
    assert(e.d.touch_count == 8);
    assert(e.d.touches_dropped == 4 && e.d.touch_events == 8);
    struct rhb_event ev[16];
    assert(jr_display407_poll(&e.d, ev, 16) == 8);
    assert(ev[0].phase == JR_DISPLAY407_PHASE_DOWN && ev[0].x == 0.0f);
    assert(ev[1].phase == JR_DISPLAY407_PHASE_MOVE && nearf(ev[1].x, 0.05f));
    assert(ev[7].phase == JR_DISPLAY407_PHASE_MOVE && nearf(ev[7].x, 0.35f));
    assert(jr_display407_poll(&e.d, ev, 16) == 0);

    setup(&e);
    for (unsigned i = 0; i < 10; i++)
        add_sample(&e, (uint16_t)(i * 50), 0, 1);
    assert(jr_display407_poll(&e.d, ev, 16) == 8);
    assert(ev[0].phase == JR_DISPLAY407_PHASE_DOWN);
    assert(ev[7].phase == JR_DISPLAY407_PHASE_MOVE && nearf(ev[7].x, 0.35f));
    assert(jr_display407_poll(&e.d, ev, 16) == 2);
    assert(ev[0].phase == JR_DISPLAY407_PHASE_MOVE && nearf(ev[0].x, 0.4f));
    assert(ev[1].phase == JR_DISPLAY407_PHASE_MOVE && nearf(ev[1].x, 0.45f));

    setup(&e);
    add_sample(&e, 250, 500, 1);
    e.f.touch_error_at = 0;
    assert(jr_display407_poll(&e.d, ev, 4) == -1);
    e.f.touch_error_at = -1;
    assert(jr_display407_poll(&e.d, ev, 4) == 1);
    assert(ev[0].phase == JR_DISPLAY407_PHASE_DOWN);
}

static void test_calibration_update(void)
{
    setup(&e);
    assert(e.d.touch_x_min == 0 && e.d.touch_x_max == 1000 &&
           e.d.touch_y_min == 0 && e.d.touch_y_max == 2000 &&
           !e.d.swap_xy && !e.d.invert_x && !e.d.invert_y);
    assert(jr_display407_calibrate(&e.d, 0, 0, 0, 2000, 0, 0, 0) == 0);
    assert(jr_display407_calibrate(&e.d, 0, 1000, 100, 100, 0, 0, 0) == 0);
    assert(e.d.touch_x_max == 1000 && e.d.touch_y_max == 2000);
    assert(jr_display407_calibrate(&e.d, 0, 1000, 0, 2000,
                                   0, 1, 0) == 1);
    assert(e.d.invert_x == 1 && !e.d.swap_xy && !e.d.invert_y);
    add_sample(&e, 250, 500, 1);
    struct rhb_event ev;
    memset(&ev, 0, sizeof ev);
    assert(jr_display407_poll(&e.d, &ev, 1) == 1);
    assert(ev.x == 0.75f && ev.y == 0.25f);
    assert(jr_display407_calibrate(&e.d, 0, 1000, 0, 2000,
                                   1, 0, 0) == 1);
    add_sample(&e, 500, 500, 0);
    assert(jr_display407_poll(&e.d, &ev, 1) == 1);
    assert(ev.phase == JR_DISPLAY407_PHASE_UP);
    add_sample(&e, 500, 500, 1);
    assert(jr_display407_poll(&e.d, &ev, 1) == 1);
    assert(ev.x == 0.25f && ev.y == 0.5f);
    assert(jr_display407_calibrate(NULL, 0, 1, 0, 1, 0, 0, 0) == 0);
}

static void test_idle_sleep_wake_restore(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.backlight = cb_backlight;
    v.ops.time_ms = cb_time;
    v.ops.backlight_normal = 1000;
    v.ops.backlight_dim = 250;
    v.ops.idle_dim_ms = 1000;
    v.ops.idle_off_ms = 2500;
    v.f.now = 0;
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(v.d.idle_enabled);
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_calls == 0 &&
           jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.f.backlight_calls == 1 && v.f.backlight_value == 1000 &&
           v.d.backlight_level == 1000);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);

    v.f.now = 999;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    v.f.now = 1000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    assert(v.f.backlight_value == 250 && v.d.dim_count == 1);
    v.f.now = 2499;
    assert(jr_display407_idle_update(&v.d) == 1 && v.d.off_count == 0);
    v.f.now = 2500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);
    assert(v.f.backlight_value == 0 && v.d.off_count == 1);
    assert(v.f.backlight_log_count == 3 &&
           v.f.backlight_log[0] == 1000 &&
           v.f.backlight_log[1] == 250 &&
           v.f.backlight_log[2] == 0);

    /* First touch wakes immediately and the same event is delivered. */
    v.f.now = 3000;
    add_sample(&v, 250, 500, 1);
    struct rhb_event ev[2];
    assert(jr_display407_poll(&v.d, ev, 2) == 1);
    assert(ev[0].kind == JR_DISPLAY407_TOUCH_KIND &&
           ev[0].phase == JR_DISPLAY407_PHASE_DOWN &&
           ev[0].x == 0.25f && ev[0].y == 0.25f);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(v.d.wake_count == 1);
    assert(v.f.backlight_value == 1000);

    /* Video frame wakes the panel and remains an activity source. */
    v.f.now = 5500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);
    uint8_t frame[16];
    size_t fn = put_nal(frame, 0, idr, sizeof idr);
    v.f.now = 6000;
    assert(jr_display407_video_frame(&v.d, frame, fn) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(v.d.wake_count == 2 && v.f.backlight_value == 1000);
    v.f.now = 8000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    v.f.now = 8499;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    v.f.now = 8500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);

    /* Session start wakes immediately and restores normal brightness. */
    v.f.now = 9000;
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE &&
           v.f.backlight_value == 1000);
    int writes = v.f.backlight_calls;
    /* Calibration inhibits sleep completely. */
    assert(jr_display407_idle_inhibit(&v.d, 1) == 1);
    v.f.now = 50000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE &&
           v.f.backlight_calls == writes);
    assert(jr_display407_idle_inhibit(&v.d, 0) == 1);
    v.f.now = 50500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    v.f.now = 51000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    v.f.now = 53500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);

    /* Return to OEM restores the initial brightness and stays awake. */
    jr_display407_display_restore(&v.d);
    assert(!v.d.display_owned);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(v.f.backlight_value == 1000);
    writes = v.f.backlight_calls;
    v.f.now = 90000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE &&
           v.f.backlight_calls == writes);
    assert(v.d.idle_inhibited == 0);
    assert(jr_display407_idle_wake(NULL) == 0);
    assert(jr_display407_idle_state(NULL) == JR_DISPLAY407_IDLE_AWAKE);
    assert(jr_display407_idle_update(NULL) == -1);

    /* Disabled manager ignores wake/inhibit/update. */
    fill_ops(&v, 0, 0, 0, 0);
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(!v.d.idle_enabled);
    assert(jr_display407_idle_update(&v.d) == 0);
    assert(jr_display407_idle_inhibit(&v.d, 1) == 0);
    assert(jr_display407_idle_wake(&v.d) == 0);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(jr_display407_set_ambient_range(&v.d, 100, 400) == 0);
}

static void test_ambient_backlight(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.backlight = cb_backlight;
    v.ops.time_ms = cb_time;
    v.ops.backlight_normal = 1000;
    v.ops.backlight_dim = 250;
    v.ops.idle_dim_ms = 1000;
    v.ops.idle_off_ms = 2500;
    v.ops.ambient_read = cb_ambient;
    v.ops.ambient_min = 200;
    v.ops.ambient_max = 900;
    v.f.now = 0;
    v.f.ambient_level = 0;
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(v.d.idle_enabled && v.d.ambient_enabled &&
           v.d.ambient_min == 200 && v.d.ambient_max == 900);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.f.backlight_calls == 1 && v.f.backlight_value == 200 &&
           v.d.backlight_level == 200 && v.d.ambient_reads == 1);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);

    v.f.ambient_level = 500;
    v.f.now = 100;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 550 && v.d.backlight_level == 550);
    v.f.ambient_level = 1000;
    v.f.now = 200;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 900 && v.d.backlight_level == 900);

    v.f.ambient_level = 2000;
    v.f.now = 300;
    int calls = v.f.backlight_calls;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 1000 && v.d.backlight_level == 1000);
    assert(v.d.ambient_errors == 1 && v.f.backlight_calls == calls + 1);
    v.f.ambient_fail = 1;
    v.f.now = 400;
    calls = v.f.backlight_calls;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 1000 && v.d.ambient_errors == 2 &&
           v.f.backlight_calls == calls);
    v.f.ambient_fail = 0;

    /* Brightness range changes apply immediately while awake. */
    v.f.ambient_level = 0;
    v.f.now = 500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 200);
    unsigned reads = v.d.ambient_reads;
    assert(jr_display407_set_ambient_range(&v.d, 100, 400) == 1);
    assert(v.f.backlight_value == 100 && v.d.ambient_min == 100 &&
           v.d.ambient_max == 400 && v.d.ambient_reads == reads + 1);
    assert(jr_display407_set_ambient_range(&v.d, 0, 400) == 0);
    assert(jr_display407_set_ambient_range(&v.d, 100, 1001) == 0);
    assert(jr_display407_set_ambient_range(&v.d, 500, 400) == 0);
    assert(v.d.ambient_min == 100 && v.d.ambient_max == 400 &&
           v.f.backlight_value == 100);
    assert(jr_display407_set_ambient_range(NULL, 100, 400) == 0);
    v.f.ambient_level = 500;
    v.f.now = 600;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 250);

    /* Idle dim/off still override automatic brightness. */
    v.f.ambient_level = 1000;
    v.f.now = 1000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    assert(v.f.backlight_value == 250);
    v.f.now = 2500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);
    assert(v.f.backlight_value == 0);

    /* Wake applies the latest ambient brightness and keeps the touch. */
    v.f.ambient_level = 0;
    v.f.now = 3000;
    add_sample(&v, 250, 500, 1);
    struct rhb_event ev;
    assert(jr_display407_poll(&v.d, &ev, 1) == 1);
    assert(ev.phase == JR_DISPLAY407_PHASE_DOWN &&
           jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(v.f.backlight_value == 100 && v.d.backlight_level == 100);

    /* OEM return reapplies ambient brightness instead of a fixed level. */
    v.f.now = 6500;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_OFF);
    v.f.ambient_level = 1000;
    jr_display407_display_restore(&v.d);
    assert(!v.d.display_owned &&
           jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE);
    assert(v.f.backlight_value == 400 && v.d.backlight_level == 400);

    /* Calibration inhibition does not disturb the current brightness. */
    v.f.now = 7000;
    v.f.ambient_level = 500;
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.f.backlight_value == 250);
    assert(jr_display407_idle_inhibit(&v.d, 1) == 1);
    v.f.ambient_level = 1000;
    v.f.now = 20000;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_AWAKE &&
           v.f.backlight_value == 250);
    assert(jr_display407_idle_inhibit(&v.d, 0) == 1);
    v.f.now = 20100;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(v.f.backlight_value == 400);

    /* Invalid automatic brightness configurations are rejected. */
    struct jr_display407_ops bad = v.ops;
    bad.ambient_min = 0;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.ambient_max = 1001;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.ambient_min = 950;
    bad.ambient_max = 900;
    assert(jr_display407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.ambient_read = NULL;
    assert(jr_display407_init(&v.d, &bad) < 0);
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.ambient_read = cb_ambient;
    v.ops.ambient_min = 200;
    v.ops.ambient_max = 900;
    assert(jr_display407_init(&v.d, &v.ops) < 0);
}

static void test_power_configuration(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.backlight = cb_backlight;
    v.ops.time_ms = cb_time;
    v.ops.backlight_normal = 1000;
    v.ops.backlight_dim = 250;
    v.ops.idle_dim_ms = 1000;
    v.ops.idle_off_ms = 2500;
    v.ops.ambient_read = cb_ambient;
    v.ops.ambient_min = 200;
    v.ops.ambient_max = 900;
    v.f.now = 0;
    v.f.ambient_level = 0;
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(v.f.backlight_value == 200);
    int calls = v.f.backlight_calls;
    assert(jr_display407_configure_power(&v.d, 900, 150, 1200, 3000,
                                         100, 500) == 1);
    assert(v.d.backlight_normal == 900 && v.d.backlight_dim == 150 &&
           v.d.idle_dim_ms == 1200 && v.d.idle_off_ms == 3000 &&
           v.d.ambient_min == 100 && v.d.ambient_max == 500);
    assert(v.f.backlight_calls == calls + 1 && v.f.backlight_value == 100);
    assert(jr_display407_configure_power(&v.d, 900, 900, 1200, 3000,
                                         100, 500) == 0);
    assert(v.d.backlight_dim == 150 && v.f.backlight_value == 100);
    assert(jr_display407_configure_power(&v.d, 900, 150, 1200, 3000,
                                         600, 500) == 0);
    assert(v.d.ambient_min == 100 && v.d.ambient_max == 500);

    v.f.now = 1200;
    assert(jr_display407_idle_update(&v.d) == 1);
    assert(jr_display407_idle_state(&v.d) == JR_DISPLAY407_IDLE_DIMMED);
    assert(v.f.backlight_value == 150);
    assert(jr_display407_configure_power(&v.d, 900, 180, 1200, 3000,
                                         100, 500) == 1);
    assert(v.d.backlight_dim == 180 && v.f.backlight_value == 180);
    assert(jr_display407_configure_power(NULL, 900, 180, 1200, 3000,
                                         100, 500) == 0);

    fill_ops(&v, 0, 0, 0, 0);
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(jr_display407_configure_power(&v.d, 900, 150, 1200, 3000,
                                         100, 500) == 1);
    assert(v.d.backlight_normal == 900 && v.d.backlight_dim == 150 &&
           v.d.idle_dim_ms == 1200 && v.d.idle_off_ms == 3000 &&
           v.f.backlight_calls == 0);
}

static void test_video_stall_recovery(void)
{
    struct env v;
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.video_stall_ms = 100;
    assert(jr_display407_init(&v.d, &v.ops) < 0);
    v.ops.video_recovery_limit = 33;
    assert(jr_display407_init(&v.d, &v.ops) < 0);
    v.ops.video_recovery_limit = 0;
    assert(jr_display407_init(&v.d, &v.ops) < 0);
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.video_recovery_limit = 2;
    assert(jr_display407_init(&v.d, &v.ops) < 0);
    fill_ops(&v, 0, 0, 0, 0);
    v.ops.video_stall_ms = 100;
    v.ops.video_recovery_limit = 2;
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(!v.d.video_stall_enabled);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == 0 && v.f.flush_calls == 0);

    fill_ops(&v, 0, 0, 0, 0);
    v.ops.time_ms = cb_time;
    v.ops.video_stall_ms = 100;
    v.ops.video_recovery_limit = 2;
    v.f.now = 1000;
    assert(jr_display407_init(&v.d, &v.ops) == 0);
    assert(v.d.video_stall_enabled);
    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);
    assert(v.d.video_stall_watch && !v.d.video_stalled &&
           v.d.video_last_ms == 1000);
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == 0 && v.f.flush_calls == 0);
    v.f.now = 1099;
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == 0 && v.f.flush_calls == 0);

    v.f.now = 1100;
    assert(jr_display407_video_stall_update(&v.d) == 1);
    assert(v.f.reset_calls == 1 && v.f.flush_calls == 1);
    assert(v.d.video_stalled && v.d.video_stall_attempts == 1 &&
           v.d.video_stalls == 1 && v.d.display_owned &&
           v.d.width == 320 && v.d.height == 240);
    assert(jr_display407_video_stall_update(&v.d) == 0);
    v.f.now = 1200;
    assert(jr_display407_video_stall_update(&v.d) == 1);
    assert(v.f.reset_calls == 2 && v.f.flush_calls == 2 &&
           v.d.video_stall_attempts == 2);
    v.f.now = 2000;
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == 2 && v.f.flush_calls == 2 &&
           v.d.video_stall_attempts == 2);

    uint8_t frame[16];
    size_t fn = put_nal(frame, 0, idr, sizeof idr);
    v.f.now = 2100;
    assert(jr_display407_video_frame(&v.d, frame, fn) == 1);
    assert(v.f.present_calls == 1 && !v.d.video_stalled &&
           v.d.video_stall_attempts == 0 && v.d.video_recoveries == 1 &&
           v.d.video_last_ms == 2100);

    v.f.now = 2200;
    assert(jr_display407_video_stall_update(&v.d) == 1);
    assert(v.f.reset_calls == 3 && v.f.flush_calls == 3 &&
           v.d.video_stalls == 2 && v.d.video_stall_attempts == 1);
    v.f.now = 2250;
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);
    assert(!v.d.video_stalled && v.d.video_stall_attempts == 0 &&
           v.d.video_last_ms == 2250);
    v.f.now = 2349;
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == 3 && v.f.flush_calls == 3);
    v.f.now = 2350;
    assert(jr_display407_video_stall_update(&v.d) == 1);
    assert(v.f.reset_calls == 4 && v.f.flush_calls == 4 &&
           v.d.video_stalls == 3 && v.d.video_stall_attempts == 1);

    int resets = v.f.reset_calls;
    jr_display407_display_restore(&v.d);
    assert(!v.d.display_owned && !v.d.video_stalled &&
           v.d.video_stall_attempts == 0 && !v.d.video_stall_watch &&
           v.d.video_last_ms == 0);
    int flushes = v.f.flush_calls;
    v.f.now = 5000;
    assert(jr_display407_video_stall_update(&v.d) == 0);
    assert(v.f.reset_calls == resets && v.f.flush_calls == flushes);

    assert(jr_display407_display_allowed(&v.d) == 1);
    assert(jr_display407_video_config(&v.d, 320, 240, 30, NULL, 0) == 1);
    v.f.now = 5100;
    assert(jr_display407_video_stall_update(&v.d) == 1);
    assert(v.f.reset_calls == resets + 1 &&
           v.d.video_stalls == 4 && v.d.video_stall_attempts == 1);
    assert(jr_display407_video_stall_update(NULL) == -1);
}

int main(void)
{
    test_init();
    test_ownership_config();
    test_annexb_aus();
    test_decode_failures();
    test_scratch_limit();
    test_flush_restore_reset();
    test_touch_calibration();
    test_touch_queue_and_errors();
    test_calibration_update();
    test_idle_sleep_wake_restore();
    test_ambient_backlight();
    test_power_configuration();
    test_video_stall_recovery();
    puts("PASS display407: Annex-B video presentation and calibrated touch events");
    return 0;
}
