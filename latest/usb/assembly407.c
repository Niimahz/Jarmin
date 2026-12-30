#include "assembly407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

static int fail(struct jr_boot407_status *status, int error, const char *name)
{
    if (status) {
        status->result = error;
        status->stage = JR_BOOT407_STAGE_NONE;
        status->stage_name = name;
    }
    return error;
}

static void copy_net(struct rhb_net *dst, const struct rhb_net *src)
{
    dst->ctx = src->ctx;
    dst->tcp_listen = src->tcp_listen;
    dst->tcp_accept = src->tcp_accept;
    dst->tcp_read = src->tcp_read;
    dst->tcp_write = src->tcp_write;
    dst->tcp_stop = src->tcp_stop;
    dst->tcp_close = src->tcp_close;
    dst->udp_bind = src->udp_bind;
    dst->udp_recv = src->udp_recv;
    dst->udp_reply = src->udp_reply;
    dst->udp_close = src->udp_close;
}

static void copy_identity(struct rhb_identity *dst,
                          const struct rhb_identity *src)
{
    dst->ctx = src->ctx;
    dst->protocol_major = src->protocol_major;
    dst->certificate = src->certificate;
    dst->sign_digest = src->sign_digest;
}

static void copy_boot_interface(struct jr_boot407_interface *dst,
                                const struct jr_boot407_interface *src)
{
    dst->tasks.ctx = src->tasks.ctx;
    dst->tasks.create = src->tasks.create;
    dst->tasks.wait = src->tasks.wait;
    dst->tasks.destroy_finished = src->tasks.destroy_finished;
    dst->tasks.current = src->tasks.current;
    dst->allocator.ctx = src->allocator.ctx;
    dst->allocator.alloc = src->allocator.alloc;
    dst->allocator.free = src->allocator.free;
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        dst->runtime_slots[i] = src->runtime_slots[i];
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        dst->platform_slots[i] = src->platform_slots[i];
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        dst->io_slots[i] = src->io_slots[i];
    dst->gate.admit = src->gate.admit;
    dst->gate.ctx = src->gate.ctx;
    dst->entropy = src->entropy;
    dst->entropy_ctx = src->entropy_ctx;
    dst->tick_hz = src->tick_hz;
    dst->bridge = NULL;
}

/* Platform display/video/touch adapters. */
static int platform_display_allowed(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_allowed) return 0;
    return a->ops->display_allowed(a->ops->ctx) ? 1 : 0;
}

static void platform_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_restore) return;
    a->ops->display_restore(a->ops->ctx);
}

static int platform_decode(void *ctx, const uint8_t *au, size_t len,
                           unsigned width, unsigned height,
                           const uint8_t **rgb, unsigned *ow, unsigned *oh)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->decode) return 0;
    return a->ops->decode(a->ops->ctx, au, len, width, height, rgb, ow, oh);
}

static int platform_present(void *ctx, const uint8_t *pixels,
                            unsigned width, unsigned height)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->present_rgb565) return 0;
    return a->ops->present_rgb565(a->ops->ctx, pixels, width, height) ? 1 : 0;
}

static int platform_touch_read(void *ctx, uint16_t *x, uint16_t *y,
                               int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->touch_read) return -1;
    return a->ops->touch_read(a->ops->ctx, x, y, pressed);
}

static void platform_video_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->video_reset)
        a->ops->video_reset(a->ops->ctx);
}

static void platform_video_flush(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->video_flush)
        a->ops->video_flush(a->ops->ctx);
}

static int platform_backlight(void *ctx, unsigned level)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backlight) return 0;
    return a->ops->backlight(a->ops->ctx, level) ? 1 : 0;
}

static uint32_t platform_display_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_time_ms) return 0;
    return a->ops->display_time_ms(a->ops->ctx);
}

static int platform_ambient_read(void *ctx, unsigned *level)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->ambient_read || !level) return 0;
    return a->ops->ambient_read(a->ops->ctx, level) ? 1 : 0;
}

/* Platform PCM output/microphone adapters. */
static int platform_pcm_open(void *ctx, int rate, int channels, int big_endian)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_open) return 0;
    return a->ops->pcm_open(a->ops->ctx, rate, channels, big_endian) ? 1 : 0;
}

static int platform_pcm_write(void *ctx, const uint8_t *pcm, size_t frames,
                              uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_write) return 0;
    return a->ops->pcm_write(a->ops->ctx, pcm, frames, timestamp) ? 1 : 0;
}

static void platform_pcm_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->pcm_close)
        a->ops->pcm_close(a->ops->ctx);
}

static int platform_mic_open(void *ctx, int rate, int channels, int big_endian)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_open) return 0;
    return a->ops->mic_open(a->ops->ctx, rate, channels, big_endian) ? 1 : 0;
}

static int platform_mic_read(void *ctx, uint8_t *pcm, size_t cap_frames,
                             size_t *frames)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_read) return 0;
    return a->ops->mic_read(a->ops->ctx, pcm, cap_frames, frames) ? 1 : 0;
}

static void platform_mic_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->mic_close)
        a->ops->mic_close(a->ops->ctx);
}

static int platform_mic_config(void *ctx,
                               struct jr_media407_mic_config *config)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_config) return 0;
    return a->ops->mic_config(a->ops->ctx, config) ? 1 : 0;
}

static int platform_pcm_control(void *ctx, int muted, unsigned gain)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_control) return 0;
    return a->ops->pcm_control(a->ops->ctx, muted, gain) ? 1 : 0;
}

static void platform_pcm_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->audio_reset)
        a->ops->audio_reset(a->ops->ctx);
}

static uint32_t platform_audio_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_time_ms) return 0;
    return a->ops->audio_time_ms(a->ops->ctx);
}

