#include "../usb/audio_backend407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake_hw {
    uint32_t regs[16];
    int read_calls, write_calls;
    int fail_read_reg, fail_write_reg;
    int pcm_start_calls, pcm_stop_calls, pcm_write_calls;
    int pcm_start_result, pcm_write_result;
    unsigned pcm_rate, pcm_channels;
    int pcm_big_endian;
    unsigned char pcm_last[128];
    size_t pcm_last_bytes;
    uint32_t pcm_last_ts;
    int pcm_mute_at_start, pcm_route_at_start;
    int pcm_mute_at_stop;
    uint32_t pcm_write_delay_ms;
    int mic_start_calls, mic_stop_calls, mic_read_calls;
    int mic_start_result, mic_read_result, mic_oversize;
    unsigned mic_rate, mic_channels;
    int mic_big_endian;
    unsigned char mic_data[128];
    size_t mic_data_bytes;
    size_t mic_give_frames;
    int reset_calls, reset_seen_muted;
    int display_restore_calls;
    uint32_t now;
};

struct env {
    struct jr_audio_backend407 backend;
    struct jr_audio_backend407_config cfg;
    struct jr_media407 media;
    struct jr_oem407 oem;
    struct fake_hw hw;
    uint8_t pcm_scratch[128];
};

static struct env e;

static int hw_read32(void *ctx, uint32_t address, uint32_t *value)
{
    struct fake_hw *h = ctx;
    h->read_calls++;
    if (!value || address >= 16 || (int)address == h->fail_read_reg)
        return 0;
    *value = h->regs[address];
    return 1;
}

static int hw_write32(void *ctx, uint32_t address, uint32_t value)
{
    struct fake_hw *h = ctx;
    h->write_calls++;
    if (address >= 16 || (int)address == h->fail_write_reg) return 0;
    h->regs[address] = value;
    return 1;
}

static uint32_t hw_time(void *ctx)
{
    struct fake_hw *h = ctx;
    return h->now;
}

static int hw_pcm_start(void *ctx, int rate, int channels, int big_endian)
{
    struct fake_hw *h = ctx;
    h->pcm_start_calls++;
    h->pcm_rate = (unsigned)rate;
    h->pcm_channels = (unsigned)channels;
    h->pcm_big_endian = big_endian;
    h->pcm_mute_at_start = (int)(h->regs[1] & 1u);
    h->pcm_route_at_start = (int)(h->regs[2] & 3u);
    return h->pcm_start_result ? 1 : 0;
}

static int hw_pcm_write(void *ctx, const uint8_t *bytes, size_t length)
{
    struct fake_hw *h = ctx;
    h->pcm_write_calls++;
    h->now += h->pcm_write_delay_ms;
    if (!h->pcm_write_result || !bytes || length > sizeof h->pcm_last)
        return 0;
    memcpy(h->pcm_last, bytes, length);
    h->pcm_last_bytes = length;
    return 1;
}

static void hw_pcm_stop(void *ctx)
{
    struct fake_hw *h = ctx;
    h->pcm_stop_calls++;
    h->pcm_mute_at_stop = (int)(h->regs[1] & 1u);
}

static int hw_mic_start(void *ctx, int rate, int channels, int big_endian)
{
    struct fake_hw *h = ctx;
    h->mic_start_calls++;
    h->mic_rate = (unsigned)rate;
    h->mic_channels = (unsigned)channels;
    h->mic_big_endian = big_endian;
    return h->mic_start_result ? 1 : 0;
}

static int hw_mic_read(void *ctx, uint8_t *bytes, size_t cap_frames,
                       size_t *frames)
{
    struct fake_hw *h = ctx;
    h->mic_read_calls++;
    if (h->mic_read_result != 1 || !bytes || !frames) return 0;
    size_t got = h->mic_give_frames;
    if (got > cap_frames) got = cap_frames;
    size_t length = got * h->mic_channels * 2;
    assert(length <= h->mic_data_bytes && length <= sizeof h->mic_data);
    memcpy(bytes, h->mic_data, length);
    *frames = h->mic_oversize ? cap_frames + 1 : got;
    return 1;
}

static void hw_mic_stop(void *ctx)
{
    struct fake_hw *h = ctx;
    h->mic_stop_calls++;
}

static void hw_reset_device(void *ctx)
{
    struct fake_hw *h = ctx;
    h->reset_calls++;
    h->reset_seen_muted = (int)(h->regs[1] & 1u);
}

