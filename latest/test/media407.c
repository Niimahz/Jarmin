#include "../usb/media407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

struct fake {
    int sink_open_calls, sink_open_result, sink_close_calls;
    unsigned sink_rate, sink_channels;
    int sink_be;
    int sink_write_calls, sink_write_result;
    unsigned char sink_last[64];
    size_t sink_last_bytes;
    size_t sink_last_frames;
    uint32_t sink_last_ts;
    int mic_open_calls, mic_open_result, mic_close_calls;
    unsigned mic_rate, mic_channels;
    int mic_be;
    int mic_read_calls, mic_read_result;
    unsigned char mic_data[4096];
    size_t mic_data_bytes;
    size_t mic_give_frames;
    int mic_override;
    size_t mic_got_frames;
    int mic_config_calls, mic_config_result;
    struct jr_media407_mic_config mic_config_value;
    int output_control_calls, output_fail_remaining;
    int output_reset_calls;
    uint32_t now;
    int output_muted;
    unsigned output_gain;
    int muted_at_close;
    unsigned gain_at_close;
    int log_muted[32];
    unsigned log_gain[32];
    unsigned log_count;
};

struct env {
    struct jr_media407 d;
    struct fake f;
    struct jr_media407_ops ops;
    uint8_t scratch[64];
};

static struct env e;

static int sink_open(void *ctx, int rate, int channels, int be)
{
    struct fake *f = ctx;
    f->sink_open_calls++;
    f->sink_rate = (unsigned)rate;
    f->sink_channels = (unsigned)channels;
    f->sink_be = be;
    return f->sink_open_result;
}

static int sink_write(void *ctx, const uint8_t *pcm, size_t frames,
                      uint32_t timestamp)
{
    struct fake *f = ctx;
    f->sink_write_calls++;
    size_t bytes = frames * f->sink_channels * 2;
    assert(pcm && bytes <= sizeof f->sink_last && bytes <= 64);
    memcpy(f->sink_last, pcm, bytes);
    f->sink_last_bytes = bytes;
    f->sink_last_frames = frames;
    f->sink_last_ts = timestamp;
    return f->sink_write_result;
}

static void sink_close(void *ctx)
{
    struct fake *f = ctx;
    f->sink_close_calls++;
    f->muted_at_close = f->output_muted;
    f->gain_at_close = f->output_gain;
}

static int mic_open(void *ctx, int rate, int channels, int be)
{
    struct fake *f = ctx;
    f->mic_open_calls++;
    f->mic_rate = (unsigned)rate;
    f->mic_channels = (unsigned)channels;
    f->mic_be = be;
    return f->mic_open_result;
}

static int mic_read(void *ctx, uint8_t *pcm, size_t cap_frames, size_t *frames)
{
    struct fake *f = ctx;
    f->mic_read_calls++;
    if (f->mic_read_result != 1) return 0;
    size_t got = f->mic_override ? f->mic_got_frames : f->mic_give_frames;
    if (!f->mic_override && got > cap_frames) got = cap_frames;
    size_t copy_frames = got > cap_frames ? cap_frames : got;
    size_t bytes = copy_frames * f->mic_channels * 2;
    assert(bytes <= f->mic_data_bytes);
    memcpy(pcm, f->mic_data, bytes);
    *frames = got;
    return 1;
}

static void mic_close(void *ctx)
{
    struct fake *f = ctx;
    f->mic_close_calls++;
}

static int mic_config(void *ctx, struct jr_media407_mic_config *config)
{
    struct fake *f = ctx;
    f->mic_config_calls++;
    if (!config) return 0;
    if (f->mic_config_result != 1) return 0;
    *config = f->mic_config_value;
    return 1;
}

static int output_control(void *ctx, int muted, unsigned gain)
{
    struct fake *f = ctx;
    f->output_control_calls++;
    if (f->output_fail_remaining > 0) {
        f->output_fail_remaining--;
        return 0;
    }
    f->output_muted = muted ? 1 : 0;
    f->output_gain = gain;
    if (f->log_count < 32) {
        f->log_muted[f->log_count] = muted ? 1 : 0;
        f->log_gain[f->log_count] = gain;
        f->log_count++;
    }
    return 1;
}

static void output_reset(void *ctx)
{
    struct fake *f = ctx;
    f->output_reset_calls++;
}

static uint32_t stall_time(void *ctx)
{
    struct fake *f = ctx;
    return f->now;
}

static void fill_ops(struct env *v, int big_endian, size_t scratch_size)
{
    memset(v, 0, sizeof *v);
    struct jr_media407_ops *o = &v->ops;
    o->ctx = &v->f;
    o->sink_open = sink_open;
    o->sink_write = sink_write;
    o->sink_close = sink_close;
    o->mic_open = mic_open;
    o->mic_read = mic_read;
    o->mic_close = mic_close;
    o->output_control = output_control;
    o->reset_output = output_reset;
    o->initial_gain = 800;
    o->pcm_big_endian = big_endian;
    o->pcm_scratch = v->scratch;
    o->pcm_scratch_size = scratch_size ? scratch_size : sizeof v->scratch;
    v->f.sink_open_result = 1;
    v->f.sink_write_result = 1;
    v->f.mic_open_result = 1;
    v->f.mic_read_result = 1;
}

static void setup(struct env *v, int big_endian)
{
    fill_ops(v, big_endian, 0);
    assert(jr_media407_init(&v->d, &v->ops) == 0);
    assert(jr_media407_open_pcm16(&v->d, 48000, 2) == 1);
}

static void neutral_mic_config(struct env *v)
{
    struct jr_media407_mic_config c = {
        .gate_threshold = 0,
        .target_level = 6000,
        .limiter_threshold = 32767,
        .agc_attack_ms = 1,
        .agc_release_ms = 1,
        .gate_attack_ms = 1,
        .gate_release_ms = 1,
        .min_gain_q8 = 256,
        .max_gain_q8 = 256
    };
    assert(jr_media407_configure_mic(&v->d, &c) == 1);
}