static int platform_settings_read(void *ctx, uint8_t *buf, size_t cap,
                                  size_t *length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->settings_read) return 0;
    return a->ops->settings_read(a->ops->ctx, buf, cap, length) ? 1 : 0;
}

static int platform_settings_write(void *ctx, const uint8_t *buf,
                                   size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->settings_write) return 0;
    return a->ops->settings_write(a->ops->ctx, buf, length) ? 1 : 0;
}

static void platform_screen_clear(void *ctx, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_clear)
        a->ops->screen_clear(a->ops->ctx, color);
}

static void platform_screen_fill(void *ctx, int x, int y, int w, int h,
                                 uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_fill)
        a->ops->screen_fill(a->ops->ctx, x, y, w, h, color);
}

static void platform_screen_line(void *ctx, int x1, int y1, int x2, int y2,
                                 int thickness, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_line)
        a->ops->screen_line(a->ops->ctx, x1, y1, x2, y2, thickness, color);
}

static void platform_screen_circle(void *ctx, int cx, int cy, int radius,
                                   int thickness, int filled, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_circle)
        a->ops->screen_circle(a->ops->ctx, cx, cy, radius, thickness,
                              filled, color);
}

static void platform_screen_text(void *ctx, int x, int y, const char *text,
                                 uint32_t color, int scale)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_text)
        a->ops->screen_text(a->ops->ctx, x, y, text, color, scale);
}

static int platform_screen_present(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->screen_present) return 0;
    return a->ops->screen_present(a->ops->ctx) ? 1 : 0;
}

static int calibration_save(void *ctx, uint16_t x_min, uint16_t x_max,
                            uint16_t y_min, uint16_t y_max, int swap_xy,
                            int invert_x, int invert_y)
{
    struct jr_assembly407 *a = ctx;
    return jr_assembly407_set_touch_settings(a, x_min, x_max, y_min, y_max,
                                             swap_xy, invert_x, invert_y);
}

static int platform_backup_open_write(void *ctx, const char *path)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_open_write) return 0;
    return a->ops->backup_open_write(a->ops->ctx, path) ? 1 : 0;
}

static int platform_backup_write(void *ctx, const uint8_t *data,
                                 size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_write) return 0;
    return a->ops->backup_write(a->ops->ctx, data, length) ? 1 : 0;
}

static void platform_backup_close_write(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->backup_close_write)
        a->ops->backup_close_write(a->ops->ctx);
}

static int platform_backup_open_read(void *ctx, const char *path,
                                     size_t *size)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_open_read) return 0;
    return a->ops->backup_open_read(a->ops->ctx, path, size) ? 1 : 0;
}

static int platform_backup_read(void *ctx, uint8_t *buffer, size_t cap,
                                size_t *length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_read) return 0;
    return a->ops->backup_read(a->ops->ctx, buffer, cap, length) ? 1 : 0;
}

static void platform_backup_close_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->backup_close_read)
        a->ops->backup_close_read(a->ops->ctx);
}

static void copy_settings_data(struct jr_settings407_data *dst,
                               const struct jr_settings407_data *src)
{
    dst->touch_x_min = src->touch_x_min;
    dst->touch_x_max = src->touch_x_max;
    dst->touch_y_min = src->touch_y_min;
    dst->touch_y_max = src->touch_y_max;
    dst->swap_xy = src->swap_xy;
    dst->invert_x = src->invert_x;
    dst->invert_y = src->invert_y;
    dst->pcm_big_endian = src->pcm_big_endian;
    dst->pcm_rate = src->pcm_rate;
    dst->pcm_channels = src->pcm_channels;
    dst->output_gain = src->output_gain;
    dst->output_muted = src->output_muted;
    dst->mic = src->mic;
    dst->backlight_normal = src->backlight_normal;
    dst->backlight_dim = src->backlight_dim;
    dst->idle_dim_ms = src->idle_dim_ms;
    dst->idle_off_ms = src->idle_off_ms;
    dst->ambient_min = src->ambient_min;
    dst->ambient_max = src->ambient_max;
}

static int apply_display_power(struct jr_assembly407 *a,
                               const struct jr_settings407_data *data)
{
    if (!a || !data) return 0;
    return jr_display407_configure_power(&a->display,
                                         data->backlight_normal,
                                         data->backlight_dim,
                                         data->idle_dim_ms, data->idle_off_ms,
                                         data->ambient_min, data->ambient_max);
}

static int apply_settings_data(struct jr_assembly407 *a,
                               const struct jr_settings407_data *data)
{
    if (!a || !a->active || !a->settings_enabled || !data) return 0;
    const struct jr_settings407_data *current =
        jr_settings407_data(&a->settings);
    if (!current) return 0;
    struct jr_settings407_data old;
    copy_settings_data(&old, current);
    if (!jr_settings407_import(&a->settings, data)) return 0;
    if (!jr_display407_calibrate(&a->display, data->touch_x_min,
                                 data->touch_x_max, data->touch_y_min,
                                 data->touch_y_max, data->swap_xy,
                                 data->invert_x, data->invert_y)) {
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels)) {
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_configure_mic(&a->media, &data->mic)) {
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_set_output(&a->media, data->output_gain,
                                data->output_muted)) {
        (void)jr_media407_configure_mic(&a->media, &old.mic);
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!apply_display_power(a, data)) {
        (void)jr_media407_set_output(&a->media, old.output_gain,
                                     old.output_muted);
        (void)jr_media407_configure_mic(&a->media, &old.mic);
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    int be = jr_media407_pcm_big_endian(&a->media);
    a->media_ops.pcm_big_endian = be;
    a->bridge_ops.pcm_big_endian = be;
    a->bridge.table.media.pcm_big_endian = be;
    return 1;
}

static int backup_apply(void *ctx, const struct jr_settings407_data *data)
{
    return apply_settings_data(ctx, data);
}

