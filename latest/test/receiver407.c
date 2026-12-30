#include "../usb/boardprofile407.h"
#include "../usb/front_client.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint16_t r8_reg[128];
    uint32_t regs[16];
    uint8_t fb[64 * 32 * 2];
    uint8_t rgb[16 * 16 * 2];
    uint8_t au[256];
    uint8_t pcm[256];
    uint8_t y[64], u[16], v[16];
    uint32_t now;
    unsigned route_slot;
    uint32_t route_generation;
    int route_calls, route_result;
    int usb_count_calls, usb_ready_calls;
    unsigned usb_count;
    int settings_read_calls, settings_write_calls;
    int eventlog_read_calls, eventlog_write_calls;
    int backup_open_write_calls, backup_write_calls, backup_close_write_calls;
    int backup_open_read_calls, backup_read_calls, backup_close_read_calls;
    int button_read_calls, volume_read_calls;
    int thermal_read_calls, thermal_shutdown_calls;
    int open_phone_calls, close_phone_calls, preflight_calls;
    int audio_config_calls, audio_frame_calls, audio_reset_calls, state_calls;
    int screen_clear_calls, screen_fill_calls, screen_line_calls;
    int screen_circle_calls, screen_text_calls, screen_present_calls;
    int panel_acquire_calls, panel_release_calls;
    int pcm_start_calls, pcm_stop_calls, mic_start_calls, mic_stop_calls;
    int net_calls;
    int signer_calls;
};

static struct fake f;
static struct jr_boardprofile407 profile;
static struct jr_boardprofile407_config cfg;
static uint8_t certificate[8] = {0x30, 0x82, 0, 1, 'C', 'E', 'R', 'T'};

static int fake_r8_read16(void *ctx, unsigned offset, uint16_t *value)
{
    assert(ctx == &f && value && !(offset & 1u) && offset <= 0xFEu);
    *value = f.r8_reg[offset >> 1];
    return 0;
}

static int fake_r8_write16(void *ctx, unsigned offset, uint16_t value)
{
    assert(ctx == &f && !(offset & 1u) && offset <= 0xFEu);
    f.r8_reg[offset >> 1] = value;
    return 0;
}

static int fake_route(void *ctx, unsigned slot, uint32_t generation)
{
    assert(ctx == &f);
    f.route_calls++;
    f.route_slot = slot;
    f.route_generation = generation;
    if (slot != 0) return 0;
    return f.route_result;
}

static uint32_t fake_time(void *ctx)
{
    assert(ctx == &f);
    return f.now;
}

static int fake_usb_count(void *ctx, unsigned *count)
{
    assert(ctx == &f && count);
    f.usb_count_calls++;
    *count = f.usb_count;
    return 1;
}

static int fake_usb_ready(void *ctx)
{
    assert(ctx == &f);
    f.usb_ready_calls++;
    return 1;
}

static int fake_read32(void *ctx, uint32_t address, uint32_t *value)
{
    assert(ctx == &f && value);
    if (address >= 16) return 0;
    *value = f.regs[address];
    return 1;
}

static int fake_write32(void *ctx, uint32_t address, uint32_t value)
{
    assert(ctx == &f);
    if (address >= 16) return 0;
    f.regs[address] = value;
    return 1;
}

static int fake_panel_acquire(void *ctx)
{
    assert(ctx == &f);
    f.panel_acquire_calls++;
    return 1;
}

static void fake_panel_release(void *ctx)
{
    assert(ctx == &f);
    f.panel_release_calls++;
}

static int fake_decode(void *ctx, const uint8_t *au, size_t len,
                       unsigned width, unsigned height,
                       struct jr_display_backend407_yuv420 *out)
{
    assert(ctx == &f && au && out);
    (void)len;
    out->y = f.y;
    out->u = f.u;
    out->v = f.v;
    out->width = width;
    out->height = height;
    out->stride_y = width;
    out->stride_uv = (width + 1u) >> 1;
    out->full_range = 0;
    return 1;
}

static int fake_touch_reg(void *ctx, uint8_t reg, uint16_t *value)
{
    assert(ctx == &f && value);
    (void)reg;
    *value = 0;
    return 1;
}

static int fake_pcm_start(void *ctx, int rate, int channels, int big_endian)
{
    assert(ctx == &f);
    (void)rate;
    (void)channels;
    (void)big_endian;
    f.pcm_start_calls++;
    return 1;
}

static int fake_pcm_write(void *ctx, const uint8_t *bytes, size_t length)
{
    assert(ctx == &f && bytes);
    (void)length;
    return 1;
}

static void fake_pcm_stop(void *ctx)
{
    assert(ctx == &f);
    f.pcm_stop_calls++;
}

static int fake_mic_start(void *ctx, int rate, int channels, int big_endian)
{
    assert(ctx == &f);
    (void)rate;
    (void)channels;
    (void)big_endian;
    f.mic_start_calls++;
    return 1;
}

static int fake_mic_read(void *ctx, uint8_t *bytes, size_t cap_frames,
                         size_t *frames)
{
    assert(ctx == &f && bytes && frames);
    (void)cap_frames;
    *frames = 0;
    return 1;
}

static void fake_mic_stop(void *ctx)
{
    assert(ctx == &f);
    f.mic_stop_calls++;
}