static void fill_mic_constant(struct fake *f, unsigned channels,
                              int16_t value, size_t frames)
{
    size_t samples = frames * channels;
    assert(samples * 2 <= sizeof f->mic_data);
    uint16_t v = (uint16_t)value;
    for (size_t i = 0; i < samples; i++) {
        f->mic_data[i * 2] = (unsigned char)(v & 0xff);
        f->mic_data[i * 2 + 1] = (unsigned char)(v >> 8);
    }
    f->mic_data_bytes = samples * 2;
    f->mic_give_frames = frames;
}

static const int16_t sine32[32] = {
    0, 1951, 3827, 5556, 7071, 8315, 9239, 9808,
    10000, 9808, 9239, 8315, 7071, 5556, 3827, 1951,
    0, -1951, -3827, -5556, -7071, -8315, -9239, -9808,
    -10000, -9808, -9239, -8315, -7071, -5556, -3827, -1951
};

static void fill_mic_sine(struct fake *f, unsigned channels,
                          uint32_t phase_inc, uint32_t *phase, size_t frames)
{
    size_t samples = frames * channels;
    assert(samples * 2 <= sizeof f->mic_data);
    for (size_t i = 0; i < frames; i++) {
        uint32_t p = *phase;
        unsigned idx = (p >> 27) & 31u;
        int32_t frac = (int32_t)((p >> 11) & 0xFFFFu);
        int32_t a = sine32[idx];
        int32_t b = sine32[(idx + 1) & 31u];
        int16_t v = (int16_t)(a + (((b - a) * frac) >> 16));
        uint16_t u = (uint16_t)v;
        for (unsigned c = 0; c < channels; c++) {
            size_t pos = (i * channels + c) * 2;
            f->mic_data[pos] = (unsigned char)(u & 0xff);
            f->mic_data[pos + 1] = (unsigned char)(u >> 8);
        }
        *phase += phase_inc;
    }
    f->mic_data_bytes = samples * 2;
    f->mic_give_frames = frames;
}

static void highpass_mic_config(struct jr_media407_mic_config *c,
                                uint16_t hz)
{
    *c = (struct jr_media407_mic_config){
        .gate_threshold = 0,
        .target_level = 6000,
        .limiter_threshold = 32767,
        .agc_attack_ms = 1,
        .agc_release_ms = 1,
        .gate_attack_ms = 1,
        .gate_release_ms = 1,
        .min_gain_q8 = 256,
        .max_gain_q8 = 256,
        .highpass_hz = hz
    };
}

static void test_init(void)
{
    struct env v;
    fill_ops(&v, 0, 0);
    assert(jr_media407_init(NULL, &v.ops) < 0);
    assert(jr_media407_init(&v.d, NULL) < 0);
    struct jr_media407_ops bad = v.ops;
    bad.sink_open = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.sink_write = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.sink_close = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.mic_open = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.mic_read = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.mic_close = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.output_control = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.initial_gain = 0;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.initial_gain = 1001;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.pcm_scratch = NULL;
    assert(jr_media407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.pcm_scratch_size = 0;
    assert(jr_media407_init(&v.d, &bad) < 0);
    assert(jr_media407_init(&v.d, &v.ops) == 0);
    assert(v.d.active && v.d.ops == &v.ops &&
           v.d.scratch == v.scratch && v.d.scratch_size == sizeof v.scratch);
    assert(!v.d.pcm_open && !v.d.mic_open);
    assert(v.d.initial_gain == 800 && v.d.current_gain == 800 &&
           v.d.output_muted && v.d.mutes == 0 && v.d.unmutes == 0 &&
           v.d.backend_errors == 0);
    assert(jr_media407_pcm_big_endian(&v.d) == 0);
    fill_ops(&v, 1, 0);
    assert(jr_media407_init(&v.d, &v.ops) == 0);
    assert(jr_media407_pcm_big_endian(&v.d) == 1);
    assert(jr_media407_pcm_big_endian(NULL) == 0);
}

static void test_pcm_open_stop(void)
{
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    int16_t smp[2] = {1, 2};
    assert(jr_media407_write_pcm16(&e.d, smp, 2, 100) == 0);
    jr_media407_stop_pcm(&e.d);
    assert(e.f.sink_close_calls == 0);
    assert(jr_media407_open_pcm16(&e.d, 7999, 2) == 0);
    assert(jr_media407_open_pcm16(&e.d, 192001, 2) == 0);
    assert(jr_media407_open_pcm16(&e.d, 48000, 0) == 0);
    assert(jr_media407_open_pcm16(&e.d, 48000, 9) == 0);
    assert(e.f.sink_open_calls == 0);
    e.f.sink_open_result = 0;
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 0);
    assert(!e.d.pcm_open && e.f.sink_open_calls == 1);
    e.f.sink_open_result = 1;
    assert(jr_media407_open_pcm16(&e.d, 44100, 1) == 1);
    assert(e.d.pcm_open && e.f.sink_open_calls == 2 &&
           e.f.sink_rate == 44100 && e.f.sink_channels == 1 &&
           e.f.sink_be == 0);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.f.sink_close_calls == 1 && e.f.sink_open_calls == 3);
    jr_media407_stop_pcm(&e.d);
    jr_media407_stop_pcm(&e.d);
    assert(!e.d.pcm_open && e.f.sink_close_calls == 2);
    assert(jr_media407_open_pcm16(NULL, 48000, 2) == 0);
    jr_media407_stop_pcm(NULL);
    jr_media407_stop_pcm(&e.d);
}

