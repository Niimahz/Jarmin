#include "boardprofile407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

static uint32_t profile_time_ms(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.time_ms) return 0;
    return p->cfg.time_ms(p->cfg.ctx);
}

static int profile_open_phone(void *ctx, unsigned address, int config,
                              struct rhb_phone *phone,
                              struct jr_device_stream *stream)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.open_phone) return 0;
    return p->cfg.open_phone(p->cfg.ctx, address, config, phone, stream);
}

static void profile_close_phone(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.close_phone) p->cfg.close_phone(p->cfg.ctx);
}

static int profile_preflight(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.preflight) return 0;
    return p->cfg.preflight(p->cfg.ctx);
}

static int profile_audio_config(void *ctx, int rate, int channels, int format)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.audio_config) return 0;
    return p->cfg.audio_config(p->cfg.ctx, rate, channels, format);
}

static void profile_audio_frame(void *ctx, const uint8_t *data, size_t length,
                                uint32_t timestamp)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.audio_frame)
        p->cfg.audio_frame(p->cfg.ctx, data, length, timestamp);
}

static void profile_audio_reset(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.audio_reset) p->cfg.audio_reset(p->cfg.ctx);
}

static void profile_state(void *ctx, unsigned value, const char *reason)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.state) p->cfg.state(p->cfg.ctx, value, reason);
}

static int profile_settings_read(void *ctx, uint8_t *buffer, size_t cap,
                                 size_t *length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.settings_read) return 0;
    return p->cfg.settings_read(p->cfg.ctx, buffer, cap, length);
}

static int profile_settings_write(void *ctx, const uint8_t *data,
                                  size_t length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.settings_write) return 0;
    return p->cfg.settings_write(p->cfg.ctx, data, length);
}

static int profile_eventlog_read(void *ctx, uint8_t *buffer, size_t cap,
                                 size_t *length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.eventlog_read) return 0;
    return p->cfg.eventlog_read(p->cfg.ctx, buffer, cap, length);
}

static int profile_eventlog_write(void *ctx, const uint8_t *data,
                                  size_t length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.eventlog_write) return 0;
    return p->cfg.eventlog_write(p->cfg.ctx, data, length);
}

static int profile_backup_open_write(void *ctx, const char *path)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.backup_open_write) return 0;
    return p->cfg.backup_open_write(p->cfg.ctx, path);
}

static int profile_backup_write(void *ctx, const uint8_t *data, size_t length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.backup_write) return 0;
    return p->cfg.backup_write(p->cfg.ctx, data, length);
}

static void profile_backup_close_write(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.backup_close_write)
        p->cfg.backup_close_write(p->cfg.ctx);
}

static int profile_backup_open_read(void *ctx, const char *path, size_t *size)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.backup_open_read) return 0;
    return p->cfg.backup_open_read(p->cfg.ctx, path, size);
}

static int profile_backup_read(void *ctx, uint8_t *buffer, size_t cap,
                               size_t *length)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.backup_read) return 0;
    return p->cfg.backup_read(p->cfg.ctx, buffer, cap, length);
}

static void profile_backup_close_read(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.backup_close_read) p->cfg.backup_close_read(p->cfg.ctx);
}

static int profile_button_read(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.button_read) return -1;
    return p->cfg.button_read(p->cfg.ctx);
}

static int profile_install_boot_info(
    void *ctx, struct jr_assembly407_install_boot_info *out)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.install_boot_info) return 0;
    return p->cfg.install_boot_info(p->cfg.ctx, out);
}

static int profile_install_action(void *ctx, int action)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.install_action) return -1;
    return p->cfg.install_action(p->cfg.ctx, action);
}

static int profile_volume_keys_read(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.volume_keys_read) return -1;
    return p->cfg.volume_keys_read(p->cfg.ctx);
}

static int profile_thermal_read(void *ctx, int32_t *millic)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.thermal_read) return 0;
    return p->cfg.thermal_read(p->cfg.ctx, millic);
}

static void profile_thermal_shutdown(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.thermal_shutdown)
        p->cfg.thermal_shutdown(p->cfg.ctx);
}