static int fake_open_phone(void *ctx, unsigned address, int config,
                           struct rhb_phone *phone,
                           struct jr_device_stream *stream)
{
    assert(ctx == &f && phone && stream);
    (void)address;
    (void)config;
    f.open_phone_calls++;
    stream->ctx = &f;
    return 1;
}

static void fake_close_phone(void *ctx)
{
    assert(ctx == &f);
    f.close_phone_calls++;
}

static int fake_preflight(void *ctx)
{
    assert(ctx == &f);
    f.preflight_calls++;
    return 1;
}

static int fake_audio_config(void *ctx, int rate, int channels, int format)
{
    assert(ctx == &f);
    (void)rate;
    (void)channels;
    (void)format;
    f.audio_config_calls++;
    return 1;
}

static void fake_audio_frame(void *ctx, const uint8_t *data, size_t length,
                             uint32_t timestamp)
{
    assert(ctx == &f && data);
    (void)length;
    (void)timestamp;
    f.audio_frame_calls++;
}

static void fake_audio_reset(void *ctx)
{
    assert(ctx == &f);
    f.audio_reset_calls++;
}

static void fake_state(void *ctx, unsigned value, const char *reason)
{
    assert(ctx == &f && reason);
    (void)value;
    f.state_calls++;
}

static int fake_ncm_bind(void *ctx, const char *name, const uint8_t mac[6])
{
    assert(ctx == &f && name && mac);
    f.net_calls++;
    return 1;
}

static void fake_ncm_unbind(void *ctx, const char *name)
{
    assert(ctx == &f && name);
}

static void *fake_tcp_listen(void *ctx, const char *name, uint16_t port,
                             uint16_t *bound)
{
    assert(ctx == &f && name && bound);
    (void)port;
    *bound = 80;
    f.net_calls++;
    return (void *)0x1;
}

static void *fake_tcp_accept(void *ctx, void *listener, int timeout)
{
    assert(ctx == &f && listener);
    (void)timeout;
    return (void *)0x2;
}

static int fake_tcp_read(void *ctx, void *conn, uint8_t *buf, size_t cap,
                         int timeout)
{
    assert(ctx == &f && conn && buf);
    (void)cap;
    (void)timeout;
    return 0;
}

static int fake_tcp_write(void *ctx, void *conn, const uint8_t *buf,
                          size_t length)
{
    assert(ctx == &f && conn && buf);
    (void)length;
    return 1;
}

static void fake_tcp_stop(void *ctx, void *listener)
{
    assert(ctx == &f && listener);
}

static void fake_tcp_close(void *ctx, void *conn)
{
    assert(ctx == &f && conn);
}

static void *fake_udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    assert(ctx == &f && bound);
    (void)port;
    *bound = 5353;
    f.net_calls++;
    return (void *)0x3;
}

static int fake_udp_recv(void *ctx, void *socket, uint8_t *buf, size_t cap,
                         int timeout)
{
    assert(ctx == &f && socket && buf);
    (void)cap;
    (void)timeout;
    return 0;
}

static int fake_udp_reply(void *ctx, void *socket, const uint8_t *buf,
                          size_t length)
{
    assert(ctx == &f && socket && buf);
    (void)length;
    return 1;
}

static void fake_udp_close(void *ctx, void *socket)
{
    assert(ctx == &f && socket);
}

static int fake_signer(void *ctx, const uint8_t digest[32],
                       uint8_t signature[64])
{
    assert(ctx == &f && digest && signature);
    f.signer_calls++;
    for (unsigned i = 0; i < 64; i++) signature[i] = (uint8_t)(i + 1u);
    return 1;
}

static int fake_settings_read(void *ctx, uint8_t *buf, size_t cap,
                              size_t *length)
{
    assert(ctx == &f && buf && length && cap >= JR_SETTINGS407_BLOB_SIZE);
    f.settings_read_calls++;
    *length = 0;
    return 1;
}

static int fake_settings_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data && length);
    f.settings_write_calls++;
    return 1;
}

static int fake_eventlog_read(void *ctx, uint8_t *buf, size_t cap,
                              size_t *length)
{
    assert(ctx == &f && buf && length);
    (void)cap;
    f.eventlog_read_calls++;
    *length = 0;
    return 1;
}

static int fake_eventlog_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data && length);
    f.eventlog_write_calls++;
    return 1;
}

static int fake_backup_open_write(void *ctx, const char *path)
{
    assert(ctx == &f && path);
    f.backup_open_write_calls++;
    return 1;
}

static int fake_backup_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data && length);
    f.backup_write_calls++;
    return 1;
}

static void fake_backup_close_write(void *ctx)
{
    assert(ctx == &f);
    f.backup_close_write_calls++;
}

static int fake_backup_open_read(void *ctx, const char *path, size_t *size)
{
    assert(ctx == &f && path && size);
    f.backup_open_read_calls++;
    *size = 0;
    return 0;
}

static int fake_backup_read(void *ctx, uint8_t *buf, size_t cap,
                            size_t *length)
{
    assert(ctx == &f && buf && length);
    (void)cap;
    f.backup_read_calls++;
    *length = 0;
    return 1;
}

static void fake_backup_close_read(void *ctx)
{
    assert(ctx == &f);
    f.backup_close_read_calls++;
}