static void test_endian_and_rtp(void)
{
    setup(&e, 0);
    const int16_t le_samples[2] = {(int16_t)0x1234, (int16_t)0xABCD};
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 1000) == 1);
    assert(e.f.sink_write_calls == 1 && e.f.sink_last_frames == 1 &&
           e.f.sink_last_ts == 1000 && e.f.sink_last_bytes == 4);
    assert(!memcmp(e.f.sink_last, "\x34\x12\xcd\xab", 4));
    assert(e.d.pcm_packets == 1 && e.d.pcm_frames == 1 &&
           e.d.have_ts && e.d.expected_ts == 1001);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 1001) == 1);
    assert(e.f.sink_last_bytes == 4 && e.f.sink_last_ts == 1001 &&
           e.d.expected_ts == 1002);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 1001) == 0);
    assert(e.d.rtp_late == 1 && e.f.sink_write_calls == 2);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 1000) == 0);
    assert(e.d.rtp_late == 2);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 1102) == 1);
    assert(e.d.rtp_gaps == 1 && e.d.rtp_gap_frames == 100 &&
           e.d.expected_ts == 1103 && e.f.sink_write_calls == 3);

    jr_media407_stop_pcm(&e.d);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 0xFFFFFFFFu) == 1);
    assert(e.d.expected_ts == 0);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 0) == 1);
    assert(e.d.expected_ts == 1);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 0) == 0);
    assert(e.d.rtp_late == 3);

    jr_media407_stop_pcm(&e.d);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    e.f.sink_write_result = 0;
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 100) == 0);
    assert(e.d.pcm_errors == 1 && !e.d.have_ts);
    e.f.sink_write_result = 1;
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 500) == 1);
    assert(e.d.rtp_gaps == 1 && e.d.expected_ts == 501);
    e.f.sink_write_result = 0;
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 501) == 0);
    assert(e.d.expected_ts == 501);
    e.f.sink_write_result = 1;
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 501) == 1);
    assert(e.d.rtp_gaps == 1 && e.d.expected_ts == 502);

    int calls = e.f.sink_write_calls;
    assert(jr_media407_write_pcm16(&e.d, NULL, 0, 777) == 1);
    assert(e.f.sink_write_calls == calls && e.d.expected_ts == 502);
    assert(jr_media407_write_pcm16(&e.d, NULL, 2, 502) == 0);

    setup(&e, 1);
    assert(e.f.sink_be == 1);
    assert(jr_media407_write_pcm16(&e.d, le_samples, 1, 2000) == 1);
    assert(!memcmp(e.f.sink_last, "\x12\x34\xab\xcd", 4));

    fill_ops(&e, 0, 4);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    const int16_t four[4] = {1, 2, 3, 4};
    assert(jr_media407_write_pcm16(&e.d, four, 2, 1) == 0);
    assert(e.f.sink_write_calls == 0 && !e.d.have_ts);
    assert(jr_media407_write_pcm16(&e.d, four, 1, 1) == 1);
    assert(e.f.sink_last_bytes == 4 && e.f.sink_write_calls == 1);
}

static void test_mic(void)
{
    setup(&e, 0);
    neutral_mic_config(&e);
    int16_t smp[2] = {1, 2};
    size_t got = 99;
    uint32_t ts = 99;
    int calls = e.f.mic_read_calls;
    assert(jr_media407_mic_read(&e.d, smp, 1, &got, &ts) == 0);
    assert(e.f.mic_read_calls == calls);
    assert(jr_media407_mic_start(&e.d, 7999, 2, 10) == 0);
    assert(jr_media407_mic_start(&e.d, 48000, 0, 10) == 0);
    e.f.mic_open_result = 0;
    assert(jr_media407_mic_start(&e.d, 48000, 2, 10) == 0);
    assert(e.d.mic_errors == 1 && !e.d.mic_open);
    e.f.mic_open_result = 1;
    assert(jr_media407_mic_start(&e.d, 48000, 2, 5000) == 1);
    assert(e.d.mic_open && e.f.mic_open_calls == 2 &&
           e.f.mic_rate == 48000 && e.f.mic_channels == 2 &&
           e.f.mic_be == 0);

    assert(jr_media407_mic_read(&e.d, NULL, 1, &got, &ts) == 0);
    assert(jr_media407_mic_read(&e.d, smp, 1, NULL, &ts) == 0);
    assert(jr_media407_mic_read(&e.d, smp, 1, &got, NULL) == 0);
    assert(jr_media407_mic_read(&e.d, smp, 0, &got, &ts) == 0);
    e.f.mic_read_result = 0;
    assert(jr_media407_mic_read(&e.d, smp, 2, &got, &ts) == 0);
    assert(e.d.mic_errors == 2);
    e.f.mic_read_result = 1;

    e.f.mic_give_frames = 0;
    got = 99;
    ts = 99;
    assert(jr_media407_mic_read(&e.d, smp, 2, &got, &ts) == 1);
    assert(got == 0 && ts == 5000 && e.d.mic_packets == 0 &&
           e.d.mic_frames == 0);

    const unsigned char le_wire[8] = {
        0x34, 0x12, 0xcd, 0xab, 0x01, 0x00, 0xff, 0x7f
    };
    memcpy(e.f.mic_data, le_wire, sizeof le_wire);
    e.f.mic_data_bytes = sizeof le_wire;
    e.f.mic_give_frames = 2;
    int16_t out[4] = {0};
    assert(jr_media407_mic_read(&e.d, out, 4, &got, &ts) == 1);
    assert(got == 2 && ts == 5000);
    assert(out[0] == (int16_t)0x1234 && out[1] == (int16_t)0xabcd &&
           out[2] == (int16_t)0x0001 && out[3] == (int16_t)0x7fff);
    assert(e.d.mic_packets == 1 && e.d.mic_frames == 2 &&
           e.d.mic_ts == 5002);
    e.f.mic_give_frames = 1;
    assert(jr_media407_mic_read(&e.d, out, 4, &got, &ts) == 1);
    assert(got == 1 && ts == 5002 && e.d.mic_ts == 5003);
    e.f.mic_override = 1;
    e.f.mic_got_frames = 3;
    got = 77;
    assert(jr_media407_mic_read(&e.d, out, 2, &got, &ts) == 0);
    assert(got == 0 && e.d.mic_errors == 3 && e.d.mic_ts == 5003);
    e.f.mic_override = 0;

    assert(e.d.mic_open);
    jr_media407_stop_pcm(&e.d);
    assert(e.d.mic_open && e.f.mic_close_calls == 0);
    jr_media407_mic_stop(&e.d);
    jr_media407_mic_stop(&e.d);
    assert(!e.d.mic_open && e.f.mic_close_calls == 1);
    assert(jr_media407_mic_read(&e.d, out, 2, &got, &ts) == 0);
    assert(jr_media407_mic_start(NULL, 48000, 2, 0) == 0);
    jr_media407_mic_stop(NULL);

    setup(&e, 1);
    neutral_mic_config(&e);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 100) == 1);
    assert(e.f.mic_be == 1);
    const unsigned char be_wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(e.f.mic_data, be_wire, sizeof be_wire);
    e.f.mic_data_bytes = sizeof be_wire;
    e.f.mic_give_frames = 1;
    assert(jr_media407_mic_read(&e.d, out, 2, &got, &ts) == 1);
    assert(got == 1 && ts == 100 && out[0] == (int16_t)0x1234 &&
           out[1] == (int16_t)0xabcd && e.d.mic_ts == 101);
}