/* Platform OEM adapters. Display restore is driven by display407 during the
 * coordinated session restore unless display ownership is already released. */
static int platform_bluetooth_get(void *ctx, struct jr_oem407_bluetooth *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->bluetooth_get) return 0;
    return a->ops->bluetooth_get(a->ops->ctx, out) ? 1 : 0;
}

static int platform_bluetooth_set(void *ctx,
                                  const struct jr_oem407_bluetooth *state)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->bluetooth_set) return 0;
    return a->ops->bluetooth_set(a->ops->ctx, state) ? 1 : 0;
}

static int platform_rear_camera_get(void *ctx, int *active)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->rear_camera_get) return 0;
    return a->ops->rear_camera_get(a->ops->ctx, active) ? 1 : 0;
}

static int platform_rear_camera_set(void *ctx, int active)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->rear_camera_set) return 0;
    return a->ops->rear_camera_set(a->ops->ctx, active) ? 1 : 0;
}

static int platform_audio_route_oem(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_route_oem) return 0;
    return a->ops->audio_route_oem(a->ops->ctx) ? 1 : 0;
}

static uint32_t platform_oem_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->oem_time_ms) return 0;
    return a->ops->oem_time_ms(a->ops->ctx);
}

static void oem_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    if (a->display.display_owned) return;
    if (a->ops->display_restore)
        a->ops->display_restore(a->ops->ctx);
}

/* Session coordination across display, audio/microphone and OEM state. */
static void session_stop_audio(struct jr_assembly407 *a)
{
    if (!a) return;
    jr_media407_stop_pcm(&a->media);
    jr_media407_mic_stop(&a->media);
}

static int session_display_allowed(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    if (!jr_display407_display_allowed(&a->display)) return 0;
    if (!jr_oem407_carplay(&a->oem)) {
        if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
            jr_oem407_return_oem(&a->oem);
        jr_display407_display_restore(&a->display);
        return 0;
    }
    if (a->ops->mic_rate > 0 || a->ops->mic_channels > 0) {
        if (!jr_media407_mic_start(&a->media, a->ops->mic_rate,
                                   a->ops->mic_channels,
                                   a->ops->mic_timestamp)) {
            jr_oem407_return_oem(&a->oem);
            jr_display407_display_restore(&a->display);
            return 0;
        }
    }
    (void)jr_media407_unmute_output(&a->media);
    return 1;
}

static void session_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_return_oem(&a->oem);
    if (a->display.display_owned)
        jr_display407_display_restore(&a->display);
}

/* Physical OEM/rear-camera key actions. A short press toggles the OEM/rear
 * camera input; a long press ends the CarPlay session and restores display,
 * rear camera and factory Bluetooth through oem407. */
static void end_carplay_session(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->ops) return;
    if (a->bridge.active) {
        const struct rhb_bridge_v1 *base = jr_bridge407_bridge(&a->bridge);
        if (jr_bridge407_usb_open(&a->bridge) && base && base->usb_close)
            base->usb_close(base->ctx, &a->bridge.usb);
        if (jr_bridge407_display_owned(&a->bridge) && base &&
            base->display_restore)
            base->display_restore(base->ctx);
        else if (a->display.display_owned ||
                 jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
            session_display_restore(a);
    } else {
        session_display_restore(a);
    }
}

static void button_short_press(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return;
    int current = 0;
    if (!platform_rear_camera_get(a, &current)) return;
    platform_rear_camera_set(a, current ? 0 : 1);
}

static void button_long_press(void *ctx)
{
    end_carplay_session(ctx);
}

static int platform_thermal_read(void *ctx, int32_t *millic)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_read) return 0;
    return a->ops->thermal_read(a->ops->ctx, millic) ? 1 : 0;
}

static uint32_t platform_thermal_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_time_ms) return 0;
    return a->ops->thermal_time_ms(a->ops->ctx);
}

static void platform_thermal_shutdown(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_shutdown) return;
    a->ops->thermal_shutdown(a->ops->ctx);
}

/* Critical thermal action: fade and mute the audio output, end the CarPlay
 * session through the production path and restore display, rear camera and
 * factory Bluetooth through oem407; the thermal module then emits the
 * safe-shutdown signal. */
static int thermal_critical(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    jr_media407_mute_output(&a->media);
    end_carplay_session(a);
    if (!a->shutdown_backup_done && a->backup_enabled &&
        a->settings_enabled && a->ops->backup_path &&
        a->ops->backup_path[0]) {
        a->shutdown_backup_done = 1;
        (void)jr_backup407_write(&a->backup, &a->settings,
                                 a->ops->backup_path);
    }
    return 1;
}

static uint32_t platform_usb_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_time_ms) return 0;
    return a->ops->usb_time_ms(a->ops->ctx);
}

static int platform_usb_count(void *ctx, unsigned *count)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_count) return 0;
    return a->ops->usb_count(a->ops->ctx, count) ? 1 : 0;
}

static int platform_usb_ready(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_ready) return 0;
    return a->ops->usb_ready(a->ops->ctx);
}

static int guard_session_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    end_carplay_session(a);
    return 1;
}

static int guard_session_open(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    const struct rhb_bridge_v1 *base = jr_bridge407_bridge(&a->bridge);
    if (!base || !base->usb_open) return 0;
    struct rhb_phone phone;
    clear_bytes(&phone, sizeof phone);
    return base->usb_open(base->ctx, a->usb_phone_address,
                          (int)a->usb_phone_config, &phone) ? 1 : 0;
}

static int guard_oem_keep(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        (void)jr_oem407_guard(&a->oem);
    return 1;
}

static int guard_oem_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    if (a->display.display_owned ||
        jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        session_display_restore(a);
    return 1;
}

