#include "../usb/display_backend407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake_hw {
    uint8_t fb[8 * 20];
    uint8_t backup[8 * 8 * 2];
    uint8_t rgb[8 * 8 * 2];
    uint8_t au[256];
    uint32_t regs[16];
    int read_calls, write_calls;
    int fail_read_addr, fail_write_addr;
    int acquire_result, acquire_calls, release_calls;
    int flush_calls, flush_fail;
    unsigned flush_x, flush_y, flush_w, flush_h;
    int decoder_calls, decoder_reset_calls, decoder_flush_calls;
    int decode_fail, decode_bad_dims, decode_bad_stride;
    int decoder_delay_ms, flush_delay_ms;
    unsigned dec_w, dec_h;
    uint8_t y[64], u[16], v[16];
    uint8_t fill_y, fill_u, fill_v;
    int full_range;
    int touch_fail;
    uint16_t touch_status, touch_x, touch_y;
    int adc_fail, adc_channel;
    uint16_t adc_value;
    uint32_t now;
};

struct env {
    struct jr_display_backend407 backend;
    struct jr_display407 display;
    struct jr_display_backend407_config cfg;
    struct fake_hw hw;
};

static struct env e;

static int hw_read32(void *ctx, uint32_t address, uint32_t *value)
{
    struct fake_hw *h = ctx;
    h->read_calls++;
    if (!value || address >= 16 || (int)address == h->fail_read_addr)
        return 0;
    *value = h->regs[address];
    return 1;
}

static int hw_write32(void *ctx, uint32_t address, uint32_t value)
{
    struct fake_hw *h = ctx;
    h->write_calls++;
    if (address >= 16 || (int)address == h->fail_write_addr) return 0;
    h->regs[address] = value;
    return 1;
}

static uint32_t hw_time(void *ctx)
{
    struct fake_hw *h = ctx;
    return h->now;
}

static int hw_acquire(void *ctx)
{
    struct fake_hw *h = ctx;
    h->acquire_calls++;
    return h->acquire_result;
}

static void hw_release(void *ctx)
{
    struct fake_hw *h = ctx;
    h->release_calls++;
}

static int hw_flush(void *ctx, unsigned x, unsigned y, unsigned width,
                    unsigned height)
{
    struct fake_hw *h = ctx;
    h->flush_calls++;
    h->flush_x = x;
    h->flush_y = y;
    h->flush_w = width;
    h->flush_h = height;
    h->now += (uint32_t)h->flush_delay_ms;
    return h->flush_fail ? 0 : 1;
}

static int hw_decode(void *ctx, const uint8_t *au, size_t len,
                     unsigned width, unsigned height,
                     struct jr_display_backend407_yuv420 *out)
{
    struct fake_hw *h = ctx;
    (void)au;
    (void)len;
    h->decoder_calls++;
    h->now += (uint32_t)h->decoder_delay_ms;
    if (h->decode_fail) return 0;
    h->dec_w = width;
    h->dec_h = height;
    for (unsigned i = 0; i < sizeof h->y; i++) h->y[i] = h->fill_y;
    for (unsigned i = 0; i < sizeof h->u; i++) h->u[i] = h->fill_u;
    for (unsigned i = 0; i < sizeof h->v; i++) h->v[i] = h->fill_v;
    out->y = h->y;
    out->u = h->u;
    out->v = h->v;
    out->width = h->decode_bad_dims ? width + 1u : width;
    out->height = height;
    out->stride_y = h->decode_bad_stride ? width - 1u : width;
    out->stride_uv = (width + 1u) >> 1;
    out->full_range = h->full_range;
    return 1;
}

static void hw_decoder_reset(void *ctx)
{
    struct fake_hw *h = ctx;
    h->decoder_reset_calls++;
}

static void hw_decoder_flush(void *ctx)
{
    struct fake_hw *h = ctx;
    h->decoder_flush_calls++;
}

static int hw_touch_reg(void *ctx, uint8_t reg, uint16_t *value)
{
    struct fake_hw *h = ctx;
    if (h->touch_fail || !value) return 0;
    if (reg == 0x10) *value = h->touch_status;
    else if (reg == 0x11) *value = h->touch_x;
    else if (reg == 0x12) *value = h->touch_y;
    else return 0;
    return 1;
}