static int profile_usb_count(void *ctx, unsigned *count)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.usb_count) return 0;
    return p->cfg.usb_count(p->cfg.ctx, count);
}

static int profile_usb_ready(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.usb_ready) return 0;
    return p->cfg.usb_ready(p->cfg.ctx);
}

static void profile_screen_clear(void *ctx, uint32_t color)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.screen_clear) p->cfg.screen_clear(p->cfg.ctx, color);
}

static void profile_screen_fill(void *ctx, int x, int y, int w, int h,
                                uint32_t color)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.screen_fill)
        p->cfg.screen_fill(p->cfg.ctx, x, y, w, h, color);
}

static void profile_screen_line(void *ctx, int x1, int y1, int x2, int y2,
                                int thickness, uint32_t color)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.screen_line)
        p->cfg.screen_line(p->cfg.ctx, x1, y1, x2, y2, thickness, color);
}

static void profile_screen_circle(void *ctx, int cx, int cy, int radius,
                                  int thickness, int filled, uint32_t color)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.screen_circle)
        p->cfg.screen_circle(p->cfg.ctx, cx, cy, radius, thickness, filled,
                             color);
}

static void profile_screen_text(void *ctx, int x, int y, const char *text,
                                uint32_t color, int scale)
{
    struct jr_boardprofile407 *p = ctx;
    if (p && p->cfg.screen_text)
        p->cfg.screen_text(p->cfg.ctx, x, y, text, color, scale);
}

static int profile_screen_present(void *ctx)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->cfg.screen_present) return 0;
    return p->cfg.screen_present(p->cfg.ctx);
}

static int profile_touch_read(void *ctx, uint16_t *x, uint16_t *y,
                              int *pressed)
{
    struct jr_boardprofile407 *p = ctx;
    if (!p || !p->initialized || !jr_display_backend407_active(&p->display))
        return -1;
    return jr_display_backend407_touch_read(&p->display, x, y, pressed);
}

static int r8_section_valid(const struct jr_boardprofile407_config *cfg,
                            const struct jr_r8_board_hw *hw)
{
    if (!cfg || cfg->slot > 1 || !cfg->port0_route || !cfg->time_ms)
        return 0;
    if (!hw || !hw->read16 || !hw->write16 || !hw->ep0_install ||
        !hw->pull_up || !hw->drain || !hw->host_restore ||
        (!hw->port0_route && !hw->port0_route_slot)) return 0;
    return 1;
}

static int usb_guard_requested(const struct jr_boardprofile407_config *cfg)
{
    return cfg->usb_count || cfg->usb_ready || cfg->usb_stall_ms ||
        cfg->usb_retry_ms || cfg->usb_error_limit || cfg->usb_max_resets;
}

static int usb_section_valid(const struct jr_boardprofile407_config *cfg)
{
    if (!usb_guard_requested(cfg)) return 1;
    if (!cfg->usb_count || !cfg->usb_ready || !cfg->usb_stall_ms ||
        !cfg->usb_retry_ms || !cfg->usb_error_limit ||
        cfg->usb_error_limit > 32 || !cfg->usb_max_resets ||
        cfg->usb_max_resets > 32 || !cfg->generation) return 0;
    return 1;
}

static int audio_section_valid(const struct jr_audio_backend407_config *c)
{
    if (!c || !c->read32 || !c->write32 || !c->pcm_start || !c->pcm_write ||
        !c->pcm_stop || !c->mic_start || !c->mic_read || !c->mic_stop ||
        !c->pcm_scratch || !c->pcm_scratch_size ||
        c->initial_gain < 1 || c->initial_gain > 1000) return 0;
    if (!c->output_gain_mask || c->output_gain_shift >= 32 ||
        !c->output_gain_max || c->output_gain_max > 4000000u ||
        !c->output_mute_mask ||
        (c->output_gain_mask & c->output_mute_mask) ||
        c->output_gain_max >
            (c->output_gain_mask >> c->output_gain_shift)) return 0;
    if (c->audio_stall_ms || c->audio_recovery_limit) {
        if (!c->audio_stall_ms || !c->audio_recovery_limit ||
            c->audio_recovery_limit > 32) return 0;
    }
    if (c->mic_config_configured &&
        !jr_media407_mic_config_valid(&c->mic_config)) return 0;
    return 1;
}