static int platform_button_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->button_read) return -1;
    int pressed = a->ops->button_read(a->ops->ctx);
    if (pressed > 0 && a->display.idle_enabled)
        (void)jr_display407_idle_wake(&a->display);
    return pressed;
}

static int platform_volume_keys_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->volume_keys_read) return -1;
    return a->ops->volume_keys_read(a->ops->ctx);
}

static int volkey_get_output(void *ctx, unsigned *gain, int *muted)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->settings_enabled || !gain || !muted)
        return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    *gain = data->output_gain;
    *muted = data->output_muted;
    return 1;
}

static int volkey_apply_output(void *ctx, unsigned gain, int muted)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return 0;
    return jr_assembly407_set_audio_output(a, gain, muted);
}

/* Bridge407 provider callbacks. */
static int bridge_open_phone(void *ctx, unsigned address, int config,
                             struct rhb_phone *phone,
                             struct jr_device_stream *stream)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->open_phone) return 0;
    if (!a->ops->open_phone(a->ops->ctx, address, config, phone, stream))
        return 0;
    if (a->usbguard_enabled) {
        a->usb_phone_address = address;
        a->usb_phone_config = (unsigned)config;
        if (!jr_usbguard407_bind_stream(&a->usbguard, stream)) {
            if (a->ops->close_phone) a->ops->close_phone(a->ops->ctx);
            return 0;
        }
    }
    return 1;
}

static void bridge_close_phone(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_disconnected(&a->oem);
    if (a->ops->close_phone) a->ops->close_phone(a->ops->ctx);
}

static int bridge_preflight(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (!a->ops->preflight) return 1;
    return a->ops->preflight(a->ops->ctx) ? 1 : 0;
}

static int bridge_audio_config(void *ctx, int rate, int channels, int format)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_config) return 0;
    return a->ops->audio_config(a->ops->ctx, rate, channels, format) ? 1 : 0;
}

static void bridge_audio_frame(void *ctx, const uint8_t *data, size_t length,
                               uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_frame) return;
    a->ops->audio_frame(a->ops->ctx, data, length, timestamp);
}

static void bridge_audio_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_reset) return;
    a->ops->audio_reset(a->ops->ctx);
}

static void bridge_state(void *ctx, unsigned state, const char *reason)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->state) return;
    a->ops->state(a->ops->ctx, state, reason);
}

static int bridge_ncm_prepare(void *ctx, const struct rhb_phone *phone,
                              const char *name, struct rhb_ncm *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_net407_ncm_prepare(&a->net, phone, name, out);
}

static int bridge_network_mac(void *ctx, const char *name, uint8_t mac[6])
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_net407_network_mac(&a->net, name, mac);
}

static int bridge_network_ipv6(void *ctx, const char *name, char *out,
                               size_t cap)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_net407_network_ipv6(&a->net, name, out, cap);
}

static void *bridge_mdns_start(void *ctx, const char *name, uint16_t port,
                               const char *const *records, size_t count)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return NULL;
    return jr_net407_mdns_start(&a->net, name, port, records, count);
}

static void bridge_mdns_stop(void *ctx, void *handle)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_net407_mdns_stop(&a->net, handle);
}

static int bridge_video_config(void *ctx, int width, int height, int fps,
                               const uint8_t *extra, size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_display407_video_config(&a->display, width, height, fps, extra,
                                      length);
}

static int bridge_video_frame(void *ctx, const uint8_t *data, size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_display407_video_frame(&a->display, data, length);
}

static void bridge_video_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_display407_video_reset(&a->display);
}

static void bridge_video_flush(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_display407_video_flush(&a->display);
}

static int bridge_poll(void *ctx, struct rhb_event *events, unsigned count)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return -1;
    return jr_display407_poll(&a->display, events, count);
}

static int bridge_open_pcm16(void *ctx, int rate, int channels)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_media407_open_pcm16(&a->media, rate, channels);
}

static int bridge_write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                              uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_media407_write_pcm16(&a->media, samples, frames, timestamp);
}

static void bridge_stop_pcm(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_media407_stop_pcm(&a->media);
}

static int prepare_display(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    struct jr_display407_ops *o = &a->display_ops;
    if (ops->display_override) {
        const struct jr_display407_ops *src = ops->display_override;
        if (!src->display_allowed || !src->display_restore || !src->decode ||
            !src->present_rgb565 || !src->touch_read || !src->au_scratch ||
            !src->au_scratch_size ||
            src->touch_x_max <= src->touch_x_min ||
            src->touch_y_max <= src->touch_y_min) return 0;
        *o = *src;
        return jr_display407_init(&a->display, o) == 0;
    }
    if (!ops->display_allowed || !ops->display_restore || !ops->decode ||
        !ops->present_rgb565 || !ops->touch_read || !ops->au_scratch ||
        !ops->au_scratch_size ||
        ops->touch_x_max <= ops->touch_x_min ||
        ops->touch_y_max <= ops->touch_y_min) return 0;
    o->ctx = a;
    o->display_allowed = platform_display_allowed;
    o->display_restore = platform_display_restore;
    o->decode = platform_decode;
    o->present_rgb565 = platform_present;
    o->touch_read = platform_touch_read;
    o->touch_x_min = ops->touch_x_min;
    o->touch_x_max = ops->touch_x_max;
    o->touch_y_min = ops->touch_y_min;
    o->touch_y_max = ops->touch_y_max;
    o->swap_xy = ops->swap_xy;
    o->invert_x = ops->invert_x;
    o->invert_y = ops->invert_y;
    o->reset = platform_video_reset;
    o->flush = platform_video_flush;
    o->au_scratch = ops->au_scratch;
    o->au_scratch_size = ops->au_scratch_size;
    o->backlight = ops->backlight ? platform_backlight : NULL;
    o->time_ms = ops->display_time_ms ? platform_display_time_ms : NULL;
    o->backlight_normal = ops->backlight_normal;
    o->backlight_dim = ops->backlight_dim;
    o->idle_dim_ms = ops->idle_dim_ms;
    o->idle_off_ms = ops->idle_off_ms;
    o->ambient_read = ops->ambient_read ? platform_ambient_read : NULL;
    o->ambient_min = ops->ambient_min;
    o->ambient_max = ops->ambient_max;
    o->video_stall_ms = ops->video_stall_ms;
    o->video_recovery_limit = ops->video_recovery_limit;
    return jr_display407_init(&a->display, o) == 0;
}