static int fake_button_read(void *ctx)
{
    assert(ctx == &f);
    f.button_read_calls++;
    return 0;
}

static int fake_volume_read(void *ctx)
{
    assert(ctx == &f);
    f.volume_read_calls++;
    return 0;
}

static int fake_thermal_read(void *ctx, int32_t *millic)
{
    assert(ctx == &f && millic);
    f.thermal_read_calls++;
    *millic = 25000;
    return 1;
}

static void fake_thermal_shutdown(void *ctx)
{
    assert(ctx == &f);
    f.thermal_shutdown_calls++;
}

static void fake_screen_clear(void *ctx, uint32_t color)
{
    assert(ctx == &f);
    (void)color;
    f.screen_clear_calls++;
}

static void fake_screen_fill(void *ctx, int x, int y, int w, int h,
                             uint32_t color)
{
    assert(ctx == &f);
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)color;
    f.screen_fill_calls++;
}

static void fake_screen_line(void *ctx, int x1, int y1, int x2, int y2,
                             int thickness, uint32_t color)
{
    assert(ctx == &f);
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)thickness;
    (void)color;
    f.screen_line_calls++;
}

static void fake_screen_circle(void *ctx, int cx, int cy, int radius,
                               int thickness, int filled, uint32_t color)
{
    assert(ctx == &f);
    (void)cx;
    (void)cy;
    (void)radius;
    (void)thickness;
    (void)filled;
    (void)color;
    f.screen_circle_calls++;
}

static void fake_screen_text(void *ctx, int x, int y, const char *text,
                             uint32_t color, int scale)
{
    assert(ctx == &f && text);
    (void)x;
    (void)y;
    (void)color;
    (void)scale;
    f.screen_text_calls++;
}

static int fake_screen_present(void *ctx)
{
    assert(ctx == &f);
    f.screen_present_calls++;
    return 1;
}

/* Provider 4.07 externs needed by provider407.c and boot407.c. */
int j407_platform_attach(j407_services *services, void *driver, void *hw)
{
    assert(services && driver && hw);
    return 1;
}

int j407_rng_entropy(void *ctx, uint8_t *out, size_t n)
{
    (void)ctx;
    assert(out && n);
    for (size_t i = 0; i < n; i++) out[i] = (uint8_t)(i + 0x41);
    return 1;
}

int j407_calibrate_ticks(uint32_t delta, uint32_t reference_ms, uint32_t *hz)
{
    if (!delta || !reference_ms || !hz || delta > 0x7fffffffu) return 0;
    uint64_t value = (uint64_t)delta * 1000u / reference_ms;
    if (value > UINT32_MAX) return 0;
    *hz = (uint32_t)value;
    return 1;
}

int j407_time_update(j407_native_time *t, uint32_t tick, uint64_t *out)
{
    if (!t || !t->hz || !out) return 0;
    if (!t->initialized) {
        t->last = tick;
        t->ms = 0;
        t->rem = 0;
        t->initialized = 1;
        *out = 0;
        return 1;
    }
    if ((int32_t)(tick - t->last) < 0) return 0;
    uint32_t delta = tick - t->last;
    t->ms += (uint64_t)delta * 1000u / t->hz;
    t->last = tick;
    *out = t->ms;
    return 1;
}

uintptr_t j407_self(void)
{
    return 0x20010000u;
}

int j407_bind_mutex(j407_abi_mutex *mutex, const j407_native_gate *gate)
{
    if (!mutex) return 0;
    if (gate && gate->admit && gate->admit(gate->ctx) != 1) return 0;
    memset(mutex, 0, sizeof *mutex);
    mutex->ops = (const j407_stock_ops *)(uintptr_t)0x1u;
    return 1;
}

int j407_bind_unlock(j407_abi_mutex *mutex, const j407_native_gate *gate)
{
    (void)gate;
    if (!mutex || !mutex->ops) return 0;
    mutex->raw.words[2] = 0;
    return 1;
}

int j407_abi_try(j407_abi_mutex *mutex)
{
    if (!mutex || !mutex->ops) return 0;
    if (mutex->raw.words[2]) return 0;
    mutex->raw.words[2] = 1;
    return 1;
}

int j407_bind_sem_signal(void *sem, uint32_t *track,
                         const j407_native_gate *gate)
{
    (void)sem;
    (void)track;
    (void)gate;
    return 1;
}

int jr_native407_prepare(struct jr_native407 *native, j407_native_gate gate,
                         jr_native407_entropy entropy, void *ctx,
                         uint32_t tick_hz)
{
    assert(native && gate.admit && entropy && ctx && tick_hz);
    return 0;
}

int jr_native407_start(struct jr_native407 *native,
                       const struct jr_boot407 *boot,
                       struct jr_front_client *front_client,
                       const struct jr_front_config *front_config)
{
    assert(native && boot && front_client && front_config);
    return 0;
}

static uint32_t fake_tick_getter(void)
{
    return f.now;
}

static uintptr_t fake_current_task(void)
{
    return 0x20010000u;
}