static int hw_adc(void *ctx, unsigned channel, uint16_t *value)
{
    struct fake_hw *h = ctx;
    h->adc_channel = (int)channel;
    if (h->adc_fail || !value) return 0;
    *value = h->adc_value;
    return 1;
}

static void fill_config(struct env *v)
{
    memset(v, 0, sizeof *v);
    struct fake_hw *h = &v->hw;
    h->fail_read_addr = -1;
    h->fail_write_addr = -1;
    h->acquire_result = 1;
    h->now = 1000;
    h->regs[1] = 0x11111111u;
    h->regs[2] = 0x22222222u;
    h->regs[3] = 0x33333333u;
    h->regs[10] = 0xabcd0320u;
    h->touch_status = 0;
    h->touch_x = 0;
    h->touch_y = 0;
    h->adc_value = 600;
    struct jr_display_backend407_config *c = &v->cfg;
    c->ctx = h;
    c->read32 = hw_read32;
    c->write32 = hw_write32;
    c->time_ms = hw_time;
    c->panel_acquire = hw_acquire;
    c->panel_release = hw_release;
    c->lcd_framebuffer = h->fb;
    c->lcd_stride = 20;
    c->lcd_width = 8;
    c->lcd_height = 8;
    c->lcd_big_endian_pixels = 0;
    c->lcd_flush = hw_flush;
    c->rgb_scratch = h->rgb;
    c->rgb_scratch_size = sizeof h->rgb;
    c->max_width = 8;
    c->max_height = 8;
    c->au_scratch = h->au;
    c->au_scratch_size = sizeof h->au;
    c->oem_backup = h->backup;
    c->oem_backup_size = sizeof h->backup;
    c->snapshot_regs[0] = 1;
    c->snapshot_regs[1] = 2;
    c->snapshot_regs[2] = 3;
    c->snapshot_reg_count = 3;
    c->backlight_reg = 10;
    c->backlight_mask = 0x0fff0000u;
    c->backlight_shift = 16;
    c->backlight_max_duty = 1000;
    c->backlight_normal = 1000;
    c->backlight_dim = 250;
    c->idle_dim_ms = 1000;
    c->idle_off_ms = 2500;
    c->adc_read = hw_adc;
    c->ambient_channel = 2;
    c->ambient_raw_min = 100;
    c->ambient_raw_max = 1100;
    c->ambient_min = 200;
    c->ambient_max = 900;
    c->decode_yuv420 = hw_decode;
    c->decoder_reset = hw_decoder_reset;
    c->decoder_flush = hw_decoder_flush;
    c->touch_read_reg = hw_touch_reg;
    c->touch_x_reg = 0x11;
    c->touch_y_reg = 0x12;
    c->touch_status_reg = 0x10;
    c->touch_x_mask = 0x0fffu;
    c->touch_y_mask = 0x0fffu;
    c->touch_pressed_mask = 0x0001u;
    c->touch_pressed_active_low = 0;
    c->touch_x_min = 0;
    c->touch_x_max = 0x0fff;
    c->touch_y_min = 0;
    c->touch_y_max = 0x0fff;
    c->video_stall_ms = 0;
    c->video_recovery_limit = 0;
}

static void fill_fb(void)
{
    for (unsigned y = 0; y < 8; y++) {
        for (unsigned x = 0; x < 20; x++) {
            if (x < 16) e.hw.fb[y * 20 + x] = (uint8_t)(0x40 + x);
            else e.hw.fb[y * 20 + x] = 0xa5;
        }
    }
}

static int nearf(float a, float b)
{
    float d = a - b;
    if (d < 0) d = -d;
    return d < 0.001f;
}

static void expect_fb_oem(void)
{
    for (unsigned y = 0; y < 8; y++) {
        for (unsigned x = 0; x < 16; x++)
            assert(e.hw.fb[y * 20 + x] == (uint8_t)(0x40 + x));
        assert(e.hw.fb[y * 20 + 16] == 0xa5);
        assert(e.hw.fb[y * 20 + 17] == 0xa5);
        assert(e.hw.fb[y * 20 + 18] == 0xa5);
        assert(e.hw.fb[y * 20 + 19] == 0xa5);
    }
}

