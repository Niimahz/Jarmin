#include "media407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int valid_format(int rate, int channels)
{
    return rate >= 8000 && rate <= 192000 && channels >= 1 &&
        channels <= 8;
}

enum {
    MIC_DEFAULT_GATE = 300,
    MIC_DEFAULT_TARGET = 6000,
    MIC_DEFAULT_LIMITER = 24000,
    MIC_DEFAULT_AGC_ATTACK_MS = 5,
    MIC_DEFAULT_AGC_RELEASE_MS = 200,
    MIC_DEFAULT_GATE_ATTACK_MS = 5,
    MIC_DEFAULT_GATE_RELEASE_MS = 150,
    MIC_DEFAULT_MIN_GAIN_Q8 = 128,
    MIC_DEFAULT_MAX_GAIN_Q8 = 2048,
    MIC_DEFAULT_HIGHPASS_HZ = 120
};

static void default_mic_config(struct jr_media407_mic_config *c)
{
    c->gate_threshold = MIC_DEFAULT_GATE;
    c->target_level = MIC_DEFAULT_TARGET;
    c->limiter_threshold = MIC_DEFAULT_LIMITER;
    c->agc_attack_ms = MIC_DEFAULT_AGC_ATTACK_MS;
    c->agc_release_ms = MIC_DEFAULT_AGC_RELEASE_MS;
    c->gate_attack_ms = MIC_DEFAULT_GATE_ATTACK_MS;
    c->gate_release_ms = MIC_DEFAULT_GATE_RELEASE_MS;
    c->min_gain_q8 = MIC_DEFAULT_MIN_GAIN_Q8;
    c->max_gain_q8 = MIC_DEFAULT_MAX_GAIN_Q8;
    c->highpass_hz = MIC_DEFAULT_HIGHPASS_HZ;
}

static void copy_mic_config(struct jr_media407_mic_config *dst,
                            const struct jr_media407_mic_config *src)
{
    dst->gate_threshold = src->gate_threshold;
    dst->target_level = src->target_level;
    dst->limiter_threshold = src->limiter_threshold;
    dst->agc_attack_ms = src->agc_attack_ms;
    dst->agc_release_ms = src->agc_release_ms;
    dst->gate_attack_ms = src->gate_attack_ms;
    dst->gate_release_ms = src->gate_release_ms;
    dst->min_gain_q8 = src->min_gain_q8;
    dst->max_gain_q8 = src->max_gain_q8;
    dst->highpass_hz = src->highpass_hz;
}

static int valid_mic_config(const struct jr_media407_mic_config *c)
{
    if (!c) return 0;
    if (c->gate_threshold < 0 || c->gate_threshold >= 32767) return 0;
    if (c->target_level <= 0 || c->target_level >= 32767) return 0;
    if (c->limiter_threshold <= 0 || c->limiter_threshold > 32767)
        return 0;
    if (c->gate_threshold >= c->target_level) return 0;
    if (c->target_level >= c->limiter_threshold) return 0;
    if (!c->agc_attack_ms || c->agc_attack_ms > 1000 ||
        !c->agc_release_ms || c->agc_release_ms > 1000) return 0;
    if (!c->gate_attack_ms || c->gate_attack_ms > 1000 ||
        !c->gate_release_ms || c->gate_release_ms > 1000) return 0;
    if (c->min_gain_q8 < 16 || c->min_gain_q8 > 4096 ||
        c->max_gain_q8 < 16 || c->max_gain_q8 > 4096 ||
        c->min_gain_q8 > c->max_gain_q8) return 0;
    if (c->highpass_hz && (c->highpass_hz < 20 || c->highpass_hz > 2000))
        return 0;
    return 1;
}

int jr_media407_mic_config_valid(const struct jr_media407_mic_config *c)
{
    return valid_mic_config(c);
}

void jr_media407_default_mic_config(struct jr_media407_mic_config *c)
{
    if (c) default_mic_config(c);
}

static int valid_mic_highpass_rate(const struct jr_media407_mic_config *c,
                                   unsigned rate)
{
    if (!c || !rate) return 0;
    if (!c->highpass_hz) return 1;
    return (uint32_t)c->highpass_hz * 8u <= rate;
}