static int prepare_media(struct jr_assembly407 *a,
                         const struct jr_assembly407_ops *ops)
{
    struct jr_media407_ops *o = &a->media_ops;
    if (ops->media_override) {
        const struct jr_media407_ops *src = ops->media_override;
        if (!src->sink_open || !src->sink_write || !src->sink_close ||
            !src->mic_open || !src->mic_read || !src->mic_close ||
            !src->output_control || !src->initial_gain ||
            src->initial_gain > 1000 || !src->pcm_scratch ||
            !src->pcm_scratch_size) return 0;
        *o = *src;
        return jr_media407_init(&a->media, o) == 0;
    }
    if (!ops->pcm_open || !ops->pcm_write || !ops->pcm_close ||
        !ops->mic_open || !ops->mic_read || !ops->mic_close ||
        !ops->pcm_control || !ops->pcm_initial_gain ||
        ops->pcm_initial_gain > 1000 || !ops->pcm_scratch ||
        !ops->pcm_scratch_size) return 0;
    if (ops->mic_rate != 0 || ops->mic_channels != 0) {
        if (ops->mic_rate < 8000 || ops->mic_rate > 192000 ||
            ops->mic_channels < 1 || ops->mic_channels > 8) return 0;
    }
    o->ctx = a;
    o->sink_open = platform_pcm_open;
    o->sink_write = platform_pcm_write;
    o->sink_close = platform_pcm_close;
    o->mic_open = platform_mic_open;
    o->mic_read = platform_mic_read;
    o->mic_close = platform_mic_close;
    o->mic_config = ops->mic_config ? platform_mic_config : NULL;
    o->output_control = platform_pcm_control;
    o->reset_output = ops->audio_reset ? platform_pcm_reset : NULL;
    o->time_ms = ops->audio_time_ms ? platform_audio_time_ms : NULL;
    o->audio_stall_ms = ops->audio_stall_ms;
    o->audio_recovery_limit = ops->audio_recovery_limit;
    o->initial_gain = ops->pcm_initial_gain;
    o->pcm_big_endian = ops->pcm_big_endian;
    o->pcm_scratch = ops->pcm_scratch;
    o->pcm_scratch_size = ops->pcm_scratch_size;
    return jr_media407_init(&a->media, o) == 0;
}

static int prepare_oem(struct jr_assembly407 *a,
                       const struct jr_assembly407_ops *ops)
{
    struct jr_oem407_ops *o = &a->oem_ops;
    if (ops->oem_override) {
        const struct jr_oem407_ops *src = ops->oem_override;
        if (!src->bluetooth_get || !src->bluetooth_set ||
            !src->rear_camera_get || !src->rear_camera_set ||
            !src->display_restore) return 0;
        *o = *src;
        return jr_oem407_init(&a->oem, o) == 0;
    }
    if (!ops->bluetooth_get || !ops->bluetooth_set ||
        !ops->rear_camera_get || !ops->rear_camera_set) return 0;
    o->ctx = a;
    o->bluetooth_get = platform_bluetooth_get;
    o->bluetooth_set = platform_bluetooth_set;
    o->rear_camera_get = platform_rear_camera_get;
    o->rear_camera_set = platform_rear_camera_set;
    o->display_restore = oem_display_restore;
    o->audio_route_oem =
        ops->audio_route_oem ? platform_audio_route_oem : NULL;
    o->time_ms = ops->oem_time_ms ? platform_oem_time_ms : NULL;
    o->retry_interval_ms = ops->oem_retry_ms;
    o->retry_max = ops->oem_retry_limit;
    return jr_oem407_init(&a->oem, o) == 0;
}

static int prepare_button(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!ops->button_read) return 1;
    if (!ops->button_debounce_ms ||
        ops->button_long_ms <= ops->button_debounce_ms) return 0;
    struct jr_button407_ops *o = &a->button_ops;
    o->ctx = a;
    o->read_pressed = platform_button_read;
    o->short_press = button_short_press;
    o->long_press = button_long_press;
    o->debounce_ms = ops->button_debounce_ms;
    o->long_press_ms = ops->button_long_ms;
    if (jr_button407_init(&a->button, o) != 0) return 0;
    a->button_enabled = 1;
    return 1;
}

static int prepare_settings(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!ops->settings_read && !ops->settings_write) return 1;
    if (!ops->settings_read || !ops->settings_write) return 0;
    a->settings_ops.ctx = a;
    a->settings_ops.read = platform_settings_read;
    a->settings_ops.write = platform_settings_write;
    if (jr_settings407_init(&a->settings, &a->settings_ops) != 0) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    if (!jr_display407_calibrate(&a->display, data->touch_x_min,
                                 data->touch_x_max, data->touch_y_min,
                                 data->touch_y_max, data->swap_xy,
                                 data->invert_x, data->invert_y) ||
        !jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels) ||
        !jr_media407_configure_mic(&a->media, &data->mic) ||
        !jr_media407_set_output(&a->media, data->output_gain,
                                data->output_muted) ||
        !apply_display_power(a, data))
        return 0;
    a->settings_enabled = 1;
    return 1;
}