static void init_stack(void)
{
    assert(jr_display_backend407_init(&e.backend, &e.cfg) == 0);
    const struct jr_display407_ops *ops =
        jr_display_backend407_ops(&e.backend);
    assert(ops && jr_display_backend407_active(&e.backend) &&
           !jr_display_backend407_owned(&e.backend));
    assert(jr_display407_init(&e.display, ops) == 0);
    assert(jr_display407_display_allowed(&e.display) == 1);
    assert(jr_display_backend407_owned(&e.backend));
}

static void send_frame(uint8_t y, uint8_t u, uint8_t v, int full_range)
{
    e.hw.fill_y = y;
    e.hw.fill_u = u;
    e.hw.fill_v = v;
    e.hw.full_range = full_range;
    const uint8_t frame[8] = {0, 0, 0, 1, 0x65, 0x88, 0x84, 0x01};
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 1);
}

static void test_init_validation(void)
{
    fill_config(&e);
    assert(jr_display_backend407_init(NULL, &e.cfg) < 0);
    assert(jr_display_backend407_init(&e.backend, NULL) < 0);
    struct jr_display_backend407_config bad = e.cfg;
    bad.lcd_framebuffer = NULL;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.lcd_stride = 8;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.max_width = 9;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.rgb_scratch_size = 16;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.au_scratch = NULL;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.oem_backup_size = 8;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.snapshot_reg_count = 9;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.snapshot_reg_count = 1;
    bad.read32 = NULL;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.touch_read_reg = NULL;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.touch_pressed_mask = 0;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.touch_x_max = 0;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.decode_yuv420 = NULL;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.backlight_shift = 32;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.backlight_dim = 1000;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.ambient_raw_max = bad.ambient_raw_min;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.ambient_min = 0;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.video_stall_ms = 100;
    bad.video_recovery_limit = 0;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.video_stall_ms = 100;
    bad.video_recovery_limit = 33;
    assert(jr_display_backend407_init(&e.backend, &bad) < 0);
    assert(jr_display_backend407_ops(&e.backend) == NULL);
    assert(jr_display_backend407_stats(&e.backend) == NULL);
}

static void test_decode_present_metrics(void)
{
    fill_config(&e);
    fill_fb();
    init_stack();
    assert(e.hw.acquire_calls == 1 && e.hw.release_calls == 0);
    assert(jr_display_backend407_stats(&e.backend)->acquire_count == 1);
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
    e.hw.decoder_delay_ms = 5;
    e.hw.flush_delay_ms = 3;

    send_frame(81, 90, 240, 0); /* limited-range red */
    const struct jr_display_backend407_stats *s =
        jr_display_backend407_stats(&e.backend);
    assert(s->decoder_calls == 1 && s->convert_calls == 1 &&
           s->present_calls == 1);
    assert(s->last_decode_ms == 5 && s->last_present_ms == 3);
    assert(s->last_width == 4 && s->last_height == 4);
    assert(e.hw.dec_w == 4 && e.hw.dec_h == 4);
    for (unsigned y = 0; y < 4; y++)
        for (unsigned x = 0; x < 4; x++) {
            assert(e.hw.fb[y * 20 + x * 2] == 0x00);
            assert(e.hw.fb[y * 20 + x * 2 + 1] == 0xf8);
        }
    assert(e.hw.fb[4 * 20] == 0x40); /* rows below remain untouched */
    assert(e.hw.flush_calls == 1 && e.hw.flush_x == 0 &&
           e.hw.flush_y == 0 && e.hw.flush_w == 4 && e.hw.flush_h == 4);

    send_frame(235, 128, 128, 0); /* limited-range white */
    assert(s->present_calls == 2);
    assert(s->last_decode_ms == 5 && s->last_present_ms == 3);
    assert(s->total_present_ms == 6);
    assert(s->last_frame_interval_ms == 8 &&
           s->max_frame_interval_ms == 8);
    assert(e.hw.fb[0] == 0xff && e.hw.fb[1] == 0xff);

    send_frame(76, 84, 255, 1); /* full-range red */
    assert(e.hw.fb[0] == 0x00 && e.hw.fb[1] == 0xf8);

    send_frame(41, 240, 110, 0); /* limited-range blue */
    assert(e.hw.fb[0] == 0x1f && e.hw.fb[1] == 0x00);
    send_frame(145, 54, 34, 0); /* limited-range green */
    assert(e.hw.fb[0] == 0xe0 && e.hw.fb[1] == 0x07);

    uint32_t presented = s->present_calls;
    e.hw.decode_fail = 1;
    const uint8_t frame[8] = {0, 0, 0, 1, 0x65, 0x88, 0x84, 0x01};
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 0);
    assert(s->decoder_failures == 1 && s->present_calls == presented);
    e.hw.decode_fail = 0;

    e.hw.decode_bad_dims = 1;
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 0);
    assert(s->convert_failures == 1);
    e.hw.decode_bad_dims = 0;

    e.hw.decode_bad_stride = 1;
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 0);
    assert(s->convert_failures == 2);
    e.hw.decode_bad_stride = 0;

    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 1);
    assert(e.display.frames_presented == 6);
    assert(e.display.frames_dropped == 3);

    /* Oversized presentation is rejected without touching the panel. */
    e.hw.flush_calls = 0;
    uint8_t large[8 * 8 * 2];
    memset(large, 0, sizeof large);
    assert(jr_display_backend407_present_rgb565(&e.backend, large, 9, 4) == 0);
    assert(s->present_failures == 1 && e.hw.flush_calls == 0);

    /* Flush failure is counted and propagates as a dropped frame. */
    e.hw.flush_fail = 1;
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 0);
    assert(s->present_failures == 2);
    e.hw.flush_fail = 0;

    jr_display407_video_reset(&e.display);
    assert(e.hw.decoder_reset_calls == 1);
    jr_display407_video_flush(&e.display);
    assert(e.hw.decoder_flush_calls == 1);
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
}