static void test_mic_processing(void)
{
    /* Silence: gate stays closed, output is zero, RTP timestamp advances. */
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 100) == 1);
    int16_t out[512];
    size_t got = 0;
    uint32_t ts = 0;
    for (unsigned block = 0; block < 4; block++) {
        fill_mic_constant(&e.f, 2, 0, 64);
        assert(jr_media407_mic_read(&e.d, out, 64, &got, &ts) == 1);
        assert(got == 64 && ts == 100 + block * 64);
        for (unsigned i = 0; i < 128; i++) assert(out[i] == 0);
    }
    assert(e.d.mic_gated_frames == 256);
    assert(e.d.mic_gate_gain_q8 == 0);
    assert(e.d.mic_agc_gain_q8 == 256);
    assert(e.d.mic_limited_frames == 0 && e.d.mic_saturated_frames == 0);
    assert(e.d.mic_ts == 356);
    jr_media407_mic_stop(&e.d);
    assert(!e.d.mic_processing && e.d.mic_agc_gain_q8 == 256 &&
           e.d.mic_gate_gain_q8 == 256 &&
           e.d.mic_agc_attack_shift == 0 &&
           e.d.mic_agc_release_shift == 0 &&
           e.d.mic_gate_attack_shift == 0 &&
           e.d.mic_gate_release_shift == 0);

    /* Weak speech: AGC raises the gain toward the target level. */
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    struct jr_media407_mic_config cfg = {
        .gate_threshold = 100,
        .target_level = 2000,
        .limiter_threshold = 30000,
        .agc_attack_ms = 1,
        .agc_release_ms = 1,
        .gate_attack_ms = 1,
        .gate_release_ms = 1,
        .min_gain_q8 = 64,
        .max_gain_q8 = 2048
    };
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 1000) == 1);
    assert(e.d.mic_processing && e.d.mic_agc_gain_q8 == 256);
    for (unsigned block = 0; block < 8; block++) {
        fill_mic_constant(&e.f, 2, 400, 256);
        assert(jr_media407_mic_read(&e.d, out, 256, &got, &ts) == 1);
        assert(got == 256 && ts == 1000 + block * 256);
    }
    assert(e.d.mic_agc_gain_q8 > 256 &&
           e.d.mic_agc_gain_q8 <= cfg.max_gain_q8);
    int32_t magnitude = out[510] < 0 ? -out[510] : out[510];
    assert(magnitude >= 1500 && magnitude <= 2400);
    assert(e.d.mic_limited_frames == 0 && e.d.mic_saturated_frames == 0);
    assert(e.d.mic_gated_frames == 0);
    assert(e.d.mic_ts == 1000 + 8 * 256);
    jr_media407_mic_stop(&e.d);
    assert(!e.d.mic_processing && e.d.mic_agc_gain_q8 == 256 &&
           e.d.mic_gate_gain_q8 == 256);

    /* Loud saturated speech: fixed boost then limiter/soft clip. */
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    cfg.gate_threshold = 100;
    cfg.target_level = 8000;
    cfg.limiter_threshold = 12000;
    cfg.min_gain_q8 = 512;
    cfg.max_gain_q8 = 512;
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 5000) == 1);
    fill_mic_constant(&e.f, 2, 30000, 8);
    assert(jr_media407_mic_read(&e.d, out, 8, &got, &ts) == 1);
    assert(got == 8 && ts == 5000);
    for (unsigned i = 0; i < 16; i++) assert(out[i] == 22383);
    assert(e.d.mic_saturated_frames == 8);
    assert(e.d.mic_limited_frames == 8);
    assert(e.d.mic_gated_frames == 0);
    assert(e.d.mic_ts == 5008);
    fill_mic_constant(&e.f, 2, (int16_t)-30000, 8);
    assert(jr_media407_mic_read(&e.d, out, 8, &got, &ts) == 1);
    for (unsigned i = 0; i < 16; i++) assert(out[i] == -22384);
    assert(e.d.mic_saturated_frames == 16 &&
           e.d.mic_limited_frames == 16);
    jr_media407_mic_stop(&e.d);

    /* Invalid settings are rejected and leave the last valid config. */
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    struct jr_media407_mic_config good = {
        .gate_threshold = 200,
        .target_level = 5000,
        .limiter_threshold = 20000,
        .agc_attack_ms = 10,
        .agc_release_ms = 100,
        .gate_attack_ms = 5,
        .gate_release_ms = 50,
        .min_gain_q8 = 128,
        .max_gain_q8 = 1024
    };
    assert(jr_media407_configure_mic(&e.d, &good) == 1);
    assert(e.d.mic_config_errors == 0);
    struct jr_media407_mic_config bad = good;
    bad.gate_threshold = -1;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.gate_threshold = good.target_level;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.target_level = good.limiter_threshold;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.limiter_threshold = 32768;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.agc_attack_ms = 0;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.agc_release_ms = 1001;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.gate_attack_ms = 0;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.gate_release_ms = 1001;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.min_gain_q8 = 8;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.max_gain_q8 = 4097;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    bad = good;
    bad.min_gain_q8 = 2000;
    bad.max_gain_q8 = 1000;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    assert(e.d.mic_config_errors == 11);
    assert(e.d.mic_cfg.gate_threshold == good.gate_threshold &&
           e.d.mic_cfg.target_level == good.target_level &&
           e.d.mic_cfg.limiter_threshold == good.limiter_threshold &&
           e.d.mic_cfg.agc_attack_ms == good.agc_attack_ms &&
           e.d.mic_cfg.agc_release_ms == good.agc_release_ms &&
           e.d.mic_cfg.min_gain_q8 == good.min_gain_q8 &&
           e.d.mic_cfg.max_gain_q8 == good.max_gain_q8);

    /* Configuration callback: valid applies, invalid/failure falls back. */
    fill_ops(&e, 0, 0);
    e.ops.mic_config = mic_config;
    e.f.mic_config_result = 1;
    e.f.mic_config_value = good;
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 7) == 1);
    assert(e.f.mic_config_calls == 1 && e.d.mic_config_errors == 0);
    assert(e.d.mic_cfg.gate_threshold == good.gate_threshold &&
           e.d.mic_cfg.target_level == good.target_level &&
           e.d.mic_cfg.limiter_threshold == good.limiter_threshold &&
           e.d.mic_cfg.max_gain_q8 == good.max_gain_q8);
    jr_media407_mic_stop(&e.d);

    struct jr_media407_mic_config invalid = good;
    invalid.target_level = 30000;
    invalid.limiter_threshold = 20000;
    e.f.mic_config_value = invalid;
    assert(jr_media407_mic_start(&e.d, 48000, 2, 8) == 1);
    assert(e.f.mic_config_calls == 2 && e.d.mic_config_errors == 1);
    assert(e.d.mic_cfg.gate_threshold == 300 &&
           e.d.mic_cfg.target_level == 6000 &&
           e.d.mic_cfg.limiter_threshold == 24000);
    jr_media407_mic_stop(&e.d);

    e.f.mic_config_result = 0;
    assert(jr_media407_mic_start(&e.d, 48000, 2, 9) == 1);
    assert(e.f.mic_config_calls == 3 && e.d.mic_config_errors == 2);
    assert(e.d.mic_cfg.gate_threshold == 300 &&
           e.d.mic_cfg.target_level == 6000 &&
           e.d.mic_cfg.limiter_threshold == 24000);
    jr_media407_mic_stop(&e.d);
    assert(jr_media407_configure_mic(NULL, &good) == 0);
    assert(jr_media407_configure_mic(&e.d, NULL) == 0);
}