static unsigned time_shift(uint32_t rate, uint16_t ms)
{
    uint32_t product = rate * (uint32_t)ms;
    unsigned shift = 0;
    while (shift < 12 && product > (1000u << shift)) shift++;
    return shift;
}

static void update_mic_shifts(struct jr_media407 *d)
{
    uint32_t rate = d->mic_rate;
    d->mic_agc_attack_shift =
        time_shift(rate, d->mic_cfg.agc_attack_ms);
    d->mic_agc_release_shift =
        time_shift(rate, d->mic_cfg.agc_release_ms);
    d->mic_gate_attack_shift =
        time_shift(rate, d->mic_cfg.gate_attack_ms);
    d->mic_gate_release_shift =
        time_shift(rate, d->mic_cfg.gate_release_ms);
}

static unsigned clamp_mic_gain(const struct jr_media407_mic_config *c,
                               unsigned gain)
{
    if (gain < c->min_gain_q8) return c->min_gain_q8;
    if (gain > c->max_gain_q8) return c->max_gain_q8;
    return gain;
}

static unsigned ratio_q12(unsigned num, unsigned den)
{
    if (!den) return 0;
    unsigned q = 0;
    for (int i = 0; i < 12; i++) {
        num <<= 1;
        q <<= 1;
        if (num >= den) {
            num -= den;
            q |= 1;
        }
    }
    return q;
}

static void reset_mic_highpass_state(struct jr_media407 *d)
{
    for (unsigned i = 0; i < 8; i++) {
        d->mic_hp_x1[i] = 0;
        d->mic_hp_y1[i] = 0;
    }
}

static void update_mic_highpass(struct jr_media407 *d)
{
    unsigned hz = d->mic_cfg.highpass_hz;
    if (!hz || !d->mic_rate) {
        d->mic_highpass_active = 0;
        d->mic_highpass_hz = 0;
        d->mic_highpass_alpha_q14 = 0;
        return;
    }
    unsigned ratio = ratio_q12(hz, d->mic_rate);
    uint32_t delta_q14 = (ratio * 102943u) >> 12;
    if (delta_q14 >= 16384u) {
        d->mic_highpass_active = 0;
        d->mic_highpass_hz = 0;
        d->mic_highpass_alpha_q14 = 0;
        return;
    }
    d->mic_highpass_hz = hz;
    d->mic_highpass_alpha_q14 = 16384u - delta_q14;
    d->mic_highpass_active = 1;
}

static void reset_mic_processing(struct jr_media407 *d)
{
    d->mic_agc_gain_q8 = clamp_mic_gain(&d->mic_cfg, 256);
    d->mic_gate_gain_q8 = 256;
    if (d->mic_rate) update_mic_shifts(d);
    else {
        d->mic_agc_attack_shift = 0;
        d->mic_agc_release_shift = 0;
        d->mic_gate_attack_shift = 0;
        d->mic_gate_release_shift = 0;
    }
    update_mic_highpass(d);
    reset_mic_highpass_state(d);
}

static void load_mic_config(struct jr_media407 *d)
{
    if (d->ops->mic_config) {
        struct jr_media407_mic_config cfg;
        default_mic_config(&cfg);
        if (d->ops->mic_config(d->ops->ctx, &cfg) &&
            valid_mic_config(&cfg) &&
            valid_mic_highpass_rate(&cfg, d->mic_rate)) {
            copy_mic_config(&d->mic_cfg, &cfg);
            return;
        }
        d->mic_config_errors++;
        default_mic_config(&d->mic_cfg);
        return;
    }
    if (!valid_mic_config(&d->mic_cfg) ||
        !valid_mic_highpass_rate(&d->mic_cfg, d->mic_rate))
        default_mic_config(&d->mic_cfg);
}

static void mic_update_gate(struct jr_media407 *d, int32_t level)
{
    int open = level >= d->mic_cfg.gate_threshold;
    unsigned target = open ? 256u : 0u;
    unsigned gain = d->mic_gate_gain_q8;
    if (gain != target) {
        unsigned shift = open ? d->mic_gate_attack_shift
                              : d->mic_gate_release_shift;
        unsigned diff = gain > target ? gain - target : target - gain;
        unsigned step = diff >> shift;
        if (!step) step = 1;
        if (gain < target) {
            gain += step;
            if (gain > target) gain = target;
        } else {
            gain = gain > step ? gain - step : 0;
            if (gain < target) gain = target;
        }
        d->mic_gate_gain_q8 = gain;
    }
    if (!open) d->mic_gated_frames++;
}