static int fake_create_task(const uintptr_t descriptor[6], uintptr_t *handle)
{
    assert(descriptor && handle);
    *handle = 0x20010000u;
    return 1;
}

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    memset(&profile, 0, sizeof profile);
    memset(&cfg, 0, sizeof cfg);
    f.now = 1000;
    f.route_result = 1;
    f.usb_count = 1;
    f.r8_reg[JR_R8_BOARD_REG_CFG >> 1] =
        JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST |
        JR_R8_BOARD_CFG_ENABLE;
    cfg.ctx = &f;
    cfg.target.radio_release = JR_TARGET407_RADIO_RELEASE;
    cfg.target.garmin_version = JR_TARGET407_GARMIN_VERSION;
    cfg.r8_regs = f.r8_reg;
    cfg.port0_route = fake_route;
    cfg.slot = 0;
    cfg.slot_mask = 0;
    cfg.generation = 1;
    cfg.time_ms = fake_time;
    cfg.usb_count = fake_usb_count;
    cfg.usb_ready = fake_usb_ready;
    cfg.usb_stall_ms = 100;
    cfg.usb_retry_ms = 50;
    cfg.usb_error_limit = 2;
    cfg.usb_max_resets = 2;

    cfg.display.ctx = &f;
    cfg.display.read32 = fake_read32;
    cfg.display.write32 = fake_write32;
    cfg.display.time_ms = fake_time;
    cfg.display.panel_acquire = fake_panel_acquire;
    cfg.display.panel_release = fake_panel_release;
    cfg.display.lcd_framebuffer = f.fb;
    cfg.display.lcd_stride = 64 * 2;
    cfg.display.lcd_width = 64;
    cfg.display.lcd_height = 32;
    cfg.display.rgb_scratch = f.rgb;
    cfg.display.rgb_scratch_size = sizeof f.rgb;
    cfg.display.max_width = 16;
    cfg.display.max_height = 16;
    cfg.display.au_scratch = f.au;
    cfg.display.au_scratch_size = sizeof f.au;
    cfg.display.decode_yuv420 = fake_decode;
    cfg.display.touch_read_reg = fake_touch_reg;
    cfg.display.touch_x_reg = 1;
    cfg.display.touch_y_reg = 2;
    cfg.display.touch_status_reg = 3;
    cfg.display.touch_x_mask = 0x0fff;
    cfg.display.touch_y_mask = 0x0fff;
    cfg.display.touch_pressed_mask = 0x8000;
    cfg.display.touch_x_min = 0;
    cfg.display.touch_x_max = 1000;
    cfg.display.touch_y_min = 0;
    cfg.display.touch_y_max = 1000;

    cfg.audio.ctx = &f;
    cfg.audio.read32 = fake_read32;
    cfg.audio.write32 = fake_write32;
    cfg.audio.time_ms = fake_time;
    cfg.audio.pcm_start = fake_pcm_start;
    cfg.audio.pcm_write = fake_pcm_write;
    cfg.audio.pcm_stop = fake_pcm_stop;
    cfg.audio.mic_start = fake_mic_start;
    cfg.audio.mic_read = fake_mic_read;
    cfg.audio.mic_stop = fake_mic_stop;
    cfg.audio.output_reg = 1;
    cfg.audio.output_gain_mask = 0x00ff;
    cfg.audio.output_gain_shift = 0;
    cfg.audio.output_gain_max = 255;
    cfg.audio.output_mute_mask = 0x0100;
    cfg.audio.output_mute_value = 0x0100;
    cfg.audio.route_reg = 2;
    cfg.audio.route_mask = 0x0200;
    cfg.audio.route_carplay_value = 0x0200;
    cfg.audio.route_oem_value = 0x0000;
    cfg.audio.bt_enabled_reg = 3;
    cfg.audio.bt_enabled_mask = 0x0001;
    cfg.audio.bt_connected_reg = 3;
    cfg.audio.bt_connected_mask = 0x0002;
    cfg.audio.bt_profile_reg = 3;
    cfg.audio.bt_profile_mask = 0x0030;
    cfg.audio.bt_profile_shift = 4;
    cfg.audio.rear_reg = 4;
    cfg.audio.rear_mask = 0x0001;
    cfg.audio.rear_active_value = 0x0001;
    cfg.audio.rear_inactive_value = 0x0000;
    cfg.audio.initial_gain = 500;
    cfg.audio.pcm_big_endian = 0;
    cfg.audio.pcm_scratch = f.pcm;
    cfg.audio.pcm_scratch_size = sizeof f.pcm;

    cfg.state_dir = "/tmp/jarmin-boardprofile";
    cfg.width = 640;
    cfg.height = 480;
    cfg.fps = 30;
    cfg.open_phone = fake_open_phone;
    cfg.close_phone = fake_close_phone;
    cfg.preflight = fake_preflight;
    cfg.audio_config = fake_audio_config;
    cfg.audio_frame = fake_audio_frame;
    cfg.audio_reset = fake_audio_reset;
    cfg.state = fake_state;

    cfg.net.ctx = &f;
    cfg.net.ncm_bind = fake_ncm_bind;
    cfg.net.ncm_unbind = fake_ncm_unbind;
    cfg.net.tcp_listen = fake_tcp_listen;
    cfg.net.tcp_accept = fake_tcp_accept;
    cfg.net.tcp_read = fake_tcp_read;
    cfg.net.tcp_write = fake_tcp_write;
    cfg.net.tcp_stop = fake_tcp_stop;
    cfg.net.tcp_close = fake_tcp_close;
    cfg.net.udp_bind = fake_udp_bind;
    cfg.net.udp_recv = fake_udp_recv;
    cfg.net.udp_reply = fake_udp_reply;
    cfg.net.udp_close = fake_udp_close;

    cfg.certificate = certificate;
    cfg.certificate_length = sizeof certificate;
    cfg.signer = fake_signer;
    cfg.signer_ctx = &f;

    cfg.settings_read = fake_settings_read;
    cfg.settings_write = fake_settings_write;
    cfg.eventlog_read = fake_eventlog_read;
    cfg.eventlog_write = fake_eventlog_write;
    cfg.backup_open_write = fake_backup_open_write;
    cfg.backup_write = fake_backup_write;
    cfg.backup_close_write = fake_backup_close_write;
    cfg.backup_open_read = fake_backup_open_read;
    cfg.backup_read = fake_backup_read;
    cfg.backup_close_read = fake_backup_close_read;
    cfg.backup_path = "/tmp/jarmin-boardprofile/settings.bin";

    cfg.button_read = fake_button_read;
    cfg.button_debounce_ms = 20;
    cfg.button_long_ms = 800;
    cfg.volume_keys_read = fake_volume_read;
    cfg.volume_debounce_ms = 20;
    cfg.volume_step = 50;
    cfg.volume_min_gain = 50;
    cfg.volume_max_gain = 1000;

    cfg.thermal_read = fake_thermal_read;
    cfg.thermal_shutdown = fake_thermal_shutdown;
    cfg.thermal_warning_mc = 70000;
    cfg.thermal_critical_mc = 85000;
    cfg.thermal_hysteresis_mc = 5000;
    cfg.thermal_confirm_samples = 3;
    cfg.thermal_interval_ms = 1000;

    cfg.screen_clear = fake_screen_clear;
    cfg.screen_fill = fake_screen_fill;
    cfg.screen_line = fake_screen_line;
    cfg.screen_circle = fake_screen_circle;
    cfg.screen_text = fake_screen_text;
    cfg.screen_present = fake_screen_present;
    cfg.calibration_timeout_ms = 30000;
    cfg.calibration_success_ms = 1500;
}