static void hw_display_restore(void *ctx)
{
    struct fake_hw *h = ctx;
    h->display_restore_calls++;
}

static void fill_config(struct env *v)
{
    memset(v, 0, sizeof *v);
    struct fake_hw *h = &v->hw;
    h->fail_read_reg = -1;
    h->fail_write_reg = -1;
    h->now = 1000;
    h->regs[1] = 0xabcd0002u; /* preserved bits + mute clear */
    h->regs[2] = 0xf2u;       /* preserved high bits, route OEM (2) */
    h->regs[3] = 0xf303u;     /* profile 3, connected, enabled */
    h->regs[4] = 1u;          /* rear camera initially active */
    h->pcm_start_result = 1;
    h->pcm_write_result = 1;
    h->mic_start_result = 1;
    h->mic_read_result = 1;
    struct jr_audio_backend407_config *c = &v->cfg;
    c->ctx = h;
    c->read32 = hw_read32;
    c->write32 = hw_write32;
    c->time_ms = hw_time;
    c->pcm_start = hw_pcm_start;
    c->pcm_write = hw_pcm_write;
    c->pcm_stop = hw_pcm_stop;
    c->mic_start = hw_mic_start;
    c->mic_read = hw_mic_read;
    c->mic_stop = hw_mic_stop;
    c->reset_device = hw_reset_device;
    c->display_restore = hw_display_restore;
    c->output_reg = 1;
    c->output_gain_mask = 0x0fff0000u;
    c->output_gain_shift = 16;
    c->output_gain_max = 1000;
    c->output_mute_mask = 1;
    c->output_mute_value = 1;
    c->route_reg = 2;
    c->route_mask = 0x3;
    c->route_carplay_value = 1;
    c->route_oem_value = 2;
    c->bt_enabled_reg = 3;
    c->bt_enabled_mask = 0x1;
    c->bt_connected_reg = 3;
    c->bt_connected_mask = 0x2;
    c->bt_profile_reg = 3;
    c->bt_profile_mask = 0x0f00;
    c->bt_profile_shift = 8;
    c->rear_reg = 4;
    c->rear_mask = 0x1;
    c->rear_active_value = 1;
    c->rear_inactive_value = 0;
    c->initial_gain = 800;
    c->pcm_big_endian = 1;
    c->pcm_scratch = v->pcm_scratch;
    c->pcm_scratch_size = sizeof v->pcm_scratch;
    c->mic_config_configured = 1;
    c->mic_config.gate_threshold = 0;
    c->mic_config.target_level = 6000;
    c->mic_config.limiter_threshold = 32767;
    c->mic_config.agc_attack_ms = 1;
    c->mic_config.agc_release_ms = 1;
    c->mic_config.gate_attack_ms = 1;
    c->mic_config.gate_release_ms = 1;
    c->mic_config.min_gain_q8 = 256;
    c->mic_config.max_gain_q8 = 256;
    c->mic_config.highpass_hz = 0;
    c->audio_stall_ms = 100;
    c->audio_recovery_limit = 2;
    c->oem_retry_interval_ms = 100;
    c->oem_retry_max = 2;
}

static void init_backend(void)
{
    assert(jr_audio_backend407_init(&e.backend, &e.cfg) == 0);
    assert(jr_audio_backend407_active(&e.backend) &&
           jr_audio_backend407_media_ops(&e.backend) &&
           jr_audio_backend407_oem_ops(&e.backend));
    assert(jr_media407_init(&e.media,
                            jr_audio_backend407_media_ops(&e.backend)) == 0);
}

static void test_init_validation(void)
{
    fill_config(&e);
    assert(jr_audio_backend407_init(NULL, &e.cfg) < 0);
    assert(jr_audio_backend407_init(&e.backend, NULL) < 0);
    struct jr_audio_backend407_config bad = e.cfg;
    bad.read32 = NULL;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.pcm_write = NULL;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.mic_read = NULL;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.pcm_scratch = NULL;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.initial_gain = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.initial_gain = 1001;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.output_gain_mask = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.output_mute_mask = 0x00010000u;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.output_gain_max = 5000;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.output_gain_shift = 32;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.route_oem_value = 1;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.route_mask = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.bt_enabled_mask = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.bt_connected_mask = 0x1;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.bt_profile_mask = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.bt_profile_shift = 32;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.rear_mask = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.rear_inactive_value = 1;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.mic_config.target_level = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.audio_stall_ms = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.audio_recovery_limit = 33;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.oem_retry_interval_ms = 0;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    bad = e.cfg;
    bad.oem_retry_max = 33;
    assert(jr_audio_backend407_init(&e.backend, &bad) < 0);
    assert(jr_audio_backend407_media_ops(&e.backend) == NULL);
    assert(jr_audio_backend407_oem_ops(&e.backend) == NULL);
    assert(jr_audio_backend407_stats(&e.backend) == NULL);

    fill_config(&e);
    e.cfg.mic_config_configured = 0;
    assert(jr_audio_backend407_init(&e.backend, &e.cfg) == 0);
    assert(jr_audio_backend407_media_ops(&e.backend)->mic_config == NULL);
}

