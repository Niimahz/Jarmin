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
    unsigned char mic_data[64];
    size_t mic_data_bytes;
    size_t mic_give_frames;
    int mic_override;
    size_t mic_got_frames;
    int output_control_calls, output_fail_remaining;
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

int main(void)
{
    test_init();
    test_pcm_open_stop();
    test_endian_and_rtp();
    test_mic();
    test_pop_suppression();
    test_default_format_config();
    puts("PASS media407: PCM16 endian conversion, RTP timing, microphone capture");
    return 0;
}