static void test_full_connection(void)
{
    reset_env();
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    assert(jr_boardprofile407_slot(&profile) == 0);
    assert(jr_boardprofile407_usb(&profile) != NULL);
    assert(jr_boardprofile407_usb(&profile)->cfg.slot == 0);
    assert(jr_boardprofile407_board(&profile) != NULL);
    assert(jr_boardprofile407_display(&profile) != NULL);
    assert(jr_boardprofile407_audio(&profile) != NULL);
    assert(jr_display_backend407_active(&profile.display));
    assert(jr_audio_backend407_active(&profile.audio));
    const struct jr_r8_board_hw *hw = profile.board.hw;
    assert(hw && hw == jr_r8_usb407_board_hw(&profile.r8));
    assert(hw->read16 && hw->write16 && hw->port0_route_slot &&
           hw->ep0_install && hw->pull_up && hw->drain &&
           hw->host_restore);

    const struct jr_assembly407_ops *ops = jr_boardprofile407_ops(&profile);
    assert(ops == &profile.ops);
    assert(ops->display_override == jr_display_backend407_ops(&profile.display));
    assert(ops->media_override ==
           jr_audio_backend407_media_ops(&profile.audio));
    assert(ops->oem_override == jr_audio_backend407_oem_ops(&profile.audio));
    assert(ops->usb_board == &profile.board);
    assert(ops->usb_slot == 0);
    assert(ops->usb_generation == 1);
    assert(ops->open_phone && ops->close_phone && ops->audio_config &&
           ops->audio_frame && ops->audio_reset && ops->state);
    assert(ops->settings_read && ops->settings_write);
    assert(ops->eventlog_read && ops->eventlog_write);
    assert(ops->backup_open_write && ops->backup_write &&
           ops->backup_close_write && ops->backup_open_read &&
           ops->backup_read && ops->backup_close_read);
    assert(ops->button_read && ops->volume_keys_read);
    assert(ops->thermal_read && ops->thermal_time_ms &&
           ops->thermal_shutdown);
    assert(ops->screen_clear && ops->screen_fill && ops->screen_line &&
           ops->screen_circle && ops->screen_text && ops->screen_present);
    assert(ops->touch_read);
    assert(ops->backup_path && ops->state_dir);
    assert(ops->width == 640 && ops->height == 480 && ops->fps == 30);
    assert(ops->target.radio_release == JR_TARGET407_RADIO_RELEASE &&
           ops->target.garmin_version == JR_TARGET407_GARMIN_VERSION);

    uint8_t data[4] = {1, 2, 3, 4};
    assert(ops->settings_write(ops->ctx, data, sizeof data) == 1);
    assert(f.settings_write_calls == 1);
    assert(ops->button_read(ops->ctx) == 0);
    assert(f.button_read_calls == 1);
    assert(ops->volume_keys_read(ops->ctx) == 0);
    assert(f.volume_read_calls == 1);
    int32_t temp = 0;
    assert(ops->thermal_read(ops->ctx, &temp) == 1 && temp == 25000);
    assert(f.thermal_read_calls == 1);
    ops->screen_clear(ops->ctx, 0x1234);
    assert(f.screen_clear_calls == 1);
    ops->audio_frame(ops->ctx, data, sizeof data, 7);
    assert(f.audio_frame_calls == 1);
    struct rhb_phone phone;
    struct jr_device_stream stream;
    memset(&phone, 0, sizeof phone);
    memset(&stream, 0, sizeof stream);
    assert(ops->open_phone(ops->ctx, 7, 1, &phone, &stream) == 1);
    assert(f.open_phone_calls == 1);
    assert(ops->preflight(ops->ctx) == 1 && f.preflight_calls == 1);

    /* Dashboard slot 0 is the selected and only supported R8 slot. */
    assert(profile.board.board.acquire(&profile.board, 0, 1) == 0);
    assert(f.route_calls == 1 && f.route_slot == 0 &&
           f.route_generation == 1);
    assert(profile.board.slot == 0);
    assert(profile.board.board.acquire(&profile.board, 1, 1) == -1);
    assert(profile.board.board.finish(&profile.board) == 0);
    assert(profile.board.owned == 0);

    /* The provider may supply the 16-bit window through either a register
     * pointer or the read16/write16 callback pair. */
    struct jr_boardprofile407_config callback_window = cfg;
    callback_window.r8_regs = NULL;
    callback_window.r8_read16 = fake_r8_read16;
    callback_window.r8_write16 = fake_r8_write16;
    struct jr_boardprofile407 local;
    assert(jr_boardprofile407_init(&local, &callback_window) ==
           JR_BOARDPROFILE407_OK);
    assert(local.r8.cfg.read16 == fake_r8_read16);
    assert(local.r8.cfg.write16 == fake_r8_write16);
}