static int volkeys_configured(const struct jr_assembly407_ops *ops)
{
    return ops->volume_keys_read || ops->volume_debounce_ms ||
        ops->volume_step || ops->volume_min_gain || ops->volume_max_gain;
}

static int prepare_volkeys(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    if (!volkeys_configured(ops)) return 1;
    if (!ops->volume_keys_read || !a->settings_enabled) return 0;
    struct jr_volkey407_ops *o = &a->volkeys_ops;
    o->ctx = a;
    o->read_keys = platform_volume_keys_read;
    o->get_output = volkey_get_output;
    o->apply_output = volkey_apply_output;
    o->debounce_ms = ops->volume_debounce_ms;
    o->step = ops->volume_step;
    o->min_gain = ops->volume_min_gain;
    o->max_gain = ops->volume_max_gain;
    if (jr_volkey407_init(&a->volkeys, o) != 0) return 0;
    a->volkeys_enabled = 1;
    return 1;
}

static int screen_configured(const struct jr_assembly407_ops *ops)
{
    return ops->screen_clear || ops->screen_fill || ops->screen_line ||
        ops->screen_circle || ops->screen_text || ops->screen_present;
}

static int prepare_calibration(struct jr_assembly407 *a,
                               const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !a->settings_enabled || !ops->calibration_timeout_ms ||
        !ops->calibration_success_ms || !ops->touch_read) return 0;
    struct jr_calibration407_ops *o = &a->calibration_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_touch_read;
    o->save_touch = calibration_save;
    o->timeout_ms = ops->calibration_timeout_ms;
    o->success_ms = ops->calibration_success_ms;
    if (jr_calibration407_init(&a->calibration, o) != 0) return 0;
    a->calibration_enabled = 1;
    return 1;
}

static int backup_configured(const struct jr_assembly407_ops *ops)
{
    return ops->backup_open_write || ops->backup_write ||
        ops->backup_close_write || ops->backup_open_read ||
        ops->backup_read || ops->backup_close_read;
}

static int prepare_backup(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!backup_configured(ops)) return 1;
    if (!ops->backup_open_write || !ops->backup_write ||
        !ops->backup_close_write || !ops->backup_open_read ||
        !ops->backup_read || !ops->backup_close_read ||
        !a->settings_enabled) return 0;
    struct jr_backup407_ops *o = &a->backup_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    o->open_read = platform_backup_open_read;
    o->read = platform_backup_read;
    o->close_read = platform_backup_close_read;
    o->apply = backup_apply;
    if (jr_backup407_init(&a->backup, o) != 0) return 0;
    a->backup_enabled = 1;
    return 1;
}

static int thermal_configured(const struct jr_assembly407_ops *ops)
{
    return ops->thermal_read || ops->thermal_time_ms ||
        ops->thermal_shutdown || ops->thermal_warning_mc ||
        ops->thermal_critical_mc || ops->thermal_hysteresis_mc ||
        ops->thermal_confirm_samples || ops->thermal_interval_ms;
}

static int prepare_thermal(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    if (!thermal_configured(ops)) return 1;
    struct jr_thermal407_ops *o = &a->thermal_ops;
    o->ctx = a;
    o->read_temperature = platform_thermal_read;
    o->read_time_ms = platform_thermal_time_ms;
    o->on_critical = thermal_critical;
    o->safe_shutdown = platform_thermal_shutdown;
    o->warning_millic = ops->thermal_warning_mc;
    o->critical_millic = ops->thermal_critical_mc;
    o->hysteresis_millic = ops->thermal_hysteresis_mc;
    o->confirm_samples = ops->thermal_confirm_samples;
    o->sample_interval_ms = ops->thermal_interval_ms;
    if (jr_thermal407_init(&a->thermal, o) != JR_THERMAL407_OK) return 0;
    a->thermal_enabled = 1;
    return 1;
}

static int usbguard_configured(const struct jr_assembly407_ops *ops)
{
    return ops->usb_time_ms || ops->usb_count || ops->usb_ready ||
        ops->usb_board || ops->usb_slot || ops->usb_generation ||
        ops->usb_stall_ms || ops->usb_retry_ms || ops->usb_error_limit ||
        ops->usb_max_resets;
}

static int prepare_usbguard(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!usbguard_configured(ops)) return 1;
    struct jr_usbguard407_ops *o = &a->usbguard_ops;
    o->ctx = a;
    o->time_ms = platform_usb_time_ms;
    o->count_phones = platform_usb_count;
    o->board = ops->usb_board;
    o->slot = ops->usb_slot;
    o->generation = ops->usb_generation;
    o->session_close = guard_session_close;
    o->session_open = guard_session_open;
    o->session_ready = platform_usb_ready;
    o->oem_keep = guard_oem_keep;
    o->oem_restore = guard_oem_restore;
    o->stall_ms = ops->usb_stall_ms;
    o->retry_ms = ops->usb_retry_ms;
    o->error_limit = ops->usb_error_limit;
    o->max_resets = ops->usb_max_resets;
    if (jr_usbguard407_init(&a->usbguard, o) != 0) return 0;
    a->usbguard_enabled = 1;
    return 1;
}

static int prepare_identity(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (ops->identity_files) {
        struct jr_apple_auth407_config cfg;
        cfg.ops = ops->identity_files;
        cfg.certificate_path = ops->identity_certificate_path;
        cfg.key_path = ops->identity_key_path;
        if (jr_apple_auth407_init(&a->apple_auth, &cfg) !=
            JR_APPLE_AUTH407_OK)
            return 0;
        a->apple_auth_enabled = 1;
        return 1;
    }
    return jr_identity407_init(&a->identity, ops->certificate,
                               ops->certificate_length, ops->signer,
                               ops->signer_ctx) == 0;
}