static void test_mic_highpass(void)
{
    struct jr_media407_mic_config cfg;
    struct jr_media407_mic_config bad;
    int16_t out[512];
    size_t got = 0;
    uint32_t ts = 0;

    /* Shape validation, disabled filter and defaults. */
    highpass_mic_config(&cfg, 120);
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    bad = cfg;
    bad.highpass_hz = 10;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    assert(e.d.mic_config_errors == 1 && e.d.mic_cfg.highpass_hz == 120);
    bad.highpass_hz = 2001;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    assert(e.d.mic_config_errors == 2 && e.d.mic_cfg.highpass_hz == 120);
    bad.highpass_hz = 20;
    assert(jr_media407_configure_mic(&e.d, &bad) == 1);
    bad.highpass_hz = 2000;
    assert(jr_media407_configure_mic(&e.d, &bad) == 1);
    assert(e.d.mic_cfg.highpass_hz == 2000);

    highpass_mic_config(&cfg, 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 1, 30) == 1);
    assert(!e.d.mic_highpass_active && e.d.mic_highpass_hz == 0 &&
           e.d.mic_highpass_alpha_q14 == 0);
    fill_mic_constant(&e.f, 1, 5000, 8);
    assert(jr_media407_mic_read(&e.d, out, 8, &got, &ts) == 1);
    assert(got == 8 && ts == 30);
    for (unsigned i = 0; i < 8; i++) assert(out[i] == 5000);
    assert(e.d.mic_filtered_frames == 0);
    jr_media407_mic_stop(&e.d);

    /* Callback configuration rejected by cutoff/rate ratio falls back. */
    fill_ops(&e, 0, 0);
    e.ops.mic_config = mic_config;
    e.f.mic_config_result = 1;
    highpass_mic_config(&cfg, 2000);
    e.f.mic_config_value = cfg;
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_mic_start(&e.d, 8000, 1, 40) == 1);
    assert(e.f.mic_config_calls == 1 && e.d.mic_config_errors == 1);
    assert(e.d.mic_cfg.highpass_hz == 120 &&
           e.d.mic_highpass_active && e.d.mic_highpass_hz == 120);
    jr_media407_mic_stop(&e.d);
    assert(jr_media407_mic_start(&e.d, 16000, 1, 40) == 1);
    assert(e.f.mic_config_calls == 2 && e.d.mic_config_errors == 1);
    assert(e.d.mic_cfg.highpass_hz == 2000 &&
           e.d.mic_highpass_active && e.d.mic_highpass_hz == 2000);
    jr_media407_mic_stop(&e.d);
    assert(jr_media407_mic_start(&e.d, 8000, 1, 50) == 1);
    assert(e.f.mic_config_calls == 3 && e.d.mic_config_errors == 2);
    assert(e.d.mic_cfg.highpass_hz == 120 &&
           e.d.mic_highpass_active && e.d.mic_highpass_hz == 120);
    bad = cfg;
    bad.highpass_hz = 2000;
    assert(jr_media407_configure_mic(&e.d, &bad) == 0);
    assert(e.d.mic_config_errors == 3 && e.d.mic_cfg.highpass_hz == 120 &&
           e.d.mic_highpass_hz == 120 && e.d.mic_highpass_active);
    highpass_mic_config(&cfg, 200);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(e.d.mic_cfg.highpass_hz == 200 && e.d.mic_highpass_hz == 200 &&
           e.d.mic_highpass_active);
    jr_media407_mic_stop(&e.d);

    /* DC offset removal and filter clipping counter. */
    highpass_mic_config(&cfg, 120);
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 1, 100) == 1);
    assert(e.d.mic_highpass_active && e.d.mic_highpass_hz == 120 &&
           e.d.mic_highpass_alpha_q14 == 16133u);
    for (unsigned i = 0; i < 8; i++) {
        assert(e.d.mic_hp_x1[i] == 0 && e.d.mic_hp_y1[i] == 0);
    }
    fill_mic_constant(&e.f, 1, 5000, 256);
    assert(jr_media407_mic_read(&e.d, out, 256, &got, &ts) == 1);
    assert(got == 256 && ts == 100);
    assert(out[0] > 4000 && out[0] < 5000);
    for (unsigned block = 0; block < 3; block++) {
        fill_mic_constant(&e.f, 1, 5000, 256);
        assert(jr_media407_mic_read(&e.d, out, 256, &got, &ts) == 1);
        assert(got == 256 && ts == 100 + (block + 1) * 256);
    }
    assert(out[255] >= -20 && out[255] <= 20);
    assert(e.d.mic_filtered_frames == 1024 &&
           e.d.mic_filter_clipped_frames == 0 &&
           e.d.mic_saturated_frames == 0 && e.d.mic_limited_frames == 0);
    assert(e.d.mic_ts == 1124);

    jr_media407_mic_stop(&e.d);
    assert(!e.d.mic_highpass_active && e.d.mic_highpass_hz == 0 &&
           e.d.mic_highpass_alpha_q14 == 0);
    for (unsigned i = 0; i < 8; i++) {
        assert(e.d.mic_hp_x1[i] == 0 && e.d.mic_hp_y1[i] == 0);
    }
    assert(e.d.mic_filtered_frames == 1024);
    assert(jr_media407_mic_start(&e.d, 48000, 1, 200) == 1);
    assert(e.d.mic_highpass_active && e.d.mic_highpass_hz == 120);
    assert(e.d.mic_filtered_frames == 1024);
    for (unsigned i = 0; i < 8; i++) {
        assert(e.d.mic_hp_x1[i] == 0 && e.d.mic_hp_y1[i] == 0);
    }
    fill_mic_constant(&e.f, 1, 5000, 1);
    assert(jr_media407_mic_read(&e.d, out, 1, &got, &ts) == 1);
    assert(got == 1 && ts == 200 && out[0] > 4000 && out[0] < 5000);
    jr_media407_mic_stop(&e.d);

    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 1, 300) == 1);
    fill_mic_constant(&e.f, 1, 32767, 8);
    assert(jr_media407_mic_read(&e.d, out, 8, &got, &ts) == 1);
    assert(e.d.mic_filter_clipped_frames == 0);
    fill_mic_constant(&e.f, 1, (int16_t)-32768, 1);
    assert(jr_media407_mic_read(&e.d, out, 1, &got, &ts) == 1);
    assert(got == 1 && out[0] == -32767);
    assert(e.d.mic_filter_clipped_frames == 1 &&
           e.d.mic_filtered_frames == 9 &&
           e.d.mic_limited_frames == 1);
    jr_media407_mic_stop(&e.d);

    /* 50 Hz hum attenuation and normal voice pass. */
    highpass_mic_config(&cfg, 200);
    cfg.gate_threshold = 0;
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 1, 500) == 1);
    uint32_t phase = 0;
    int32_t hum_max = 0;
    for (unsigned block = 0; block < 8; block++) {
        fill_mic_sine(&e.f, 1, 4473924u, &phase, 512);
        assert(jr_media407_mic_read(&e.d, out, 512, &got, &ts) == 1);
        assert(got == 512);
        if (block == 7) {
            for (unsigned i = 0; i < 512; i++) {
                int32_t m = out[i] < 0 ? -out[i] : out[i];
                if (m > hum_max) hum_max = m;
            }
        }
    }
    assert(hum_max < 5000);
    jr_media407_mic_stop(&e.d);

    phase = 0;
    int32_t voice_max = 0;
    assert(jr_media407_mic_start(&e.d, 48000, 1, 900) == 1);
    for (unsigned block = 0; block < 4; block++) {
        fill_mic_sine(&e.f, 1, 89478485u, &phase, 512);
        assert(jr_media407_mic_read(&e.d, out, 512, &got, &ts) == 1);
        assert(got == 512);
        if (block == 3) {
            for (unsigned i = 0; i < 512; i++) {
                int32_t m = out[i] < 0 ? -out[i] : out[i];
                if (m > voice_max) voice_max = m;
            }
        }
    }
    assert(voice_max > 8000 && hum_max * 2 < voice_max);
    jr_media407_mic_stop(&e.d);

    /* Byte order and RTP timestamp preserved with filter active. */
    highpass_mic_config(&cfg, 120);
    fill_ops(&e, 1, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_configure_mic(&e.d, &cfg) == 1);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 700) == 1);
    assert(e.f.mic_be == 1 && e.d.mic_highpass_active);
    const unsigned char be_wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(e.f.mic_data, be_wire, sizeof be_wire);
    e.f.mic_data_bytes = sizeof be_wire;
    e.f.mic_give_frames = 1;
    assert(jr_media407_mic_read(&e.d, out, 1, &got, &ts) == 1);
    assert(got == 1 && ts == 700 && e.d.mic_ts == 701);
    assert(out[0] == 4588 && out[1] == -21225);
    unsigned filtered = e.d.mic_filtered_frames;
    jr_media407_mic_stop(&e.d);
    assert(!e.d.mic_open && !e.d.mic_processing &&
           !e.d.mic_highpass_active && e.d.mic_highpass_hz == 0 &&
           e.d.mic_highpass_alpha_q14 == 0);
    for (unsigned i = 0; i < 8; i++) {
        assert(e.d.mic_hp_x1[i] == 0 && e.d.mic_hp_y1[i] == 0);
    }
    assert(e.d.mic_filtered_frames == filtered &&
           e.d.mic_filter_clipped_frames == 0);
    assert(jr_media407_mic_start(&e.d, 48000, 2, 700) == 1);
    assert(e.d.mic_filtered_frames == filtered);
    for (unsigned i = 0; i < 8; i++) {
        assert(e.d.mic_hp_x1[i] == 0 && e.d.mic_hp_y1[i] == 0);
    }
    memcpy(e.f.mic_data, be_wire, sizeof be_wire);
    e.f.mic_data_bytes = sizeof be_wire;
    e.f.mic_give_frames = 1;
    assert(jr_media407_mic_read(&e.d, out, 1, &got, &ts) == 1);
    assert(got == 1 && ts == 700 && out[0] == 4588 && out[1] == -21225);
    jr_media407_mic_stop(&e.d);
}