static int oem_section_valid(const struct jr_audio_backend407_config *c)
{
    if (!c || !c->route_mask ||
        (c->route_carplay_value & c->route_mask) ==
            (c->route_oem_value & c->route_mask)) return 0;
    if (!c->bt_enabled_mask || !c->bt_connected_mask ||
        !c->bt_profile_mask || c->bt_profile_shift >= 32 ||
        !(c->bt_profile_mask >> c->bt_profile_shift)) return 0;
    if (c->bt_enabled_reg == c->bt_connected_reg &&
        (c->bt_enabled_mask & c->bt_connected_mask)) return 0;
    if (c->bt_enabled_reg == c->bt_profile_reg &&
        (c->bt_enabled_mask & c->bt_profile_mask)) return 0;
    if (c->bt_connected_reg == c->bt_profile_reg &&
        (c->bt_connected_mask & c->bt_profile_mask)) return 0;
    if (!c->rear_mask ||
        (c->rear_active_value & c->rear_mask) ==
            (c->rear_inactive_value & c->rear_mask)) return 0;
    if (c->oem_retry_interval_ms || c->oem_retry_max) {
        if (!c->oem_retry_interval_ms || !c->oem_retry_max ||
            c->oem_retry_max > 32) return 0;
    }
    return 1;
}

static int storage_section_valid(const struct jr_boardprofile407_config *cfg)
{
    return cfg->settings_read && cfg->settings_write &&
        cfg->eventlog_read && cfg->eventlog_write &&
        cfg->backup_open_write && cfg->backup_write &&
        cfg->backup_close_write && cfg->backup_open_read &&
        cfg->backup_read && cfg->backup_close_read &&
        text_present(cfg->backup_path);
}

static int button_section_valid(const struct jr_boardprofile407_config *cfg)
{
    if (!cfg->button_read || !cfg->button_debounce_ms ||
        cfg->button_long_ms <= cfg->button_debounce_ms) return 0;
    if (!cfg->volume_keys_read || !cfg->volume_debounce_ms ||
        !cfg->volume_step || cfg->volume_step > 1000 ||
        !cfg->volume_min_gain || cfg->volume_min_gain > 1000 ||
        !cfg->volume_max_gain || cfg->volume_max_gain > 1000 ||
        cfg->volume_min_gain > cfg->volume_max_gain) return 0;
    return 1;
}

static int thermal_section_valid(const struct jr_boardprofile407_config *cfg)
{
    if (!cfg->thermal_read || !cfg->thermal_shutdown ||
        cfg->thermal_warning_mc <= 0 ||
        cfg->thermal_critical_mc <= cfg->thermal_warning_mc ||
        cfg->thermal_hysteresis_mc <= 0 ||
        cfg->thermal_hysteresis_mc >=
            cfg->thermal_critical_mc - cfg->thermal_warning_mc ||
        !cfg->thermal_confirm_samples ||
        cfg->thermal_confirm_samples > 32) return 0;
    return 1;
}

static int phone_section_valid(const struct jr_boardprofile407_config *cfg)
{
    return text_present(cfg->state_dir) && cfg->width > 0 &&
        cfg->height > 0 && cfg->fps > 0 && cfg->open_phone &&
        cfg->close_phone && cfg->audio_config && cfg->audio_frame &&
        cfg->audio_reset;
}

static int net_section_valid(const struct jr_net407_backend *net)
{
    return net->ncm_bind && net->tcp_listen && net->tcp_accept &&
        net->tcp_read && net->tcp_write && net->tcp_stop &&
        net->tcp_close && net->udp_bind && net->udp_recv &&
        net->udp_reply && net->udp_close;
}

static int identity_section_valid(const struct jr_boardprofile407_config *cfg)
{
    if (cfg->identity_files)
        return cfg->identity_files->read_file != NULL;
    return cfg->certificate && cfg->certificate_length && cfg->signer;
}