static void test_touch_backlight_ambient(void)
{
    fill_config(&e);
    fill_fb();
    init_stack();
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
    struct rhb_event ev;
    assert(jr_display407_poll(&e.display, &ev, 1) == 0);

    e.hw.touch_status = 1;
    e.hw.touch_x = 0x1400;
    e.hw.touch_y = 0x0def;
    assert(jr_display407_poll(&e.display, &ev, 1) == 1);
    assert(ev.kind == JR_DISPLAY407_TOUCH_KIND &&
           ev.phase == JR_DISPLAY407_PHASE_DOWN);
    assert(nearf(ev.x, 1024.0f / 4095.0f) &&
           nearf(ev.y, 3567.0f / 4095.0f));
    assert(e.hw.touch_x == 0x1400); /* backend returns masked raw values */

    e.hw.touch_x = 0x0800;
    assert(jr_display407_poll(&e.display, &ev, 1) == 1);
    assert(ev.phase == JR_DISPLAY407_PHASE_MOVE &&
           nearf(ev.x, 2048.0f / 4095.0f));
    e.hw.touch_status = 0;
    assert(jr_display407_poll(&e.display, &ev, 1) == 1);
    assert(ev.phase == JR_DISPLAY407_PHASE_UP &&
           nearf(ev.x, 2048.0f / 4095.0f));
    assert(jr_display407_poll(&e.display, &ev, 1) == 0);
    const struct jr_display_backend407_stats *s =
        jr_display_backend407_stats(&e.backend);
    assert(s->touch_presses == 1 && s->touch_reads >= 3 &&
           s->touch_errors == 0);
    e.hw.touch_fail = 1;
    assert(jr_display407_poll(&e.display, &ev, 1) == -1);
    assert(s->touch_errors == 1);
    e.hw.touch_fail = 0;

    uint32_t original_bl = e.hw.regs[10];
    uint32_t backlight_writes = s->backlight_writes;
    assert(jr_display_backend407_backlight(&e.backend, 500) == 1);
    uint32_t expect = (original_bl & ~0x0fff0000u) | (500u << 16);
    assert(e.hw.regs[10] == expect &&
           s->backlight_writes == backlight_writes + 1);
    assert(jr_display_backend407_backlight(&e.backend, 1001) == 0);
    assert(s->backlight_errors == 1);
    e.hw.fail_read_addr = 10;
    assert(jr_display_backend407_backlight(&e.backend, 100) == 0);
    assert(s->backlight_errors == 2);
    e.hw.fail_read_addr = -1;
    e.hw.fail_write_addr = 10;
    assert(jr_display_backend407_backlight(&e.backend, 100) == 0);
    assert(s->backlight_errors == 3);
    e.hw.fail_write_addr = -1;

    unsigned level = 999;
    e.hw.adc_value = 50;
    assert(jr_display_backend407_ambient_read(&e.backend, &level) == 1);
    assert(level == 0 && e.hw.adc_channel == 2);
    e.hw.adc_value = 600;
    assert(jr_display_backend407_ambient_read(&e.backend, &level) == 1);
    assert(level == 500);
    e.hw.adc_value = 1200;
    assert(jr_display_backend407_ambient_read(&e.backend, &level) == 1);
    assert(level == 1000);
    uint32_t reads = s->ambient_reads;
    e.hw.adc_fail = 1;
    assert(jr_display_backend407_ambient_read(&e.backend, &level) == 0);
    assert(s->ambient_errors == 1 && s->ambient_reads == reads);
    e.hw.adc_fail = 0;
    assert(jr_display_backend407_ambient_read(NULL, &level) == 0);
    assert(jr_display_backend407_backlight(NULL, 100) == 0);
}

