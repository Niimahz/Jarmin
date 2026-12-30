#include "audio_backend407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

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

static uint32_t backend_now(struct jr_audio_backend407 *d)
{
    if (!d || !d->cfg.time_ms) return 0;
    return d->cfg.time_ms(d->cfg.ctx);
}

static int valid_format(int rate, int channels)
{
    return rate >= 8000 && rate <= 192000 && channels >= 1 &&
        channels <= 8;
}

static int backend_configured(const struct jr_audio_backend407_config *c)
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
    if (!c->route_mask ||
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
    if (c->audio_stall_ms || c->audio_recovery_limit) {
        if (!c->audio_stall_ms || !c->audio_recovery_limit ||
            c->audio_recovery_limit > 32) return 0;
    }
    if (c->mic_config_configured &&
        !jr_media407_mic_config_valid(&c->mic_config)) return 0;
    if (c->oem_retry_interval_ms || c->oem_retry_max) {
        if (!c->oem_retry_interval_ms || !c->oem_retry_max ||
            c->oem_retry_max > 32) return 0;
    }
    return 1;
}

static int output_apply(struct jr_audio_backend407 *d, int muted,
                        unsigned gain)
{
    if (!d || !d->initialized || !d->active || gain < 1 || gain > 1000)
        return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    uint32_t current = 0;
    if (!cfg->read32(cfg->ctx, cfg->output_reg, &current)) {
        d->stats.output_errors++;
        return 0;
    }
    uint32_t duty = div_u32(cfg->output_gain_max * (uint32_t)gain, 1000u);
    uint32_t field = (duty << cfg->output_gain_shift) &
        cfg->output_gain_mask;
    uint32_t value = current &
        ~(cfg->output_gain_mask | cfg->output_mute_mask);
    value |= field;
    if (muted)
        value |= cfg->output_mute_value & cfg->output_mute_mask;
    else
        value |= (~cfg->output_mute_value) & cfg->output_mute_mask;
    if (!cfg->write32(cfg->ctx, cfg->output_reg, value)) {
        d->stats.output_errors++;
        return 0;
    }
    d->pcm_muted = muted ? 1 : 0;
    d->current_gain = gain;
    d->stats.output_writes++;
    return 1;
}

static int route_set(struct jr_audio_backend407 *d, int carplay)
{
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    uint32_t current = 0;
    if (!cfg->read32(cfg->ctx, cfg->route_reg, &current)) return 0;
    uint32_t desired = carplay ? cfg->route_carplay_value
                               : cfg->route_oem_value;
    uint32_t value = (current & ~cfg->route_mask) |
        (desired & cfg->route_mask);
    if (!cfg->write32(cfg->ctx, cfg->route_reg, value)) return 0;
    uint32_t readback = 0;
    if (!cfg->read32(cfg->ctx, cfg->route_reg, &readback)) return 0;
    return (readback & cfg->route_mask) == (desired & cfg->route_mask);
}

static int write_field(struct jr_audio_backend407 *d, uint32_t reg,
                       uint32_t mask, uint32_t field_value)
{
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    uint32_t current = 0;
    if (!cfg->read32(cfg->ctx, reg, &current)) return 0;
    uint32_t value = (current & ~mask) | (field_value & mask);
    if (!cfg->write32(cfg->ctx, reg, value)) return 0;
    uint32_t readback = 0;
    if (!cfg->read32(cfg->ctx, reg, &readback)) return 0;
    return (readback & mask) == (field_value & mask);
}

static int backend_pcm_open(void *ctx, int rate, int channels,
                            int big_endian)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || d->pcm_open ||
        !valid_format(rate, channels)) return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    if (!output_apply(d, 1, cfg->initial_gain)) {
        d->stats.pcm_errors++;
        return 0;
    }
    if (!route_set(d, 1)) {
        d->stats.route_errors++;
        d->stats.pcm_errors++;
        return 0;
    }
    d->stats.route_switches++;
    d->route_carplay = 1;
    d->route_oem = 0;
    if (!cfg->pcm_start(cfg->ctx, rate, channels, big_endian ? 1 : 0)) {
        d->stats.pcm_start_errors++;
        d->stats.pcm_errors++;
        return 0;
    }
    d->pcm_open = 1;
    d->pcm_rate = (unsigned)rate;
    d->pcm_channels = (unsigned)channels;
    d->stats.pcm_opens++;
    return 1;
}

static int backend_pcm_write(void *ctx, const uint8_t *bytes, size_t frames,
                             uint32_t timestamp)
{
    (void)timestamp;
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !d->pcm_open || !bytes ||
        !frames || !d->pcm_channels) return 0;
    size_t unit = (size_t)d->pcm_channels * 2u;
    if (frames > ((size_t)-1) / unit) return 0;
    size_t byte_count = frames * unit;
    uint32_t start = backend_now(d);
    int ok = d->cfg.pcm_write(d->cfg.ctx, bytes, byte_count) == 1;
    uint32_t end = backend_now(d);
    if (!ok) {
        d->stats.pcm_errors++;
        d->stats.pcm_write_errors++;
        return 0;
    }
    uint32_t elapsed = end - start;
    d->stats.pcm_packets++;
    d->stats.pcm_bytes += (uint32_t)byte_count;
    d->stats.last_pcm_write_ms = elapsed;
    if (elapsed > d->stats.max_pcm_write_ms)
        d->stats.max_pcm_write_ms = elapsed;
    d->stats.total_pcm_write_ms += elapsed;
    return 1;
}