static void test_receiver_start(void)
{
    reset_env();
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    struct jr_receiver407 receiver;
    memset(&receiver, 0, sizeof receiver);
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_boot407_status st;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(&st, 0, sizeof st);
    struct jr_provider407_boot_input input;
    memset(&input, 0, sizeof input);
    input.reference_ticks = 1000;
    input.reference_ms = 1000;
    input.tick_getter = fake_tick_getter;
    input.current_task = fake_current_task;
    input.create_task = fake_create_task;
    assert(jr_boardprofile407_start(&profile, &receiver, &input, &client,
                                    &front, &st) == 0);
    assert(st.result == 0);
    assert(jr_receiver407_started(&receiver) == 1);
    assert(jr_assembly407_booted(&receiver.assembly) == 1);
    assert(jr_boardprofile407_started(&profile) == 1);
    const struct rhb_bridge_v1 *bridge =
        jr_assembly407_bridge(&receiver.assembly);
    assert(bridge && profile.board.bridge == bridge);
    assert(receiver.assembly_ops.display_override == profile.ops.display_override);
    assert(receiver.assembly_ops.media_override == profile.ops.media_override);
    assert(receiver.assembly_ops.oem_override == profile.ops.oem_override);
    assert(receiver.assembly_ops.usb_board == &profile.board);
    assert(receiver.assembly_ops.usb_slot == 0);
    assert(receiver.assembly.selftest_enabled == 1);
    assert(receiver.assembly.usbguard_enabled == 1);
    assert(receiver.assembly.display.display_owned == 0);
    assert(jr_receiver407_shutdown(&receiver) == 0);
    assert(jr_receiver407_started(&receiver) == 0);
}

static void expect_error(const struct jr_boardprofile407_config *bad,
                         int expected, const char *name)
{
    struct jr_boardprofile407 local;
    int rc = jr_boardprofile407_init(&local, bad);
    if (rc != expected || !strcmp(jr_boardprofile407_error_name(rc), "") ||
        strcmp(jr_boardprofile407_error_name(rc), name) != 0) {
        fprintf(stderr, "expected %d/%s got %d/%s\n", expected, name, rc,
                jr_boardprofile407_error_name(rc));
        assert(0);
    }
    assert(jr_boardprofile407_ops(&local) == NULL);
}