static int screen_requested(const struct jr_boardprofile407_config *cfg)
{
    return cfg->screen_clear || cfg->screen_fill || cfg->screen_line ||
        cfg->screen_circle || cfg->screen_text || cfg->screen_present;
}

static int screen_section_valid(const struct jr_boardprofile407_config *cfg)
{
    if (!screen_requested(cfg)) return 1;
    if (!cfg->screen_clear || !cfg->screen_fill || !cfg->screen_line ||
        !cfg->screen_circle || !cfg->screen_text || !cfg->screen_present ||
        !cfg->calibration_timeout_ms || !cfg->calibration_success_ms ||
        cfg->width < 200 || cfg->height < 200) return 0;
    return 1;
}

int jr_boardprofile407_init(struct jr_boardprofile407 *p,
                            const struct jr_boardprofile407_config *cfg)
{
    if (!p || !cfg) return JR_BOARDPROFILE407_ERR_INPUT;
    clear_bytes(p, sizeof *p);
    p->cfg = *cfg;
    p->slot = cfg->slot;
    struct jr_r8_usb407_config r8cfg;
    clear_bytes(&r8cfg, sizeof r8cfg);
    r8cfg.ctx = cfg->ctx;
    r8cfg.regs = cfg->r8_regs;
    r8cfg.slot = cfg->slot;
    r8cfg.slot_mask = cfg->slot_mask;
    r8cfg.port0_route = cfg->port0_route;
    r8cfg.time_ms = cfg->time_ms;
    r8cfg.read16 = cfg->r8_read16;
    r8cfg.write16 = cfg->r8_write16;
    r8cfg.write8 = cfg->r8_write8;
    if (cfg->slot > 1 || !cfg->time_ms || !cfg->port0_route)
        return JR_BOARDPROFILE407_ERR_R8;
    if (jr_r8_usb407_init(&p->r8, &r8cfg) != JR_R8_USB407_OK)
        return JR_BOARDPROFILE407_ERR_R8;
    const struct jr_r8_board_hw *hw = jr_r8_usb407_board_hw(&p->r8);
    if (!r8_section_valid(cfg, hw))
        return JR_BOARDPROFILE407_ERR_R8;
    if (jr_r8_board_init(&p->board, hw, &p->bridge) != 0)
        return JR_BOARDPROFILE407_ERR_R8;
    if (!usb_section_valid(cfg)) return JR_BOARDPROFILE407_ERR_USB;
    if (jr_display_backend407_init(&p->display, &cfg->display) != 0)
        return JR_BOARDPROFILE407_ERR_DISPLAY;
    if (!audio_section_valid(&cfg->audio))
        return JR_BOARDPROFILE407_ERR_AUDIO;
    if (!oem_section_valid(&cfg->audio))
        return JR_BOARDPROFILE407_ERR_OEM;
    if (jr_audio_backend407_init(&p->audio, &cfg->audio) != 0)
        return JR_BOARDPROFILE407_ERR_AUDIO;
    if (!storage_section_valid(cfg))
        return JR_BOARDPROFILE407_ERR_STORAGE;
    if (!button_section_valid(cfg))
        return JR_BOARDPROFILE407_ERR_BUTTON;
    if (!thermal_section_valid(cfg))
        return JR_BOARDPROFILE407_ERR_THERMAL;
    if (!phone_section_valid(cfg))
        return JR_BOARDPROFILE407_ERR_PHONE;
    if (!net_section_valid(&cfg->net)) return JR_BOARDPROFILE407_ERR_NET;
    if (!identity_section_valid(cfg))
        return JR_BOARDPROFILE407_ERR_IDENTITY;
    if (!screen_section_valid(cfg)) return JR_BOARDPROFILE407_ERR_SCREEN;

    struct jr_assembly407_ops *o = &p->ops;
    o->ctx = p;
    const struct jr_display407_ops *dops =
        jr_display_backend407_ops(&p->display);
    const struct jr_media407_ops *mops =
        jr_audio_backend407_media_ops(&p->audio);
    const struct jr_oem407_ops *oops = jr_audio_backend407_oem_ops(&p->audio);
    if (!dops) return JR_BOARDPROFILE407_ERR_DISPLAY;
    if (!mops) return JR_BOARDPROFILE407_ERR_AUDIO;
    if (!oops) return JR_BOARDPROFILE407_ERR_OEM;
    o->display_override = dops;
    o->media_override = mops;
    o->oem_override = oops;
    o->touch_read = profile_touch_read;
    o->touch_x_min = cfg->display.touch_x_min;
    o->touch_x_max = cfg->display.touch_x_max;
    o->touch_y_min = cfg->display.touch_y_min;
    o->touch_y_max = cfg->display.touch_y_max;
    o->swap_xy = cfg->display.swap_xy ? 1 : 0;
    o->invert_x = cfg->display.invert_x ? 1 : 0;
    o->invert_y = cfg->display.invert_y ? 1 : 0;

    o->state_dir = cfg->state_dir;
    o->width = cfg->width;
    o->height = cfg->height;
    o->fps = cfg->fps;
    o->target = cfg->target;
    o->open_phone = profile_open_phone;
    o->close_phone = profile_close_phone;
    o->preflight = cfg->preflight ? profile_preflight : NULL;
    o->audio_config = profile_audio_config;
    o->audio_frame = profile_audio_frame;
    o->audio_reset = profile_audio_reset;
    o->state = cfg->state ? profile_state : NULL;
    o->net = cfg->net;
    o->certificate = cfg->certificate;
    o->certificate_length = cfg->certificate_length;
    o->signer = cfg->signer;
    o->signer_ctx = cfg->signer_ctx;
    o->identity_files = cfg->identity_files;
    o->identity_certificate_path = cfg->identity_certificate_path;
    o->identity_key_path = cfg->identity_key_path;

    o->settings_read = profile_settings_read;
    o->settings_write = profile_settings_write;
    o->eventlog_read = profile_eventlog_read;
    o->eventlog_write = profile_eventlog_write;
    o->backup_open_write = profile_backup_open_write;
    o->backup_write = profile_backup_write;
    o->backup_close_write = profile_backup_close_write;
    o->backup_open_read = profile_backup_open_read;
    o->backup_read = profile_backup_read;
    o->backup_close_read = profile_backup_close_read;
    o->backup_path = cfg->backup_path;

    o->button_read = profile_button_read;
    o->button_debounce_ms = cfg->button_debounce_ms;
    o->button_long_ms = cfg->button_long_ms;
    o->install_boot_info = cfg->install_boot_info ?
        profile_install_boot_info : NULL;
    o->install_action = cfg->install_action ?
        profile_install_action : NULL;
    o->volume_keys_read = profile_volume_keys_read;
    o->volume_debounce_ms = cfg->volume_debounce_ms;
    o->volume_step = cfg->volume_step;
    o->volume_min_gain = cfg->volume_min_gain;
    o->volume_max_gain = cfg->volume_max_gain;

    o->thermal_read = profile_thermal_read;
    o->thermal_time_ms = profile_time_ms;
    o->thermal_shutdown = profile_thermal_shutdown;
    o->thermal_warning_mc = cfg->thermal_warning_mc;
    o->thermal_critical_mc = cfg->thermal_critical_mc;
    o->thermal_hysteresis_mc = cfg->thermal_hysteresis_mc;
    o->thermal_confirm_samples = cfg->thermal_confirm_samples;
    o->thermal_interval_ms = cfg->thermal_interval_ms;

    o->display_time_ms = profile_time_ms;
    o->eventlog_time_ms = profile_time_ms;
    o->backup_time_ms = profile_time_ms;

    if (usb_guard_requested(cfg)) {
        o->usb_time_ms = profile_time_ms;
        o->usb_count = profile_usb_count;
        o->usb_ready = profile_usb_ready;
        o->usb_board = &p->board;
        o->usb_slot = cfg->slot;
        o->usb_generation = cfg->generation;
        o->usb_stall_ms = cfg->usb_stall_ms;
        o->usb_retry_ms = cfg->usb_retry_ms;
        o->usb_error_limit = cfg->usb_error_limit;
        o->usb_max_resets = cfg->usb_max_resets;
    }
    o->dashboard_monitor_ms = cfg->dashboard_monitor_ms;

    if (screen_requested(cfg)) {
        o->screen_clear = profile_screen_clear;
        o->screen_fill = profile_screen_fill;
        o->screen_line = profile_screen_line;
        o->screen_circle = profile_screen_circle;
        o->screen_text = profile_screen_text;
        o->screen_present = profile_screen_present;
        o->calibration_timeout_ms = cfg->calibration_timeout_ms;
        o->calibration_success_ms = cfg->calibration_success_ms;
    }
    o->backup_screen_timeout_ms = cfg->backup_screen_timeout_ms;
    o->eventlog_screen_timeout_ms = cfg->eventlog_screen_timeout_ms;
    o->status_screen_timeout_ms = cfg->status_screen_timeout_ms;
    o->selftest_combo_ms = cfg->selftest_combo_ms;
    o->backup_combo_ms = cfg->backup_combo_ms;
    p->initialized = 1;
    return JR_BOARDPROFILE407_OK;
}