static const struct rhb_identity *active_identity(
    const struct jr_assembly407 *a)
{
    if (!a) return NULL;
    if (a->apple_auth_enabled)
        return jr_apple_auth407_identity(&a->apple_auth);
    return jr_identity407_identity(&a->identity);
}

static int prepare_bridge(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!text_present(ops->state_dir) || ops->width <= 0 ||
        ops->height <= 0 || ops->fps <= 0 || !ops->open_phone ||
        !ops->close_phone) return 0;
    const struct rhb_net *net = jr_net407_net(&a->net);
    const struct rhb_identity *id = active_identity(a);
    if (!net || !id) return 0;
    struct jr_bridge407_ops *o = &a->bridge_ops;
    o->ctx = a;
    o->state_dir = ops->state_dir;
    o->width = ops->width;
    o->height = ops->height;
    o->fps = ops->fps;
    o->open_phone = bridge_open_phone;
    o->close_phone = bridge_close_phone;
    o->preflight = bridge_preflight;
    copy_net(&o->net, net);
    copy_identity(&o->identity, id);
    o->present_rgb565 = platform_present;
    o->open_pcm16 = bridge_open_pcm16;
    o->write_pcm16 = bridge_write_pcm16;
    o->stop_pcm = bridge_stop_pcm;
    o->pcm_big_endian = jr_media407_pcm_big_endian(&a->media);
    o->ncm_prepare = bridge_ncm_prepare;
    o->network_mac = bridge_network_mac;
    o->network_ipv6 = bridge_network_ipv6;
    o->mdns_start = bridge_mdns_start;
    o->mdns_stop = bridge_mdns_stop;
    o->display_allowed = session_display_allowed;
    o->display_restore = session_display_restore;
    o->poll = bridge_poll;
    o->state = bridge_state;
    o->video_config = bridge_video_config;
    o->video_frame = bridge_video_frame;
    o->video_reset = bridge_video_reset;
    o->video_flush = bridge_video_flush;
    o->audio_config = bridge_audio_config;
    o->audio_frame = bridge_audio_frame;
    o->audio_reset = bridge_audio_reset;
    return jr_bridge407_init(&a->bridge, o) == 0;
}

int jr_assembly407_cold_start(struct jr_assembly407 *a,
                              const struct jr_assembly407_ops *ops,
                              struct jr_front_client *client,
                              const struct jr_front_config *front,
                              struct jr_boot407_status *status)
{
    if (!a || !ops)
        return fail(status, JR_ASSEMBLY407_ERR_INPUT, "assembly-input");
    clear_bytes(a, sizeof *a);
    a->ops = ops;
    if (!prepare_identity(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_IDENTITY,
                    "assembly-identity");
    if (jr_net407_init(&a->net, &ops->net) != 0)
        return fail(status, JR_ASSEMBLY407_ERR_NET, "assembly-net");
    if (!prepare_display(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_DISPLAY,
                    "assembly-display");
    if (!prepare_media(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    if (!prepare_oem(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_OEM, "assembly-oem");
    if (!prepare_settings(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_SETTINGS,
                    "assembly-settings");
    if (!prepare_volkeys(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_VOLKEY,
                    "assembly-volkey");
    if (!prepare_calibration(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_CALIBRATION,
                    "assembly-calibration");
    if (!prepare_backup(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP, "assembly-backup");
    if (!prepare_thermal(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_THERMAL, "assembly-thermal");
    if (!prepare_usbguard(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBGUARD,
                    "assembly-usbguard");
    if (!prepare_bridge(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    if (!prepare_button(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BUTTON, "assembly-button");
    a->active = 1;
    copy_boot_interface(&a->boot_interface, &ops->boot);
    a->boot_interface.bridge = jr_bridge407_bridge(&a->bridge);
    int result = jr_boot407_cold_start(&a->boot_device, &a->boot_interface,
                                       client, front, status);
    if (result != 0) {
        jr_assembly407_shutdown(a);
        return result;
    }
    a->booted = 1;
    return 0;
}

int jr_assembly407_shutdown(struct jr_assembly407 *a)
{
    if (!a || !a->ops) return -1;
    if (!a->active) return 0;
    if (a->bridge.active) jr_bridge407_shutdown(&a->bridge);
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_return_oem(&a->oem);
    if (a->display.display_owned)
        jr_display407_display_restore(&a->display);
    jr_net407_shutdown(&a->net);
    a->active = 0;
    a->booted = 0;
    return 0;
}

const struct rhb_bridge_v1 *jr_assembly407_bridge(
    const struct jr_assembly407 *a)
{
    return a ? jr_bridge407_bridge(&a->bridge) : NULL;
}

int jr_assembly407_booted(const struct jr_assembly407 *a)
{
    return a && a->active && a->booted ? 1 : 0;
}

int jr_assembly407_mic_read(struct jr_assembly407 *a, int16_t *samples,
                            size_t cap_frames, size_t *frames,
                            uint32_t *timestamp)
{
    if (!a || !a->active) return 0;
    return jr_media407_mic_read(&a->media, samples, cap_frames, frames,
                                timestamp);
}

int jr_assembly407_button_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->active) return -1;
    if (!a->button_enabled) return 0;
    return jr_button407_update(&a->button, now_ms);
}

int jr_assembly407_button_poll(struct jr_assembly407 *a,
                               struct jr_button407_event *events,
                               unsigned count)
{
    if (!a || !a->active || !a->button_enabled) return -1;
    return jr_button407_poll(&a->button, events, count);
}

int jr_assembly407_set_touch_settings(struct jr_assembly407 *a,
                                      uint16_t x_min, uint16_t x_max,
                                      uint16_t y_min, uint16_t y_max,
                                      int swap_xy, int invert_x, int invert_y)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_touch(&a->settings, x_min, x_max, y_min, y_max,
                                  swap_xy, invert_x, invert_y)) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_display407_calibrate(&a->display, data->touch_x_min,
                                   data->touch_x_max, data->touch_y_min,
                                   data->touch_y_max, data->swap_xy,
                                   data->invert_x, data->invert_y);
}

int jr_assembly407_set_audio_settings(struct jr_assembly407 *a, int big_endian,
                                      unsigned rate, unsigned channels)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_audio(&a->settings, big_endian, rate, channels))
        return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    if (!jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels))
        return 0;
    int be = jr_media407_pcm_big_endian(&a->media);
    a->media_ops.pcm_big_endian = be;
    a->bridge_ops.pcm_big_endian = be;
    a->bridge.table.media.pcm_big_endian = be;
    return 1;
}

int jr_assembly407_set_audio_output(struct jr_assembly407 *a, unsigned gain,
                                    int muted)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_output(&a->settings, gain, muted)) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_media407_set_output(&a->media, data->output_gain,
                                  data->output_muted);
}

int jr_assembly407_set_mic_config(struct jr_assembly407 *a,
                                  const struct jr_media407_mic_config *cfg)
{
    if (!a || !a->active || !a->settings_enabled || !cfg) return 0;
    if (!jr_settings407_set_mic(&a->settings, cfg)) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_media407_configure_mic(&a->media, &data->mic);
}

int jr_assembly407_set_display_settings(struct jr_assembly407 *a,
                                        unsigned backlight_normal,
                                        unsigned backlight_dim,
                                        uint32_t idle_dim_ms,
                                        uint32_t idle_off_ms,
                                        unsigned ambient_min,
                                        unsigned ambient_max)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_display(&a->settings, backlight_normal,
                                    backlight_dim, idle_dim_ms, idle_off_ms,
                                    ambient_min, ambient_max)) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return apply_display_power(a, data);
}

const struct jr_settings407_data *jr_assembly407_settings(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->settings_enabled) return NULL;
    return jr_settings407_data(&a->settings);
}

int jr_assembly407_touch_calibration_start(struct jr_assembly407 *a,
                                           uint32_t now_ms)
{
    if (!a || !a->active || !a->calibration_enabled) return 0;
    if (!jr_calibration407_start(&a->calibration, now_ms)) return 0;
    (void)jr_display407_idle_inhibit(&a->display, 1);
    return 1;
}

int jr_assembly407_touch_calibration_update(struct jr_assembly407 *a,
                                            uint32_t now_ms)
{
    if (!a || !a->active || !a->calibration_enabled) return -1;
    int result = jr_calibration407_update(&a->calibration, now_ms);
    int running = jr_calibration407_running(&a->calibration);
    (void)jr_display407_idle_inhibit(&a->display, running ? 1 : 0);
    return result;
}

int jr_assembly407_touch_calibration_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled) return 0;
    return jr_calibration407_running(&a->calibration);
}