static void test_ownership_restore(void)
{
    fill_config(&e);
    fill_fb();
    init_stack();
    for (unsigned i = 0; i < 128; i++)
        assert(e.hw.backup[i] == e.hw.fb[(i / 16) * 20 + (i % 16)]);
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
    e.hw.decoder_delay_ms = 5;
    e.hw.flush_delay_ms = 3;
    send_frame(235, 128, 128, 0);
    e.hw.regs[1] = 0xdeadbeefu;
    e.hw.regs[2] = 0;
    e.hw.regs[10] = 0x00000123u;
    assert(jr_display_backend407_backlight(&e.backend, 750) == 1);
    uint32_t writes = (uint32_t)e.hw.write_calls;
    jr_display407_display_restore(&e.display);
    const struct jr_display_backend407_stats *s =
        jr_display_backend407_stats(&e.backend);
    assert(!jr_display_backend407_owned(&e.backend));
    assert(s->restore_count == 1 && s->restore_errors == 0);
    assert(e.hw.release_calls == 1);
    assert(e.hw.regs[1] == 0x11111111u && e.hw.regs[2] == 0x22222222u &&
           e.hw.regs[3] == 0x33333333u);
    assert(e.hw.regs[10] == 0xabcd0320u);
    assert(e.hw.write_calls > (int)writes);
    expect_fb_oem();
    assert(e.hw.flush_calls >= 2 && e.hw.flush_w == 8 &&
           e.hw.flush_h == 8);

    /* Backend restore is idempotent once ownership was released. */
    int calls = e.hw.write_calls;
    jr_display_backend407_display_restore(&e.backend);
    assert(e.hw.write_calls == calls && e.hw.release_calls == 1 &&
           s->restore_count == 1);

    /* Failed acquire, then partial snapshot read failure rolls back. */
    e.hw.acquire_result = 0;
    assert(jr_display407_display_allowed(&e.display) == 0);
    assert(s->acquire_failures == 1 && !jr_display_backend407_owned(&e.backend));
    e.hw.acquire_result = 1;
    e.hw.fail_read_addr = 2;
    assert(jr_display407_display_allowed(&e.display) == 0);
    assert(s->acquire_failures == 2 && e.hw.release_calls == 2);
    e.hw.fail_read_addr = -1;
    assert(jr_display407_display_allowed(&e.display) == 1);
    assert(jr_display_backend407_owned(&e.backend) &&
           s->acquire_count == 2);

    jr_display_backend407_shutdown(&e.backend);
    assert(!jr_display_backend407_active(&e.backend));
    assert(!jr_display_backend407_owned(&e.backend));
    assert(s->restore_count == 2);
    assert(jr_display_backend407_display_allowed(&e.backend) == 0);
    assert(jr_display_backend407_touch_read(&e.backend, NULL, NULL, NULL) == -1);
    assert(jr_display_backend407_present_rgb565(&e.backend, e.hw.rgb, 4, 4)
           == 0);
    assert(jr_display_backend407_time_ms(&e.backend) >= 1008);
    jr_display_backend407_shutdown(&e.backend);
    assert(s->restore_count == 2);
}