const struct jr_assembly407_ops *jr_boardprofile407_ops(
    const struct jr_boardprofile407 *p)
{
    return p && p->initialized ? &p->ops : NULL;
}

struct jr_r8_board_device *jr_boardprofile407_board(
    struct jr_boardprofile407 *p)
{
    return p && p->initialized ? &p->board : NULL;
}

struct jr_r8_usb407 *jr_boardprofile407_usb(struct jr_boardprofile407 *p)
{
    return p && p->initialized ? &p->r8 : NULL;
}

const struct jr_display_backend407 *jr_boardprofile407_display(
    const struct jr_boardprofile407 *p)
{
    return p && p->initialized ? &p->display : NULL;
}

const struct jr_audio_backend407 *jr_boardprofile407_audio(
    const struct jr_boardprofile407 *p)
{
    return p && p->initialized ? &p->audio : NULL;
}

unsigned jr_boardprofile407_slot(const struct jr_boardprofile407 *p)
{
    return p && p->initialized ? p->slot : 0;
}

int jr_boardprofile407_start(struct jr_boardprofile407 *p,
                             struct jr_receiver407 *r,
                             const struct jr_provider407_boot_input *input,
                             struct jr_front_client *client,
                             const struct jr_front_config *front,
                             struct jr_boot407_status *status)
{
    if (!p || !p->initialized || !r) return JR_BOARDPROFILE407_ERR_INPUT;
    int result = jr_receiver407_start(r, input, &p->ops, client, front,
                                      status);
    if (result != 0) return result;
    const struct rhb_bridge_v1 *bridge = jr_assembly407_bridge(&r->assembly);
    if (bridge) p->board.bridge = bridge;
    p->started = 1;
    return 0;
}