static void test_pop_suppression(void)
{
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    jr_media407_mute_output(NULL);
    jr_media407_mute_output(&e.d);
    assert(jr_media407_unmute_output(&e.d) == 0);
    assert(e.f.output_control_calls == 0);

    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.d.output_muted == 0 && e.d.current_gain == 800 &&
           e.d.unmutes == 1 && e.d.mutes == 0);
    assert(e.f.output_control_calls == 4 && e.f.output_muted == 0 &&
           e.f.output_gain == 800 && e.f.log_count == 4);
    for (unsigned i = 0; i < 4; i++) {
        assert(e.f.log_muted[i] == 0);
        assert(e.f.log_gain[i] == 200u * (i + 1));
    }

    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(jr_media407_write_pcm16(&e.d, pcm, 1, 1000) == 1);
    assert(e.f.sink_write_calls == 1 && e.f.sink_last_ts == 1000);
    jr_media407_stop_pcm(&e.d);
    assert(!e.d.pcm_open && e.f.sink_close_calls == 1);
    assert(e.f.muted_at_close == 1 && e.f.gain_at_close == 800);
    assert(e.f.output_muted == 1 && e.f.output_gain == 800);
    assert(e.f.output_control_calls == 8 && e.f.log_count == 8);
    assert(e.f.log_muted[4] == 0 && e.f.log_gain[4] == 600);
    assert(e.f.log_muted[5] == 0 && e.f.log_gain[5] == 400);
    assert(e.f.log_muted[6] == 0 && e.f.log_gain[6] == 200);
    assert(e.f.log_muted[7] == 1 && e.f.log_gain[7] == 800);
    assert(e.d.mutes == 1 && e.d.unmutes == 1 &&
           e.d.backend_errors == 0);
    assert(jr_media407_write_pcm16(&e.d, pcm, 1, 1001) == 0);
    assert(e.f.sink_write_calls == 1);

    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.f.sink_write_calls == 1);
    assert(e.d.unmutes == 2 && e.d.mutes == 1);
    assert(e.f.output_control_calls == 12 &&
           e.f.output_muted == 0 && e.f.output_gain == 800);
    assert(e.f.log_muted[11] == 0 && e.f.log_gain[11] == 800);
    assert(jr_media407_write_pcm16(&e.d, pcm, 1, 0) == 1);
    assert(e.f.sink_write_calls == 2 && e.f.sink_last_ts == 0);

    jr_media407_mute_output(&e.d);
    assert(e.d.pcm_open && e.d.output_muted &&
           e.d.current_gain == 800 && e.d.mutes == 2);
    assert(e.f.output_control_calls == 16 && e.f.output_muted == 1 &&
           e.f.output_gain == 800 && e.f.sink_close_calls == 1);
    jr_media407_mute_output(&e.d);
    assert(e.f.output_control_calls == 16 && e.d.mutes == 2);
    assert(jr_media407_unmute_output(&e.d) == 1);
    assert(!e.d.output_muted && e.d.unmutes == 3 &&
           e.f.output_control_calls == 20 && e.f.output_gain == 800);
    assert(jr_media407_unmute_output(&e.d) == 1);
    assert(e.f.output_control_calls == 20 && e.d.unmutes == 3);

    e.f.output_fail_remaining = 1;
    jr_media407_stop_pcm(&e.d);
    assert(!e.d.pcm_open && e.f.sink_close_calls == 2);
    assert(e.d.backend_errors == 1 && e.d.mutes == 3);
    assert(e.f.output_muted == 1 && e.f.output_gain == 800);
    assert(e.f.muted_at_close == 1 && e.f.gain_at_close == 800);

    e.f.output_fail_remaining = 1;
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 0);
    assert(!e.d.pcm_open && e.d.backend_errors == 2 && e.d.unmutes == 4);
    assert(e.f.sink_close_calls == 3 && e.f.output_muted == 1 &&
           e.f.output_gain == 800 && e.f.muted_at_close == 1);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.d.pcm_open && !e.d.output_muted && e.d.unmutes == 5);
}