static void backend_pcm_close(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->pcm_open) return;
    if (!d->pcm_muted) {
        unsigned gain = d->current_gain ? d->current_gain :
            d->cfg.initial_gain;
        (void)output_apply(d, 1, gain);
    }
    d->cfg.pcm_stop(d->cfg.ctx);
    d->pcm_open = 0;
    d->pcm_rate = d->pcm_channels = 0;
    d->stats.pcm_closes++;
}

static int backend_mic_open(void *ctx, int rate, int channels,
                            int big_endian)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || d->mic_open ||
        !valid_format(rate, channels)) return 0;
    if (!d->cfg.mic_start(d->cfg.ctx, rate, channels, big_endian ? 1 : 0)) {
        d->stats.mic_errors++;
        return 0;
    }
    d->mic_open = 1;
    d->mic_rate = (unsigned)rate;
    d->mic_channels = (unsigned)channels;
    d->stats.mic_opens++;
    return 1;
}

static int backend_mic_read(void *ctx, uint8_t *bytes, size_t cap_frames,
                            size_t *frames)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !d->mic_open || !bytes ||
        !cap_frames || !frames) return 0;
    *frames = 0;
    size_t got = 0;
    if (d->cfg.mic_read(d->cfg.ctx, bytes, cap_frames, &got) != 1 ||
        got > cap_frames) {
        d->stats.mic_errors++;
        return 0;
    }
    *frames = got;
    d->stats.mic_reads++;
    d->stats.mic_frames += (uint32_t)got;
    return 1;
}

static void backend_mic_close(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->mic_open) return;
    d->cfg.mic_stop(d->cfg.ctx);
    d->mic_open = 0;
    d->mic_rate = d->mic_channels = 0;
    d->stats.mic_closes++;
}

static int backend_mic_config(void *ctx,
                              struct jr_media407_mic_config *config)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !config || !d->cfg.mic_config_configured) return 0;
    *config = d->cfg.mic_config;
    return 1;
}

static int backend_output_control(void *ctx, int muted, unsigned gain)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || (muted != 0 && muted != 1) ||
        gain < 1 || gain > 1000) {
        if (d && d->initialized) d->stats.output_errors++;
        return 0;
    }
    return output_apply(d, muted, gain);
}

static void backend_reset_output(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active) return;
    d->stats.resets++;
    if (d->pcm_open && !d->pcm_muted) {
        unsigned gain = d->current_gain ? d->current_gain :
            d->cfg.initial_gain;
        (void)output_apply(d, 1, gain);
    }
    if (d->cfg.reset_device) d->cfg.reset_device(d->cfg.ctx);
}

static uint32_t backend_time_ms(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized) return 0;
    return backend_now(d);
}

static int backend_bluetooth_get(void *ctx,
                                struct jr_oem407_bluetooth *out)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !out) return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    d->stats.bt_reads++;
    uint32_t enabled = 0, connected = 0, profile = 0;
    if (!cfg->read32(cfg->ctx, cfg->bt_enabled_reg, &enabled) ||
        !cfg->read32(cfg->ctx, cfg->bt_connected_reg, &connected) ||
        !cfg->read32(cfg->ctx, cfg->bt_profile_reg, &profile)) {
        d->stats.bt_errors++;
        return 0;
    }
    out->enabled = (enabled & cfg->bt_enabled_mask) ? 1 : 0;
    out->connected = (connected & cfg->bt_connected_mask) ? 1 : 0;
    out->profile = (profile & cfg->bt_profile_mask) >>
        cfg->bt_profile_shift;
    return 1;
}

static int backend_bluetooth_set(void *ctx,
                                 const struct jr_oem407_bluetooth *in)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !in) return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    d->stats.bt_writes++;
    uint32_t enabled = in->enabled ? cfg->bt_enabled_mask : 0;
    uint32_t connected = in->connected ? cfg->bt_connected_mask : 0;
    uint32_t profile = ((uint32_t)in->profile << cfg->bt_profile_shift) &
        cfg->bt_profile_mask;
    if (!write_field(d, cfg->bt_enabled_reg, cfg->bt_enabled_mask, enabled) ||
        !write_field(d, cfg->bt_connected_reg, cfg->bt_connected_mask,
                     connected) ||
        !write_field(d, cfg->bt_profile_reg, cfg->bt_profile_mask,
                     profile)) {
        d->stats.bt_errors++;
        return 0;
    }
    return 1;
}

static int backend_rear_get(void *ctx, int *active)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active || !active) return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    d->stats.rear_reads++;
    uint32_t value = 0;
    if (!cfg->read32(cfg->ctx, cfg->rear_reg, &value)) {
        d->stats.rear_errors++;
        return 0;
    }
    *active = (value & cfg->rear_mask) ==
        (cfg->rear_active_value & cfg->rear_mask) ? 1 : 0;
    return 1;
}