static void test_big_endian_and_optional(void)
{
    fill_config(&e);
    e.cfg.lcd_width = 4;
    e.cfg.lcd_height = 4;
    e.cfg.lcd_stride = 8;
    e.cfg.max_width = 4;
    e.cfg.max_height = 4;
    e.cfg.lcd_big_endian_pixels = 1;
    init_stack();
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
    const uint8_t frame[8] = {0, 0, 0, 1, 0x65, 0x88, 0x84, 0x01};
    e.hw.fill_y = 81;
    e.hw.fill_u = 90;
    e.hw.fill_v = 240;
    e.hw.full_range = 0;
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 1);
    assert(e.hw.fb[0] == 0xf8 && e.hw.fb[1] == 0x00);
    jr_display407_video_flush(&e.display);
    assert(e.hw.decoder_flush_calls == 1);

    fill_config(&e);
    e.cfg.time_ms = NULL;
    e.cfg.read32 = NULL;
    e.cfg.write32 = NULL;
    e.cfg.panel_acquire = NULL;
    e.cfg.panel_release = NULL;
    e.cfg.lcd_flush = NULL;
    e.cfg.snapshot_reg_count = 0;
    e.cfg.backlight_reg = 0;
    e.cfg.backlight_mask = 0;
    e.cfg.backlight_shift = 0;
    e.cfg.backlight_max_duty = 0;
    e.cfg.backlight_normal = 0;
    e.cfg.backlight_dim = 0;
    e.cfg.idle_dim_ms = 0;
    e.cfg.idle_off_ms = 0;
    e.cfg.adc_read = NULL;
    e.cfg.ambient_channel = 0;
    e.cfg.ambient_raw_min = 0;
    e.cfg.ambient_raw_max = 0;
    e.cfg.ambient_min = 0;
    e.cfg.ambient_max = 0;
    e.cfg.oem_backup = NULL;
    e.cfg.oem_backup_size = 0;
    e.cfg.decoder_reset = NULL;
    e.cfg.decoder_flush = NULL;
    assert(jr_display_backend407_init(&e.backend, &e.cfg) == 0);
    const struct jr_display407_ops *ops =
        jr_display_backend407_ops(&e.backend);
    assert(ops && !ops->backlight && !ops->ambient_read && !ops->time_ms);
    assert(jr_display407_init(&e.display, ops) == 0);
    assert(jr_display407_display_allowed(&e.display) == 1);
    assert(jr_display407_video_config(&e.display, 4, 4, 30, NULL, 0) == 1);
    assert(jr_display407_video_frame(&e.display, frame, sizeof frame) == 1);
    assert(jr_display_backend407_time_ms(&e.backend) == 0);
    const struct jr_display_backend407_stats *s =
        jr_display_backend407_stats(&e.backend);
    assert(s->last_decode_ms == 0 && s->last_present_ms == 0 &&
           s->present_calls == 1);
    assert(jr_display_backend407_backlight(&e.backend, 100) == 0);
    unsigned level = 5;
    assert(jr_display_backend407_ambient_read(&e.backend, &level) == 0);
    jr_display407_display_restore(&e.display);
    assert(s->restore_count == 1 && !jr_display_backend407_owned(&e.backend));
}

static void test_touch_active_low(void)
{
    fill_config(&e);
    e.cfg.touch_pressed_active_low = 1;
    e.hw.touch_status = 1; /* active-low: bit set means released */
    assert(jr_display_backend407_init(&e.backend, &e.cfg) == 0);
    uint16_t x = 0, y = 0;
    int pressed = 0;
    assert(jr_display_backend407_touch_read(&e.backend, &x, &y, &pressed)
           == 0);
    e.hw.touch_status = 0;
    e.hw.touch_x = 0x0123;
    e.hw.touch_y = 0x0456;
    assert(jr_display_backend407_touch_read(&e.backend, &x, &y, &pressed)
           == 1);
    assert(pressed == 1 && x == 0x0123 && y == 0x0456);
    e.hw.touch_status = 1;
    assert(jr_display_backend407_touch_read(&e.backend, &x, &y, &pressed)
           == 1);
    assert(pressed == 0 && x == 0x0123 && y == 0x0456);
    assert(jr_display_backend407_touch_read(&e.backend, &x, &y, &pressed)
           == 0);
}

int main(void)
{
    test_init_validation();
    test_decode_present_metrics();
    test_touch_backlight_ambient();
    test_ownership_restore();
    test_big_endian_and_optional();
    test_touch_active_low();
    puts("PASS display_backend407: H.264 YUV path, RGB565 panel, touch, "
         "backlight/ambient and OEM restore");
    return 0;
}