static void mic_update_agc(struct jr_media407 *d, int32_t level)
{
    if (level <= 0 || level < d->mic_cfg.gate_threshold) return;
    int32_t out_level = (level * (int32_t)d->mic_agc_gain_q8) >> 8;
    int32_t target = d->mic_cfg.target_level;
    int32_t diff = target - out_level;
    int32_t deadband = target >> 5;
    unsigned gain = d->mic_agc_gain_q8;
    if (diff > deadband) {
        unsigned step = gain >> d->mic_agc_release_shift;
        if (!step) step = 1;
        gain += step;
        if (gain > d->mic_cfg.max_gain_q8) gain = d->mic_cfg.max_gain_q8;
    } else if (diff < -deadband) {
        unsigned step = gain >> d->mic_agc_attack_shift;
        if (!step) step = 1;
        if (gain > d->mic_cfg.min_gain_q8 + step) gain -= step;
        else gain = d->mic_cfg.min_gain_q8;
    }
    d->mic_agc_gain_q8 = gain;
}

static int16_t mic_limit_sample(struct jr_media407 *d, int32_t v,
                                int *limited, int *saturated)
{
    if (v > 32767) {
        v = 32767;
        *saturated = 1;
    } else if (v < -32768) {
        v = -32768;
        *saturated = 1;
    }
    int32_t mag = v < 0 ? -v : v;
    int32_t lim = d->mic_cfg.limiter_threshold;
    if (mag > lim) {
        *limited = 1;
        int32_t over = mag - lim;
        mag = lim + (over >> 1);
        if (mag > 32767) mag = 32767;
        v = v < 0 ? -mag : mag;
    }
    return (int16_t)v;
}

static void mic_filter_frames(struct jr_media407 *d, int16_t *samples,
                              size_t frames)
{
    unsigned channels = d->mic_channels;
    if (!d->mic_highpass_active || !channels) return;
    int32_t alpha = (int32_t)d->mic_highpass_alpha_q14;
    for (size_t frame = 0; frame < frames; frame++) {
        size_t base = frame * channels;
        int clipped = 0;
        for (unsigned c = 0; c < channels; c++) {
            int32_t x = samples[base + c];
            int32_t acc = d->mic_hp_y1[c] + x - d->mic_hp_x1[c];
            int32_t y = (acc * alpha) >> 14;
            if (y > 32767) {
                y = 32767;
                clipped = 1;
            } else if (y < -32768) {
                y = -32768;
                clipped = 1;
            }
            d->mic_hp_x1[c] = x;
            d->mic_hp_y1[c] = y;
            samples[base + c] = (int16_t)y;
        }
        d->mic_filtered_frames++;
        if (clipped) d->mic_filter_clipped_frames++;
    }
}

static void process_mic_frames(struct jr_media407 *d, int16_t *samples,
                               size_t frames)
{
    unsigned channels = d->mic_channels;
    if (!channels) return;
    mic_filter_frames(d, samples, frames);
    for (size_t frame = 0; frame < frames; frame++) {
        size_t base = frame * channels;
        int32_t level = 0;
        for (unsigned c = 0; c < channels; c++) {
            int32_t v = samples[base + c];
            if (v < 0) v = -v;
            if (v > level) level = v;
        }
        mic_update_gate(d, level);
        int limited = 0, saturated = 0;
        for (unsigned c = 0; c < channels; c++) {
            int32_t v = samples[base + c];
            v = (v * (int32_t)d->mic_agc_gain_q8) >> 8;
            v = (v * (int32_t)d->mic_gate_gain_q8) >> 8;
            samples[base + c] =
                mic_limit_sample(d, v, &limited, &saturated);
        }
        if (limited) d->mic_limited_frames++;
        if (saturated) d->mic_saturated_frames++;
        if (level >= d->mic_cfg.gate_threshold && level > 0)
            mic_update_agc(d, level);
    }
}

static int big_endian(const struct jr_media407 *d)
{
    return d->pcm_big_endian ? 1 : 0;
}

enum { FADE_STEPS = 4 };

static int output_apply(struct jr_media407 *d, int muted, unsigned gain)
{
    if (!d->ops->output_control(d->ops->ctx, muted, gain)) {
        d->backend_errors++;
        return 0;
    }
    return 1;
}