static void test_target_gate(void)
{
    reset_env();
    cfg.target.radio_release = 500101;
    cfg.target.garmin_version = 511;
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    struct jr_receiver407 receiver;
    memset(&receiver, 0, sizeof receiver);
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_boot407_status st;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(&st, 0, sizeof st);
    struct jr_provider407_boot_input input;
    memset(&input, 0, sizeof input);
    input.reference_ticks = 1000;
    input.reference_ms = 1000;
    input.tick_getter = fake_tick_getter;
    input.current_task = fake_current_task;
    input.create_task = fake_create_task;
    assert(jr_boardprofile407_start(&profile, &receiver, &input, &client,
                                    &front, &st) == JR_ASSEMBLY407_ERR_TARGET);
    assert(st.result == JR_ASSEMBLY407_ERR_TARGET && st.stage_name &&
           !strcmp(st.stage_name, "target-version"));
    assert(jr_receiver407_started(&receiver) == 0);
    assert(jr_boardprofile407_started(&profile) == 0);
    assert(jr_assembly407_target_result(&receiver.assembly) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(strstr(jr_assembly407_target_status(&receiver.assembly),
                  "50.01.01/5.11"));
    assert(f.settings_read_calls == 0 && f.open_phone_calls == 0 &&
           f.thermal_read_calls == 0 && f.screen_clear_calls == 0 &&
           f.usb_ready_calls == 0);
}

static void test_incomplete_callbacks(void)
{
    reset_env();
    assert(jr_boardprofile407_init(NULL, &cfg) ==
           JR_BOARDPROFILE407_ERR_INPUT);
    assert(jr_boardprofile407_init(&profile, NULL) ==
           JR_BOARDPROFILE407_ERR_INPUT);
    assert(jr_boardprofile407_ops(&profile) == NULL);

    struct jr_boardprofile407_config bad;
    bad = cfg;
    bad.r8_regs = NULL;
    bad.r8_read16 = NULL;
    bad.r8_write16 = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_R8, "r8");
    bad = cfg;
    bad.port0_route = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_R8, "r8");
    bad = cfg;
    bad.time_ms = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_R8, "r8");
    bad = cfg;
    bad.slot = 2;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_R8, "r8");

    bad = cfg;
    bad.usb_ready = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_USB, "usb");
    bad = cfg;
    bad.usb_error_limit = 33;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_USB, "usb");

    bad = cfg;
    bad.display.decode_yuv420 = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_DISPLAY, "display");
    bad = cfg;
    bad.display.lcd_framebuffer = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_DISPLAY, "display");

    bad = cfg;
    bad.audio.pcm_write = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_AUDIO, "audio");
    bad = cfg;
    bad.audio.output_gain_mask = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_AUDIO, "audio");

    bad = cfg;
    bad.audio.route_mask = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_OEM, "oem");
    bad = cfg;
    bad.audio.rear_mask = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_OEM, "oem");
    bad = cfg;
    bad.audio.bt_profile_mask = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_OEM, "oem");

    bad = cfg;
    bad.settings_write = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_STORAGE, "storage");
    bad = cfg;
    bad.backup_read = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_STORAGE, "storage");
    bad = cfg;
    bad.backup_path = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_STORAGE, "storage");

    bad = cfg;
    bad.button_read = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_BUTTON, "button");
    bad = cfg;
    bad.button_long_ms = bad.button_debounce_ms;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_BUTTON, "button");
    bad = cfg;
    bad.volume_keys_read = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_BUTTON, "button");

    bad = cfg;
    bad.thermal_shutdown = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_THERMAL, "thermal");
    bad = cfg;
    bad.thermal_hysteresis_mc = 20000;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_THERMAL, "thermal");
    bad = cfg;
    bad.thermal_confirm_samples = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_THERMAL, "thermal");

    bad = cfg;
    bad.open_phone = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_PHONE, "phone");
    bad = cfg;
    bad.state_dir = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_PHONE, "phone");

    bad = cfg;
    bad.net.udp_reply = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_NET, "net");
    bad = cfg;
    bad.net.tcp_listen = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_NET, "net");

    bad = cfg;
    bad.signer = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_IDENTITY, "identity");
    bad = cfg;
    bad.certificate = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_IDENTITY, "identity");

    bad = cfg;
    bad.screen_line = NULL;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_SCREEN, "screen");
    bad = cfg;
    bad.calibration_timeout_ms = 0;
    expect_error(&bad, JR_BOARDPROFILE407_ERR_SCREEN, "screen");
}

static void fill_boot_input(struct jr_provider407_boot_input *input)
{
    memset(input, 0, sizeof *input);
    input->reference_ticks = 1000;
    input->reference_ms = 1000;
    input->tick_getter = fake_tick_getter;
    input->current_task = fake_current_task;
    input->create_task = fake_create_task;
}

static int start_booted_receiver(struct jr_receiver407 *receiver,
                                 struct jr_boot407_status *st)
{
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_provider407_boot_input input;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(st, 0, sizeof *st);
    fill_boot_input(&input);
    return jr_boardprofile407_start(&profile, receiver, &input, &client,
                                    &front, st);
}