static int backend_rear_set(void *ctx, int active)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active) return 0;
    const struct jr_audio_backend407_config *cfg = &d->cfg;
    d->stats.rear_writes++;
    uint32_t value = active ? cfg->rear_active_value :
        cfg->rear_inactive_value;
    if (!write_field(d, cfg->rear_reg, cfg->rear_mask, value)) {
        d->stats.rear_errors++;
        return 0;
    }
    return 1;
}

static int backend_audio_route_oem(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized || !d->active) return 0;
    if (d->pcm_open && !d->pcm_muted) {
        unsigned gain = d->current_gain ? d->current_gain :
            d->cfg.initial_gain;
        if (!output_apply(d, 1, gain)) {
            d->stats.route_errors++;
            return 0;
        }
    }
    if (!route_set(d, 0)) {
        d->stats.route_errors++;
        return 0;
    }
    d->stats.route_switches++;
    d->stats.audio_routes++;
    d->route_carplay = 0;
    d->route_oem = 1;
    return 1;
}

static void backend_display_restore(void *ctx)
{
    struct jr_audio_backend407 *d = ctx;
    if (!d || !d->initialized) return;
    d->stats.display_restores++;
    if (d->cfg.display_restore) d->cfg.display_restore(d->cfg.ctx);
}

int jr_audio_backend407_init(struct jr_audio_backend407 *d,
                             const struct jr_audio_backend407_config *cfg)
{
    if (!d || !backend_configured(cfg)) return -1;
    clear_bytes(d, sizeof *d);
    d->cfg = *cfg;
    d->pcm_muted = 1;
    d->current_gain = cfg->initial_gain;
    struct jr_media407_ops *m = &d->media_ops;
    m->ctx = d;
    m->sink_open = backend_pcm_open;
    m->sink_write = backend_pcm_write;
    m->sink_close = backend_pcm_close;
    m->mic_open = backend_mic_open;
    m->mic_read = backend_mic_read;
    m->mic_close = backend_mic_close;
    m->mic_config = cfg->mic_config_configured ? backend_mic_config : NULL;
    m->output_control = backend_output_control;
    m->reset_output = backend_reset_output;
    m->time_ms = cfg->time_ms ? backend_time_ms : NULL;
    m->audio_stall_ms = cfg->audio_stall_ms;
    m->audio_recovery_limit = cfg->audio_recovery_limit;
    m->initial_gain = cfg->initial_gain;
    m->pcm_big_endian = cfg->pcm_big_endian ? 1 : 0;
    m->pcm_scratch = cfg->pcm_scratch;
    m->pcm_scratch_size = cfg->pcm_scratch_size;
    struct jr_oem407_ops *o = &d->oem_ops;
    o->ctx = d;
    o->bluetooth_get = backend_bluetooth_get;
    o->bluetooth_set = backend_bluetooth_set;
    o->rear_camera_get = backend_rear_get;
    o->rear_camera_set = backend_rear_set;
    o->display_restore = backend_display_restore;
    o->audio_route_oem = backend_audio_route_oem;
    o->time_ms = (cfg->time_ms && cfg->oem_retry_interval_ms &&
                  cfg->oem_retry_max) ? backend_time_ms : NULL;
    o->retry_interval_ms = cfg->oem_retry_interval_ms;
    o->retry_max = cfg->oem_retry_max;
    d->active = 1;
    d->initialized = 1;
    return 0;
}

const struct jr_media407_ops *jr_audio_backend407_media_ops(
    struct jr_audio_backend407 *d)
{
    return d && d->initialized ? &d->media_ops : NULL;
}

const struct jr_oem407_ops *jr_audio_backend407_oem_ops(
    struct jr_audio_backend407 *d)
{
    return d && d->initialized ? &d->oem_ops : NULL;
}

const struct jr_audio_backend407_stats *jr_audio_backend407_stats(
    const struct jr_audio_backend407 *d)
{
    return d && d->initialized ? &d->stats : NULL;
}

int jr_audio_backend407_active(const struct jr_audio_backend407 *d)
{
    return d && d->initialized && d->active;
}

void jr_audio_backend407_shutdown(struct jr_audio_backend407 *d)
{
    if (!d || !d->initialized || !d->active) return;
    if (d->pcm_open) {
        if (!d->pcm_muted) {
            unsigned gain = d->current_gain ? d->current_gain :
                d->cfg.initial_gain;
            (void)output_apply(d, 1, gain);
        }
        d->cfg.pcm_stop(d->cfg.ctx);
        d->pcm_open = 0;
        d->pcm_rate = d->pcm_channels = 0;
        d->stats.pcm_closes++;
    }
    if (d->mic_open) {
        d->cfg.mic_stop(d->cfg.ctx);
        d->mic_open = 0;
        d->mic_rate = d->mic_channels = 0;
        d->stats.mic_closes++;
    }
    d->active = 0;
}