static void test_pcm_open_write_pop(void)
{
    fill_config(&e);
    init_backend();
    assert(jr_media407_set_output(&e.media, 800, 0) == 1);
    e.hw.pcm_start_result = 0;
    assert(jr_media407_open_pcm16(&e.media, 48000, 2) == 0);
    const struct jr_audio_backend407_stats *s =
        jr_audio_backend407_stats(&e.backend);
    assert(s->pcm_start_errors == 1 && !e.media.pcm_open);
    assert(e.hw.pcm_mute_at_start == 1 && e.hw.pcm_route_at_start == 1);
    e.hw.pcm_start_result = 1;

    assert(jr_media407_open_pcm16(&e.media, 48000, 2) == 1);
    assert(e.hw.pcm_start_calls == 2 && e.hw.pcm_rate == 48000 &&
           e.hw.pcm_channels == 2 && e.hw.pcm_big_endian == 1);
    assert(e.hw.pcm_mute_at_start == 1 && e.hw.pcm_route_at_start == 1);
    assert((e.hw.regs[1] & 1u) == 0);
    uint32_t expect = (0xabcd0002u & ~(0x0fff0000u | 1u)) |
        (800u << 16);
    assert(e.hw.regs[1] == expect);
    assert((e.hw.regs[2] & 3u) == 1 && (e.hw.regs[2] & 0xf0u) == 0xf0u);
    assert(s->pcm_opens == 1 && s->output_writes >= 5 &&
           s->route_switches == 2 && s->route_errors == 0);

    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    e.hw.pcm_write_delay_ms = 2;
    assert(jr_media407_write_pcm16(&e.media, pcm, 1, 1000) == 1);
    assert(e.hw.pcm_last_bytes == 4 &&
           !memcmp(e.hw.pcm_last, "\x12\x34\xab\xcd", 4));
    assert(s->pcm_packets == 1 && s->pcm_bytes == 4 &&
           s->last_pcm_write_ms == 2 && s->max_pcm_write_ms == 2);
    e.hw.pcm_write_result = 0;
    assert(jr_media407_write_pcm16(&e.media, pcm, 1, 1001) == 0);
    assert(s->pcm_errors == 2 && s->pcm_write_errors == 1);
    assert(e.media.pcm_errors == 1);
    e.hw.pcm_write_result = 1;

    /* Stall recovery mutes before device reset and unmutes afterwards. */
    e.hw.now = 1120;
    int writes = s->output_writes;
    assert(jr_media407_audio_stall_update(&e.media) == 1);
    assert(e.hw.reset_calls == 1 && e.hw.reset_seen_muted == 1);
    assert(s->resets == 1 && s->output_writes > (uint32_t)writes);
    assert((e.hw.regs[1] & 1u) == 0);

    jr_media407_stop_pcm(&e.media);
    assert(!e.media.pcm_open && e.hw.pcm_stop_calls == 1);
    assert(e.hw.pcm_mute_at_stop == 1 && (e.hw.regs[1] & 1u) == 1);
    assert(s->pcm_closes == 1);

    /* Hardware failures surface through output control counters. */
    e.hw.fail_write_reg = 1;
    const struct jr_media407_ops *mo =
        jr_audio_backend407_media_ops(&e.backend);
    assert(mo->output_control(&e.backend, 0, 500) == 0);
    assert(s->output_errors >= 1);
    e.hw.fail_write_reg = -1;
    assert(mo->output_control(&e.backend, 1, 1001) == 0);
    assert(mo->output_control(NULL, 0, 500) == 0);
    assert(jr_media407_open_pcm16(&e.media, 0, 2) == 0);
    assert(jr_media407_open_pcm16(&e.media, 48000, 0) == 0);
}