static int output_unmute(struct jr_media407 *d)
{
    d->unmutes++;
    int ok = 1;
    for (unsigned i = 1; i <= FADE_STEPS; i++) {
        unsigned gain = (d->initial_gain * i) / FADE_STEPS;
        if (!output_apply(d, 0, gain)) {
            ok = 0;
            break;
        }
    }
    if (ok) {
        d->output_muted = 0;
        d->current_gain = d->initial_gain;
        return 1;
    }
    (void)output_apply(d, 1, d->initial_gain);
    d->output_muted = 1;
    d->current_gain = d->initial_gain;
    return 0;
}

static void output_mute(struct jr_media407 *d)
{
    if (d->output_muted) return;
    d->mutes++;
    for (unsigned i = FADE_STEPS - 1; i > 0; i--) {
        unsigned gain = (d->initial_gain * i) / FADE_STEPS;
        if (!output_apply(d, 0, gain)) break;
    }
    (void)output_apply(d, 1, d->initial_gain);
    d->output_muted = 1;
    d->current_gain = d->initial_gain;
}

static uint32_t audio_now(struct jr_media407 *d)
{
    if (!d || !d->ops || !d->ops->time_ms) return 0;
    return d->ops->time_ms(d->ops->ctx);
}

static void audio_stall_clear(struct jr_media407 *d)
{
    d->audio_stalled = 0;
    d->audio_stall_attempts = 0;
}

static void audio_stall_stop(struct jr_media407 *d)
{
    d->audio_stall_watch = 0;
    audio_stall_clear(d);
    d->audio_last_ms = 0;
}

static void audio_stall_start(struct jr_media407 *d)
{
    if (d->audio_stall_enabled) {
        d->audio_stall_watch = 1;
        audio_stall_clear(d);
        d->audio_last_ms = audio_now(d);
    } else {
        audio_stall_stop(d);
    }
}

static void audio_stall_mark(struct jr_media407 *d)
{
    if (!d->audio_stall_enabled || !d->audio_stall_watch) return;
    if (d->audio_stalled) d->audio_recoveries++;
    audio_stall_clear(d);
    d->audio_last_ms = audio_now(d);
}

int jr_media407_init(struct jr_media407 *d,
                     const struct jr_media407_ops *ops)
{
    if (!d || !ops || !ops->sink_open || !ops->sink_write ||
        !ops->sink_close || !ops->mic_open || !ops->mic_read ||
        !ops->mic_close || !ops->output_control || !ops->initial_gain ||
        ops->initial_gain > 1000 || !ops->pcm_scratch ||
        !ops->pcm_scratch_size) return -1;
    int stall_requested = ops->audio_stall_ms || ops->audio_recovery_limit;
    if (stall_requested) {
        if (!ops->audio_stall_ms || !ops->audio_recovery_limit ||
            ops->audio_recovery_limit > 32) return -1;
    }
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->pcm_big_endian = ops->pcm_big_endian ? 1 : 0;
    d->initial_gain = ops->initial_gain;
    d->current_gain = ops->initial_gain;
    d->output_muted = 1;
    d->audio_stall_ms = ops->audio_stall_ms;
    d->audio_recovery_limit = ops->audio_recovery_limit;
    d->audio_stall_enabled =
        (stall_requested && ops->time_ms) ? 1 : 0;
    d->default_rate = 48000;
    d->default_channels = 2;
    d->scratch = ops->pcm_scratch;
    d->scratch_size = ops->pcm_scratch_size;
    default_mic_config(&d->mic_cfg);
    d->mic_agc_gain_q8 = 256;
    d->mic_gate_gain_q8 = 256;
    d->active = 1;
    return 0;
}

int jr_media407_pcm_big_endian(const struct jr_media407 *d)
{
    return d && d->active ? big_endian(d) : 0;
}

int jr_media407_configure(struct jr_media407 *d, int big_endian,
                          unsigned default_rate, unsigned default_channels)
{
    if (!d || !d->active || !d->ops ||
        !valid_format((int)default_rate, (int)default_channels)) return 0;
    d->pcm_big_endian = big_endian ? 1 : 0;
    d->default_rate = default_rate;
    d->default_channels = default_channels;
    return 1;
}