static void test_default_format_config(void)
{
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(e.d.default_rate == 48000 && e.d.default_channels == 2);
    assert(jr_media407_configure(&e.d, 1, 7999, 2) == 0);
    assert(jr_media407_configure(&e.d, 1, 44100, 0) == 0);
    assert(e.d.pcm_big_endian == 0 && e.d.default_rate == 48000 &&
           e.d.default_channels == 2);
    assert(jr_media407_configure(&e.d, 1, 44100, 1) == 1);
    assert(e.d.pcm_big_endian == 1 && e.d.default_rate == 44100 &&
           e.d.default_channels == 1);
    assert(jr_media407_open_pcm16(&e.d, 0, 0) == 1);
    assert(e.f.sink_rate == 44100 && e.f.sink_channels == 1 &&
           e.f.sink_be == 1);
    const int16_t sample[1] = {(int16_t)0x1234};
    assert(jr_media407_write_pcm16(&e.d, sample, 1, 10) == 1);
    assert(e.f.sink_last_bytes == 2 &&
           !memcmp(e.f.sink_last, "\x12\x34", 2));
    jr_media407_stop_pcm(&e.d);
    assert(jr_media407_open_pcm16(&e.d, 48000, 0) == 0);
    assert(jr_media407_open_pcm16(&e.d, 0, 2) == 0);
    assert(jr_media407_configure(NULL, 0, 48000, 2) == 0);
}