static void test_microphone(void)
{
    fill_config(&e);
    init_backend();
    const struct jr_audio_backend407_stats *s =
        jr_audio_backend407_stats(&e.backend);
    const unsigned char wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(e.hw.mic_data, wire, sizeof wire);
    e.hw.mic_data_bytes = sizeof wire;
    e.hw.mic_give_frames = 1;
    assert(jr_media407_mic_start(&e.media, 48000, 2, 100) == 1);
    assert(e.hw.mic_start_calls == 1 && e.hw.mic_rate == 48000 &&
           e.hw.mic_channels == 2 && e.hw.mic_big_endian == 1);
    int16_t out[4];
    size_t got = 0;
    uint32_t ts = 0;
    assert(jr_media407_mic_read(&e.media, out, 2, &got, &ts) == 1);
    assert(got == 1 && ts == 100);
    assert(out[0] == (int16_t)0x1234 && out[1] == (int16_t)0xabcd);
    assert(s->mic_reads == 1 && s->mic_frames == 1 && s->mic_errors == 0);

    e.hw.mic_read_result = 0;
    assert(jr_media407_mic_read(&e.media, out, 2, &got, &ts) == 0);
    assert(s->mic_errors == 1);
    e.hw.mic_read_result = 1;
    e.hw.mic_oversize = 1;
    assert(jr_media407_mic_read(&e.media, out, 2, &got, &ts) == 0);
    assert(s->mic_errors == 2);
    e.hw.mic_oversize = 0;

    /* Filter/AGC config is supplied through the backend callback. */
    struct jr_media407_mic_config cfg = e.cfg.mic_config;
    cfg.highpass_hz = 120;
    assert(jr_media407_configure_mic(&e.media, &cfg) == 1);
    assert(e.media.mic_highpass_active);
    unsigned filtered = e.media.mic_filtered_frames;
    assert(jr_media407_mic_read(&e.media, out, 2, &got, &ts) == 1);
    assert(got == 1 && e.media.mic_filtered_frames == filtered + 1);
    assert(out[0] != (int16_t)0x1234);
    jr_media407_mic_stop(&e.media);
    assert(!e.media.mic_open && e.hw.mic_stop_calls == 1 &&
           s->mic_closes == 1);
    assert(jr_media407_mic_start(&e.media, 48000, 0, 0) == 0);
    assert(jr_media407_mic_start(&e.media, 48000, 2, 250) == 1);
    jr_media407_mic_stop(&e.media);
}