int jr_media407_configure_mic(struct jr_media407 *d,
                              const struct jr_media407_mic_config *cfg)
{
    if (!d || !d->active || !d->ops || !cfg) return 0;
    if (!valid_mic_config(cfg)) {
        d->mic_config_errors++;
        return 0;
    }
    if (d->mic_open &&
        !valid_mic_highpass_rate(cfg, d->mic_rate)) {
        d->mic_config_errors++;
        return 0;
    }
    copy_mic_config(&d->mic_cfg, cfg);
    if (d->mic_open) {
        update_mic_shifts(d);
        update_mic_highpass(d);
        reset_mic_highpass_state(d);
        d->mic_agc_gain_q8 =
            clamp_mic_gain(&d->mic_cfg, d->mic_agc_gain_q8);
    }
    return 1;
}

int jr_media407_set_output(struct jr_media407 *d, unsigned gain, int muted)
{
    if (!d || !d->active || !d->ops || !gain || gain > 1000 ||
        (muted != 0 && muted != 1)) return 0;
    d->initial_gain = gain;
    d->output_configured_muted = muted ? 1 : 0;
    if (!d->pcm_open) return 1;
    if (d->output_configured_muted) {
        if (d->output_muted) {
            (void)output_apply(d, 1, gain);
            d->current_gain = gain;
        } else {
            output_mute(d);
        }
    } else if (d->output_muted) {
        (void)output_unmute(d);
    } else {
        (void)output_apply(d, 0, gain);
        d->current_gain = gain;
    }
    return 1;
}

int jr_media407_open_pcm16(void *ctx, int rate, int channels)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return 0;
    if (rate == 0 && channels == 0) {
        rate = (int)d->default_rate;
        channels = (int)d->default_channels;
    }
    if (!valid_format(rate, channels)) return 0;
    audio_stall_stop(d);
    if (d->pcm_open) jr_media407_stop_pcm(d);
    if (!d->ops->sink_open(d->ops->ctx, rate, channels, big_endian(d)))
        return 0;
    d->pcm_open = 1;
    d->rate = (unsigned)rate;
    d->channels = (unsigned)channels;
    d->expected_ts = 0;
    d->have_ts = 0;
    if (d->output_configured_muted) {
        if (!output_apply(d, 1, d->initial_gain)) {
            d->ops->sink_close(d->ops->ctx);
            d->pcm_open = 0;
            d->rate = d->channels = 0;
            return 0;
        }
        d->output_muted = 1;
        d->current_gain = d->initial_gain;
        audio_stall_start(d);
        return 1;
    }
    if (!output_unmute(d)) {
        d->ops->sink_close(d->ops->ctx);
        d->pcm_open = 0;
        d->rate = d->channels = 0;
        return 0;
    }
    audio_stall_start(d);
    return 1;
}

int jr_media407_write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                            uint32_t timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->pcm_open || !d->ops) return 0;
    if (frames == 0) return 1;
    if (!samples) return 0;
    if (frames > ((size_t)-1 >> 4)) return 0;
    size_t unit = (size_t)d->channels * 2;
    size_t bytes = frames * unit;
    if (!unit || bytes > d->scratch_size) return 0;
    int resync = 0;
    uint32_t gap = 0;
    if (d->have_ts) {
        int32_t delta = (int32_t)(timestamp - d->expected_ts);
        if (delta < 0) {
            d->rtp_late++;
            return 0;
        }
        if (delta > 0) {
            resync = 1;
            gap = (uint32_t)delta;
        }
    }
    size_t count = frames * (size_t)d->channels;
    uint8_t *p = d->scratch;
    int be = big_endian(d);
    for (size_t i = 0; i < count; i++) {
        uint16_t v = (uint16_t)samples[i];
        if (be) {
            p[i * 2] = (uint8_t)(v >> 8);
            p[i * 2 + 1] = (uint8_t)(v & 0xff);
        } else {
            p[i * 2] = (uint8_t)(v & 0xff);
            p[i * 2 + 1] = (uint8_t)(v >> 8);
        }
    }
    if (d->ops->sink_write(d->ops->ctx, p, frames, timestamp) != 1) {
        d->pcm_errors++;
        return 0;
    }
    if (resync) {
        d->rtp_gaps++;
        d->rtp_gap_frames += gap;
    }
    d->have_ts = 1;
    d->expected_ts = timestamp + (uint32_t)frames;
    d->pcm_packets++;
    d->pcm_frames += (unsigned)frames;
    audio_stall_mark(d);
    return 1;
}