static void test_receiver_boot_integration(void)
{
    reset_env();
    /* Simulated RHB board OEM state: BT enabled/connected/profile 3 and rear
     * camera active. These are host fake values, not physical measurements. */
    f.regs[3] = 0x0033;
    f.regs[4] = 0x0001;
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    struct jr_receiver407 receiver;
    memset(&receiver, 0, sizeof receiver);
    struct jr_boot407_status st;
    assert(start_booted_receiver(&receiver, &st) == 0);
    assert(st.result == 0 && st.stage == JR_BOOT407_STAGE_READY &&
           st.stage_name && !strcmp(st.stage_name, "ready"));
    assert(jr_receiver407_started(&receiver) == 1);
    assert(jr_assembly407_booted(&receiver.assembly) == 1);
    assert(jr_boardprofile407_started(&profile) == 1);
    assert(profile.r8.cfg.slot == 0 && profile.board.slot == 0);
    assert(receiver.assembly_ops.usb_slot == 0);
    assert(receiver.assembly_ops.usb_generation == 1);
    assert(receiver.assembly_ops.usb_board == &profile.board);

    /* Dashboard slot 0 is selected by the R8 board profile. */
    unsigned routes = (unsigned)f.route_calls;
    assert(profile.board.board.acquire(&profile.board, 0, 1) == 0);
    assert(f.route_calls == (int)routes + 1 && f.route_slot == 0 &&
           f.route_generation == 1);
    assert(profile.board.slot == 0);
    assert(profile.board.board.acquire(&profile.board, 1, 1) == -1);
    assert(profile.board.board.finish(&profile.board) == 0);

    /* Self-test screen opens, reads the read-only dashboard probe and
     * closes without disturbing the booted receiver. */
    int clears = f.screen_clear_calls;
    routes = (unsigned)f.route_calls;
    assert(jr_assembly407_selftest_open(&receiver.assembly) == 1);
    assert(jr_assembly407_selftest_running(&receiver.assembly) == 1);
    assert(f.screen_clear_calls > clears);
    assert(f.route_calls == (int)routes + 1 && f.route_slot == 0);
    assert(receiver.assembly.selftest.row_status[
               JR_SELFTEST407_ROW_USB_DASHBOARD] == JR_SELFTEST407_PASS);
    assert(!strcmp(receiver.assembly.selftest.row_reason[
                       JR_SELFTEST407_ROW_USB_DASHBOARD],
                   "slot0 route ok"));
    assert(jr_assembly407_selftest_close(&receiver.assembly) == 1);
    assert(jr_assembly407_selftest_running(&receiver.assembly) == 0);
    assert(jr_receiver407_started(&receiver) == 1);

    /* Simulated CarPlay ownership: display/audio route and OEM BT/rear state
     * change during the session, then shutdown restores all of them. */
    const struct rhb_bridge_v1 *bridge =
        jr_assembly407_bridge(&receiver.assembly);
    assert(bridge && bridge->display_allowed);
    int releases = f.panel_release_calls;
    assert(bridge->display_allowed(bridge->ctx) == 1);
    assert(receiver.assembly.display.display_owned == 1);
    assert(jr_oem407_stage(&receiver.assembly.oem) == JR_OEM407_CARPLAY);
    f.regs[3] = 0x0000;
    f.regs[4] = 0x0000;
    f.regs[2] = cfg.audio.route_carplay_value;
    assert(jr_receiver407_shutdown(&receiver) == 0);
    assert(jr_receiver407_started(&receiver) == 0);
    assert(jr_boardprofile407_started(&profile) == 0);
    assert(jr_oem407_stage(&receiver.assembly.oem) == JR_OEM407_OEM);
    assert(receiver.assembly.display.display_owned == 0);
    assert(f.panel_release_calls > releases);
    assert(f.regs[3] == 0x0033);
    assert(f.regs[4] == 0x0001);
    assert((f.regs[2] & cfg.audio.route_mask) ==
           (cfg.audio.route_oem_value & cfg.audio.route_mask));
}

static void test_receiver_incomplete_callback(void)
{
    reset_env();
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    struct jr_receiver407 receiver;
    memset(&receiver, 0, sizeof receiver);
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_boot407_status st;
    struct jr_provider407_boot_input input;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(&st, 0, sizeof st);
    fill_boot_input(&input);
    struct jr_assembly407_ops bad = profile.ops;
    bad.thermal_read = NULL;
    assert(jr_receiver407_start(&receiver, &input, &bad, &client, &front,
                                &st) == JR_ASSEMBLY407_ERR_THERMAL);
    assert(st.result == JR_ASSEMBLY407_ERR_THERMAL && st.stage_name &&
           !strcmp(st.stage_name, "assembly-thermal"));
    assert(jr_receiver407_started(&receiver) == 0);

    struct jr_boardprofile407 local;
    struct jr_boardprofile407_config bad_cfg = cfg;
    bad_cfg.audio.pcm_write = NULL;
    assert(jr_boardprofile407_init(&local, &bad_cfg) ==
           JR_BOARDPROFILE407_ERR_AUDIO);
    bad_cfg = cfg;
    bad_cfg.display.decode_yuv420 = NULL;
    assert(jr_boardprofile407_init(&local, &bad_cfg) ==
           JR_BOARDPROFILE407_ERR_DISPLAY);
}

static void test_receiver_target_5_11(void)
{
    reset_env();
    cfg.target.radio_release = 500101;
    cfg.target.garmin_version = 511;
    assert(jr_boardprofile407_init(&profile, &cfg) == JR_BOARDPROFILE407_OK);
    struct jr_receiver407 receiver;
    memset(&receiver, 0, sizeof receiver);
    struct jr_boot407_status st;
    assert(start_booted_receiver(&receiver, &st) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(st.result == JR_ASSEMBLY407_ERR_TARGET && st.stage_name &&
           !strcmp(st.stage_name, "target-version"));
    assert(jr_receiver407_started(&receiver) == 0);
    assert(jr_boardprofile407_started(&profile) == 0);
    assert(jr_assembly407_target_result(&receiver.assembly) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(strstr(jr_assembly407_target_status(&receiver.assembly),
                  "50.01.01/5.11"));
    assert(f.settings_read_calls == 0 && f.open_phone_calls == 0 &&
           f.screen_clear_calls == 0 && f.thermal_read_calls == 0 &&
           f.usb_ready_calls == 0);
}

int main(void)
{
    test_full_connection();
    test_receiver_start();
    test_target_gate();
    test_incomplete_callbacks();
    test_receiver_boot_integration();
    test_receiver_incomplete_callback();
    test_receiver_target_5_11();
    puts("PASS receiver407: simulated RHB board receiver boot, dashboard slot, "
         "self-test and OEM restore (no physical witness)");
    return 0;
}