static void test_oem_preserve_route(void)
{
    fill_config(&e);
    init_backend();
    const struct jr_oem407_ops *oo = jr_audio_backend407_oem_ops(&e.backend);
    const struct jr_audio_backend407_stats *s =
        jr_audio_backend407_stats(&e.backend);
    assert(oo && oo->bluetooth_get && oo->bluetooth_set &&
           oo->rear_camera_get && oo->rear_camera_set &&
           oo->display_restore && oo->audio_route_oem);
    struct jr_oem407_bluetooth bt;
    memset(&bt, 0, sizeof bt);
    assert(oo->bluetooth_get(&e.backend, &bt) == 1);
    assert(bt.enabled == 1 && bt.connected == 1 && bt.profile == 3);
    int rear = 0;
    assert(oo->rear_camera_get(&e.backend, &rear) == 1 && rear == 1);

    assert(jr_oem407_init(&e.oem, oo) == 0);
    assert(jr_oem407_carplay(&e.oem) == 1);
    e.hw.regs[3] = 0xf100u;
    assert(jr_oem407_guard(&e.oem) == 1);
    assert(e.hw.regs[3] == 0xf303u);
    assert(s->bt_writes >= 1);
    e.hw.regs[3] = 0xf000u;
    assert(jr_oem407_disconnected(&e.oem) == 1);
    assert(jr_oem407_stage(&e.oem) == JR_OEM407_FALLBACK);
    assert(e.hw.regs[3] == 0xf303u);

    /* Opening PCM routes to CarPlay and unmutes; OEM return mutes first. */
    assert(jr_oem407_carplay(&e.oem) == 1);
    assert(jr_media407_open_pcm16(&e.media, 48000, 2) == 1);
    assert((e.hw.regs[2] & 3u) == 1 && (e.hw.regs[1] & 1u) == 0);
    e.hw.regs[4] = 0;
    e.hw.regs[3] = 0xf200u;
    assert(jr_oem407_return_oem(&e.oem) == 1);
    assert(jr_oem407_stage(&e.oem) == JR_OEM407_OEM);
    assert(e.hw.regs[2] == 0xf2u && (e.hw.regs[2] & 3u) == 2);
    assert(e.hw.regs[4] == 1 && e.hw.regs[3] == 0xf303u);
    assert((e.hw.regs[1] & 1u) == 1);
    assert(e.hw.display_restore_calls == 1 && s->display_restores == 1);
    assert(s->audio_routes == 1 && s->route_errors == 0);

    /* Route failure: rear/BT/display still restore, then timed retry passes. */
    assert(jr_oem407_carplay(&e.oem) == 1);
    e.hw.regs[4] = 0;
    e.hw.regs[3] = 0xf100u;
    e.hw.fail_write_reg = 2;
    assert(jr_oem407_return_oem(&e.oem) == 0);
    assert(jr_oem407_stage(&e.oem) == JR_OEM407_FALLBACK);
    assert(e.hw.regs[4] == 1 && e.hw.regs[3] == 0xf303u);
    assert(e.hw.display_restore_calls == 2 && s->route_errors == 1);
    e.hw.fail_write_reg = -1;
    e.hw.now += 100;
    assert(jr_oem407_audio_retry_update(&e.oem) == 1);
    assert(jr_oem407_stage(&e.oem) == JR_OEM407_OEM);
    assert(e.hw.regs[2] == 0xf2u && s->audio_routes == 2);

    /* Direct hardware error counters for BT/rear and invalid arguments. */
    e.hw.fail_read_reg = 3;
    assert(oo->bluetooth_get(&e.backend, &bt) == 0 && s->bt_errors == 1);
    e.hw.fail_read_reg = -1;
    e.hw.fail_write_reg = 3;
    assert(oo->bluetooth_set(&e.backend, &bt) == 0 && s->bt_errors == 2);
    e.hw.fail_write_reg = -1;
    e.hw.fail_read_reg = 4;
    assert(oo->rear_camera_get(&e.backend, &rear) == 0 &&
           s->rear_errors == 1);
    e.hw.fail_read_reg = -1;
    e.hw.fail_write_reg = 4;
    assert(oo->rear_camera_set(&e.backend, 1) == 0 && s->rear_errors == 2);
    e.hw.fail_write_reg = -1;
    assert(oo->rear_camera_get(NULL, &rear) == 0);
    assert(oo->bluetooth_get(&e.backend, NULL) == 0);
    assert(oo->audio_route_oem(NULL) == 0);
    (void)jr_oem407_audio_retry_update(NULL);
}

static void test_shutdown(void)
{
    fill_config(&e);
    init_backend();
    const struct jr_audio_backend407_stats *s =
        jr_audio_backend407_stats(&e.backend);
    const struct jr_media407_ops *mo =
        jr_audio_backend407_media_ops(&e.backend);
    const struct jr_oem407_ops *oo = jr_audio_backend407_oem_ops(&e.backend);
    assert(jr_media407_open_pcm16(&e.media, 48000, 2) == 1);
    assert(jr_media407_mic_start(&e.media, 48000, 2, 0) == 1);
    unsigned char mic[4] = {0};
    size_t frames = 0;
    assert(mo->mic_read(&e.backend, mic, 1, &frames) == 1);
    assert(frames == 0); /* mic_give_frames is zero by default */
    jr_audio_backend407_shutdown(&e.backend);
    assert(!jr_audio_backend407_active(&e.backend));
    assert(e.hw.pcm_stop_calls == 1 && e.hw.mic_stop_calls == 1);
    assert((e.hw.regs[1] & 1u) == 1);
    assert(s->pcm_closes == 1 && s->mic_closes == 1);
    unsigned char pcm[4] = {0};
    assert(mo->sink_write(&e.backend, pcm, 1, 0) == 0);
    assert(mo->sink_open(&e.backend, 48000, 2, 0) == 0);
    assert(oo->bluetooth_get(&e.backend, NULL) == 0);
    jr_audio_backend407_shutdown(&e.backend);
    assert(s->pcm_closes == 1 && s->mic_closes == 1);
}

int main(void)
{
    test_init_validation();
    test_pcm_open_write_pop();
    test_microphone();
    test_oem_preserve_route();
    test_shutdown();
    puts("PASS audio_backend407: PCM/mic wiring, pop-free gain/mute, OEM "
         "route and BT/rear camera preservation");
    return 0;
}