void jr_media407_stop_pcm(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return;
    if (d->pcm_open) {
        output_mute(d);
        d->ops->sink_close(d->ops->ctx);
    }
    d->pcm_open = 0;
    d->rate = d->channels = 0;
    d->expected_ts = 0;
    d->have_ts = 0;
    audio_stall_stop(d);
}

void jr_media407_mute_output(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops || !d->pcm_open) return;
    output_mute(d);
}

int jr_media407_unmute_output(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops || !d->pcm_open) return 0;
    if (d->output_configured_muted) return 0;
    if (!d->output_muted) return 1;
    return output_unmute(d);
}

int jr_media407_audio_stall_update(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return -1;
    if (!d->audio_stall_enabled) return 0;
    if (!d->pcm_open || !d->audio_stall_watch) return 0;
    uint32_t now = audio_now(d);
    if ((uint32_t)(now - d->audio_last_ms) < d->audio_stall_ms) return 0;
    if (!d->audio_stalled) {
        d->audio_stalled = 1;
        d->audio_stall_attempts = 0;
        d->audio_stalls++;
    }
    if (d->audio_stall_attempts >= d->audio_recovery_limit) return 0;
    d->audio_stall_attempts++;
    d->audio_recovery_attempts++;
    if (d->ops->reset_output) d->ops->reset_output(d->ops->ctx);
    if (!d->output_muted) output_mute(d);
    if (!d->output_configured_muted) (void)output_unmute(d);
    d->audio_last_ms = now;
    return 1;
}

int jr_media407_mic_start(void *ctx, int rate, int channels,
                          uint32_t timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops || !valid_format(rate, channels))
        return 0;
    if (d->mic_open) jr_media407_mic_stop(d);
    if (!d->ops->mic_open(d->ops->ctx, rate, channels, big_endian(d))) {
        d->mic_errors++;
        return 0;
    }
    d->mic_open = 1;
    d->mic_rate = (unsigned)rate;
    d->mic_channels = (unsigned)channels;
    d->mic_ts = timestamp;
    load_mic_config(d);
    reset_mic_processing(d);
    d->mic_processing = 1;
    return 1;
}

int jr_media407_mic_read(void *ctx, int16_t *samples, size_t cap_frames,
                         size_t *frames, uint32_t *timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->mic_open || !d->ops || !samples ||
        !frames || !timestamp || !cap_frames) return 0;
    *frames = 0;
    size_t got = 0;
    if (d->ops->mic_read(d->ops->ctx, (uint8_t *)samples, cap_frames,
                         &got) != 1) {
        d->mic_errors++;
        return 0;
    }
    if (got > cap_frames) {
        d->mic_errors++;
        return 0;
    }
    int be = big_endian(d);
    size_t count = got * (size_t)d->mic_channels;
    for (size_t i = 0; i < count; i++) {
        unsigned char *p = (unsigned char *)(samples + i);
        uint16_t v;
        if (be)
            v = (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
        else
            v = (uint16_t)(((uint16_t)p[1] << 8) | p[0]);
        samples[i] = (int16_t)v;
    }
    if (d->mic_processing && got)
        process_mic_frames(d, samples, got);
    *timestamp = d->mic_ts;
    *frames = got;
    if (got) {
        d->mic_packets++;
        d->mic_frames += (unsigned)got;
        d->mic_ts += (uint32_t)got;
    }
    return 1;
}

void jr_media407_mic_stop(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return;
    if (d->mic_open) d->ops->mic_close(d->ops->ctx);
    d->mic_open = 0;
    d->mic_rate = d->mic_channels = 0;
    d->mic_ts = 0;
    d->mic_processing = 0;
    d->mic_agc_gain_q8 = 256;
    d->mic_gate_gain_q8 = 256;
    d->mic_agc_attack_shift = 0;
    d->mic_agc_release_shift = 0;
    d->mic_gate_attack_shift = 0;
    d->mic_gate_release_shift = 0;
    d->mic_highpass_active = 0;
    d->mic_highpass_hz = 0;
    d->mic_highpass_alpha_q14 = 0;
    reset_mic_highpass_state(d);
}