int jr_boardprofile407_started(const struct jr_boardprofile407 *p)
{
    return p && p->initialized && p->started ? 1 : 0;
}

const char *jr_boardprofile407_error_name(int error)
{
    switch (error) {
    case JR_BOARDPROFILE407_OK: return "ok";
    case JR_BOARDPROFILE407_ERR_INPUT: return "input";
    case JR_BOARDPROFILE407_ERR_R8: return "r8";
    case JR_BOARDPROFILE407_ERR_USB: return "usb";
    case JR_BOARDPROFILE407_ERR_DISPLAY: return "display";
    case JR_BOARDPROFILE407_ERR_AUDIO: return "audio";
    case JR_BOARDPROFILE407_ERR_OEM: return "oem";
    case JR_BOARDPROFILE407_ERR_STORAGE: return "storage";
    case JR_BOARDPROFILE407_ERR_BUTTON: return "button";
    case JR_BOARDPROFILE407_ERR_THERMAL: return "thermal";
    case JR_BOARDPROFILE407_ERR_PHONE: return "phone";
    case JR_BOARDPROFILE407_ERR_NET: return "net";
    case JR_BOARDPROFILE407_ERR_IDENTITY: return "identity";
    case JR_BOARDPROFILE407_ERR_SCREEN: return "screen";
    default: return "unknown";
    }
}