int jr_assembly407_touch_calibration_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled)
        return JR_CALIBRATION407_IDLE;
    return jr_calibration407_state(&a->calibration);
}

int jr_assembly407_touch_calibration_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled)
        return JR_CALIBRATION407_RESULT_NONE;
    return jr_calibration407_result(&a->calibration);
}

int jr_assembly407_backup_settings(struct jr_assembly407 *a, const char *path)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    return jr_backup407_write(&a->backup, &a->settings, path);
}

int jr_assembly407_restore_settings(struct jr_assembly407 *a,
                                    const char *path)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    return jr_backup407_restore(&a->backup, path);
}

int jr_assembly407_backup_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    return jr_backup407_result(&a->backup);
}

const char *jr_assembly407_backup_message(const struct jr_assembly407 *a)
{
    return jr_backup407_result_name(jr_assembly407_backup_result(a));
}

int jr_assembly407_thermal_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return JR_THERMAL407_ERR_INPUT;
    if (!a->thermal_enabled) return 0;
    return jr_thermal407_update(&a->thermal);
}

int jr_assembly407_thermal_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->thermal_enabled)
        return JR_THERMAL407_NORMAL;
    return jr_thermal407_state(&a->thermal);
}

int jr_assembly407_thermal_fault(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->thermal_enabled) return 0;
    return jr_thermal407_fault(&a->thermal);
}

int jr_assembly407_usb_guard_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->usbguard_enabled) return 0;
    return jr_usbguard407_update(&a->usbguard);
}

int jr_assembly407_usb_guard_count(struct jr_assembly407 *a, unsigned *count)
{
    if (!a || !a->active || !a->usbguard_enabled || !count) return 0;
    return jr_usbguard407_count(&a->usbguard, count);
}

int jr_assembly407_usb_guard_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbguard_enabled)
        return JR_USBGUARD407_IDLE;
    return jr_usbguard407_state(&a->usbguard);
}

int jr_assembly407_oem_audio_retry_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    return jr_oem407_audio_retry_update(&a->oem);
}

int jr_assembly407_display_idle_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->display.idle_enabled) return 0;
    return jr_display407_idle_update(&a->display);
}

int jr_assembly407_display_idle_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return JR_DISPLAY407_IDLE_AWAKE;
    return jr_display407_idle_state(&a->display);
}

int jr_assembly407_video_stall_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    return jr_display407_video_stall_update(&a->display);
}

int jr_assembly407_audio_stall_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    return jr_media407_audio_stall_update(&a->media);
}

int jr_assembly407_set_ambient_range(struct jr_assembly407 *a, unsigned min,
                                     unsigned max)
{
    if (!a || !a->active) return 0;
    return jr_display407_set_ambient_range(&a->display, min, max);
}

int jr_assembly407_volume_keys_update(struct jr_assembly407 *a,
                                      uint32_t now_ms)
{
    if (!a || !a->active) return -1;
    if (!a->volkeys_enabled) return 0;
    return jr_volkey407_update(&a->volkeys, now_ms);
}