static void test_output_configuration(void)
{
    fill_ops(&e, 0, 0);
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(jr_media407_set_output(NULL, 800, 0) == 0);
    assert(jr_media407_set_output(&e.d, 0, 0) == 0);
    assert(jr_media407_set_output(&e.d, 1001, 0) == 0);
    assert(jr_media407_set_output(&e.d, 800, 2) == 0);
    assert(e.d.initial_gain == 800 && !e.d.output_configured_muted);
    assert(jr_media407_set_output(&e.d, 350, 1) == 1);
    assert(e.d.initial_gain == 350 && e.d.output_configured_muted &&
           !e.d.pcm_open && e.f.output_control_calls == 0);

    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.d.pcm_open && e.d.output_muted && e.f.output_muted == 1 &&
           e.f.output_gain == 350 && e.d.current_gain == 350);
    assert(jr_media407_unmute_output(&e.d) == 0 && e.d.output_muted &&
           e.f.output_muted == 1);
    assert(jr_media407_set_output(&e.d, 500, 1) == 1);
    assert(e.f.output_muted == 1 && e.f.output_gain == 500 &&
           e.d.initial_gain == 500);
    assert(jr_media407_set_output(&e.d, 600, 0) == 1);
    assert(!e.d.output_muted && e.f.output_muted == 0 &&
           e.f.output_gain == 600 && e.d.current_gain == 600);
    assert(jr_media407_set_output(&e.d, 250, 0) == 1);
    assert(e.f.output_gain == 250 && e.d.current_gain == 250);
    assert(jr_media407_set_output(&e.d, 250, 1) == 1);
    assert(e.d.output_muted && e.f.output_muted == 1 &&
           e.f.output_gain == 250);
    jr_media407_stop_pcm(&e.d);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.d.output_muted && e.f.output_muted == 1 &&
           e.f.output_gain == 250);
    assert(jr_media407_set_output(&e.d, 250, 0) == 1);
    assert(!e.d.output_muted && e.f.output_muted == 0 &&
           e.f.output_gain == 250);
    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(jr_media407_write_pcm16(&e.d, pcm, 1, 10) == 1);
    jr_media407_stop_pcm(&e.d);
}

static void test_audio_stall_recovery(void)
{
    struct env v;
    fill_ops(&v, 0, 0);
    v.ops.audio_stall_ms = 100;
    assert(jr_media407_init(&v.d, &v.ops) < 0);
    v.ops.audio_recovery_limit = 33;
    assert(jr_media407_init(&v.d, &v.ops) < 0);
    v.ops.audio_recovery_limit = 0;
    assert(jr_media407_init(&v.d, &v.ops) < 0);
    fill_ops(&v, 0, 0);
    v.ops.audio_recovery_limit = 2;
    assert(jr_media407_init(&v.d, &v.ops) < 0);
    fill_ops(&v, 0, 0);
    v.ops.audio_stall_ms = 100;
    v.ops.audio_recovery_limit = 2;
    assert(jr_media407_init(&v.d, &v.ops) == 0);
    assert(!v.d.audio_stall_enabled);
    assert(jr_media407_open_pcm16(&v.d, 48000, 2) == 1);
    assert(jr_media407_audio_stall_update(&v.d) == 0);
    assert(v.f.output_reset_calls == 0);

    fill_ops(&e, 0, 0);
    e.ops.time_ms = stall_time;
    e.ops.audio_stall_ms = 100;
    e.ops.audio_recovery_limit = 2;
    e.f.now = 1000;
    assert(jr_media407_init(&e.d, &e.ops) == 0);
    assert(e.d.audio_stall_enabled);
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(e.d.audio_stall_watch && !e.d.audio_stalled &&
           e.d.audio_last_ms == 1000);
    assert(e.f.output_reset_calls == 0 &&
           e.f.output_control_calls == 4 && !e.f.output_muted);
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    e.f.now = 1099;
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    assert(e.f.output_reset_calls == 0 && e.f.output_control_calls == 4);
    e.f.now = 1100;
    assert(jr_media407_audio_stall_update(&e.d) == 1);
    assert(e.f.output_reset_calls == 1 && e.f.output_control_calls == 12);
    assert(e.d.audio_stalled && e.d.audio_stall_attempts == 1 &&
           e.d.audio_stalls == 1);
    assert(!e.d.output_muted && !e.f.output_muted &&
           e.f.output_gain == 800 && e.d.mutes == 1 && e.d.unmutes == 2);
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    e.f.now = 1200;
    assert(jr_media407_audio_stall_update(&e.d) == 1);
    assert(e.f.output_reset_calls == 2 &&
           e.d.audio_stall_attempts == 2);
    int controls = e.f.output_control_calls;
    int resets = e.f.output_reset_calls;
    e.f.now = 2000;
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    assert(e.f.output_control_calls == controls &&
           e.f.output_reset_calls == resets &&
           e.d.audio_stall_attempts == 2);

    const int16_t pcm[2] = {1, 2};
    e.f.now = 2100;
    assert(jr_media407_write_pcm16(&e.d, pcm, 1, 0) == 1);
    assert(!e.d.audio_stalled && e.d.audio_stall_attempts == 0 &&
           e.d.audio_recoveries == 1 && e.d.audio_last_ms == 2100);
    e.f.now = 2200;
    assert(jr_media407_audio_stall_update(&e.d) == 1);
    assert(e.d.audio_stalls == 2 && e.d.audio_stall_attempts == 1 &&
           e.f.output_reset_calls == resets + 1);

    e.f.now = 2250;
    assert(jr_media407_open_pcm16(&e.d, 48000, 2) == 1);
    assert(!e.d.audio_stalled && e.d.audio_stall_attempts == 0 &&
           e.d.audio_stall_watch && e.d.audio_last_ms == 2250);
    e.f.now = 2349;
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    e.f.now = 2350;
    assert(jr_media407_audio_stall_update(&e.d) == 1);
    assert(e.d.audio_stalls == 3 && e.d.audio_stall_attempts == 1);

    jr_media407_stop_pcm(&e.d);
    assert(!e.d.pcm_open && !e.d.audio_stalled &&
           e.d.audio_stall_attempts == 0 && !e.d.audio_stall_watch &&
           e.d.audio_last_ms == 0);
    controls = e.f.output_control_calls;
    resets = e.f.output_reset_calls;
    e.f.now = 5000;
    assert(jr_media407_audio_stall_update(&e.d) == 0);
    assert(e.f.output_control_calls == controls &&
           e.f.output_reset_calls == resets);
    assert(jr_media407_audio_stall_update(NULL) == -1);
}

int main(void)
{
    test_init();
    test_pcm_open_stop();
    test_endian_and_rtp();
    test_mic();
    test_mic_processing();
    test_mic_highpass();
    test_pop_suppression();
    test_default_format_config();
    test_output_configuration();
    test_audio_stall_recovery();
    puts("PASS media407: PCM16 endian conversion, RTP timing, microphone capture");
    return 0;
}
