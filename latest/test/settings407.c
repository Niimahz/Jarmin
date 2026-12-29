#include "../usb/settings407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct storage {
    uint8_t data[JR_SETTINGS407_BLOB_SIZE];
    size_t length;
    int present, read_fail, write_fail;
    int read_calls, write_calls;
};

static struct storage store;
static struct jr_settings407 settings;
static struct jr_settings407_ops ops;

static uint32_t crc32(const uint8_t *p, size_t n)
{
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++) {
            uint32_t mask = 0u - (c & 1u);
            c = (c >> 1) ^ (0xedb88320u & mask);
        }
    }
    return c ^ 0xffffffffu;
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
    p[2] = (uint8_t)((v >> 16) & 0xff);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void fix_crc_len(uint8_t *blob, size_t length)
{
    put_u32(blob + length - 4, crc32(blob, length - 4));
}

static void fix_crc(uint8_t *blob)
{
    fix_crc_len(blob, JR_SETTINGS407_BLOB_SIZE);
}

static void build_legacy_blob(uint8_t *blob, uint8_t version,
                              int include_output)
{
    memset(blob, 0, JR_SETTINGS407_LEGACY_BLOB_SIZE);
    blob[0] = 'J';
    blob[1] = 'S';
    blob[2] = '4';
    blob[3] = '7';
    blob[4] = version;
    blob[8] = 1;
    put_u16(blob + 10, 100);
    put_u16(blob + 12, 3000);
    put_u16(blob + 14, 200);
    put_u16(blob + 16, 4000);
    put_u32(blob + 18, 44100);
    put_u32(blob + 22, 1);
    if (version >= 2 && include_output) {
        blob[9] = 1;
        put_u16(blob + 26, 350);
    }
    fix_crc_len(blob, JR_SETTINGS407_LEGACY_BLOB_SIZE);
}

static int storage_read(void *ctx, uint8_t *buf, size_t cap, size_t *length)
{
    struct storage *s = ctx;
    assert(ctx == &store && buf && cap >= JR_SETTINGS407_BLOB_SIZE &&
           length);
    s->read_calls++;
    if (s->read_fail) return 0;
    if (!s->present) {
        *length = 0;
        return 1;
    }
    size_t copy = s->length < cap ? s->length : cap;
    memcpy(buf, s->data, copy);
    *length = s->length;
    return 1;
}

static int storage_write(void *ctx, const uint8_t *buf, size_t length)
{
    struct storage *s = ctx;
    assert(ctx == &store && buf && length == JR_SETTINGS407_BLOB_SIZE);
    s->write_calls++;
    if (s->write_fail) return 0;
    memcpy(s->data, buf, length);
    s->length = length;
    s->present = 1;
    return 1;
}

static void reset_env(void)
{
    memset(&store, 0, sizeof store);
    memset(&settings, 0, sizeof settings);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &store;
    ops.read = storage_read;
    ops.write = storage_write;
}

static void set_custom_mic(struct jr_media407_mic_config *m)
{
    m->gate_threshold = 150;
    m->target_level = 5000;
    m->limiter_threshold = 22000;
    m->agc_attack_ms = 8;
    m->agc_release_ms = 180;
    m->gate_attack_ms = 12;
    m->gate_release_ms = 120;
    m->min_gain_q8 = 192;
    m->max_gain_q8 = 1536;
    m->highpass_hz = 180;
}

static void default_mic(const struct jr_media407_mic_config *m)
{
    struct jr_media407_mic_config def;
    jr_media407_default_mic_config(&def);
    assert(m->gate_threshold == def.gate_threshold &&
           m->target_level == def.target_level &&
           m->limiter_threshold == def.limiter_threshold &&
           m->agc_attack_ms == def.agc_attack_ms &&
           m->agc_release_ms == def.agc_release_ms &&
           m->gate_attack_ms == def.gate_attack_ms &&
           m->gate_release_ms == def.gate_release_ms &&
           m->min_gain_q8 == def.min_gain_q8 &&
           m->max_gain_q8 == def.max_gain_q8 &&
           m->highpass_hz == def.highpass_hz);
}

static void default_display(const struct jr_settings407_data *d)
{
    assert(d->backlight_normal ==
           JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           d->backlight_dim == JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           d->idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           d->idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           d->ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           d->ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
}

static void build_v3_blob(uint8_t *blob)
{
    memset(blob, 0, JR_SETTINGS407_V3_BLOB_SIZE);
    blob[0] = 'J';
    blob[1] = 'S';
    blob[2] = '4';
    blob[3] = '7';
    blob[4] = JR_SETTINGS407_V3_VERSION;
    blob[5] = 1;
    blob[7] = 1;
    blob[8] = 1;
    blob[9] = 1;
    put_u16(blob + 10, 50);
    put_u16(blob + 12, 3500);
    put_u16(blob + 14, 100);
    put_u16(blob + 16, 4500);
    put_u32(blob + 18, 44100);
    put_u32(blob + 22, 1);
    put_u16(blob + 26, 450);
    put_u32(blob + 28, 150);
    put_u32(blob + 32, 5000);
    put_u32(blob + 36, 22000);
    put_u16(blob + 40, 8);
    put_u16(blob + 42, 180);
    put_u16(blob + 44, 12);
    put_u16(blob + 46, 120);
    put_u16(blob + 48, 192);
    put_u16(blob + 50, 1536);
    put_u16(blob + 52, 180);
    fix_crc_len(blob, JR_SETTINGS407_V3_BLOB_SIZE);
}

static void set_custom_display(void)
{
    assert(jr_settings407_set_display(&settings, 900, 150, 2000, 4000,
                                      100, 800) == 1);
}

static void default_data(const struct jr_settings407_data *d)
{
    assert(d->touch_x_min == 0 &&
           d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->touch_y_min == 0 &&
           d->touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX);
    assert(d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0);
    assert(d->pcm_big_endian == 0 &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->pcm_channels == JR_SETTINGS407_DEFAULT_CHANNELS);
    assert(d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           d->output_muted == JR_SETTINGS407_DEFAULT_OUTPUT_MUTED);
    default_mic(&d->mic);
    default_display(d);
}

static void test_init_and_defaults(void)
{
    reset_env();
    assert(jr_settings407_init(NULL, &ops) < 0);
    assert(jr_settings407_init(&settings, NULL) < 0);
    struct jr_settings407_ops bad = ops;
    bad.read = NULL;
    assert(jr_settings407_init(&settings, &bad) < 0);
    bad = ops;
    bad.write = NULL;
    assert(jr_settings407_init(&settings, &bad) < 0);
    assert(jr_settings407_data(NULL) == NULL);
    assert(jr_settings407_init(&settings, &ops) == 0);
    assert(settings.active && settings.ops == &ops &&
           !settings.loaded_valid);
    assert(settings.corrupt == 0 && settings.rejected == 0 &&
           settings.load_errors == 0 && settings.write_errors == 0 &&
           settings.writes == 0);
    const struct jr_settings407_data *d = jr_settings407_data(&settings);
    assert(d && d == &settings.data);
    default_data(d);
    assert(store.write_calls == 0);
}

static void test_invalid_changes(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    struct jr_settings407_data before;
    memcpy(&before, &settings.data, sizeof before);
    assert(jr_settings407_set_touch(&settings, 100, 100, 0, 2000,
                                    0, 0, 0) == 0);
    assert(jr_settings407_set_touch(&settings, 0, 1000, 2000, 1000,
                                    0, 0, 0) == 0);
    assert(jr_settings407_set_touch(&settings, 0, 1000, 0, 2000,
                                    2, 0, 0) == 0);
    assert(jr_settings407_set_touch(&settings, 0, 1000, 0, 2000,
                                    0, -1, 0) == 0);
    assert(jr_settings407_set_audio(&settings, 2, 48000, 2) == 0);
    assert(jr_settings407_set_audio(&settings, 0, 7999, 2) == 0);
    assert(jr_settings407_set_audio(&settings, 0, 192001, 2) == 0);
    assert(jr_settings407_set_audio(&settings, 0, 48000, 0) == 0);
    assert(jr_settings407_set_audio(&settings, 0, 48000, 9) == 0);
    assert(jr_settings407_set_output(&settings, 0, 0) == 0);
    assert(jr_settings407_set_output(&settings, 1001, 0) == 0);
    assert(jr_settings407_set_output(&settings, 800, 2) == 0);
    assert(jr_settings407_set_output(&settings, 800, -1) == 0);
    struct jr_media407_mic_config mic;
    set_custom_mic(&mic);
    mic.highpass_hz = 10;
    assert(jr_settings407_set_mic(&settings, &mic) == 0);
    mic.highpass_hz = 2001;
    assert(jr_settings407_set_mic(&settings, &mic) == 0);
    set_custom_mic(&mic);
    mic.gate_threshold = -1;
    assert(jr_settings407_set_mic(&settings, &mic) == 0);
    set_custom_mic(&mic);
    mic.target_level = mic.limiter_threshold;
    assert(jr_settings407_set_mic(&settings, &mic) == 0);
    set_custom_mic(&mic);
    mic.min_gain_q8 = 8;
    assert(jr_settings407_set_mic(&settings, &mic) == 0);
    assert(jr_settings407_set_display(&settings, 0, 100, 1000, 2000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1001, 100, 1000, 2000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 0, 1000, 2000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 1000, 1000, 2000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 100, 0, 2000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 100, 1000, 1000,
                                      100, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 100, 1000, 2000,
                                      0, 500) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 100, 1000, 2000,
                                      100, 1001) == 0);
    assert(jr_settings407_set_display(&settings, 1000, 100, 1000, 2000,
                                      500, 400) == 0);
    assert(settings.rejected == 27 && settings.writes == 0 &&
           settings.write_errors == 0);
    assert(!memcmp(&before, &settings.data, sizeof before));
    assert(store.write_calls == 0 && !store.present);
    assert(jr_settings407_set_touch(NULL, 0, 1, 0, 1, 0, 0, 0) == 0);
    assert(jr_settings407_set_audio(NULL, 0, 48000, 2) == 0);
    assert(jr_settings407_set_output(NULL, 800, 0) == 0);
    set_custom_mic(&mic);
    assert(jr_settings407_set_mic(NULL, &mic) == 0);
    assert(jr_settings407_set_display(NULL, 1000, 200, 1000, 2500,
                                      200, 900) == 0);
}

static void test_write_readback(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    assert(jr_settings407_set_touch(&settings, 100, 3000, 200, 4000,
                                    1, 1, 0) == 1);
    assert(settings.writes == 1 && store.write_calls == 1 &&
           store.present && store.length == JR_SETTINGS407_BLOB_SIZE);
    assert(store.data[0] == 'J' && store.data[1] == 'S' &&
           store.data[2] == '4' && store.data[3] == '7' &&
           store.data[4] == JR_SETTINGS407_VERSION);
    assert(get_u32(store.data + JR_SETTINGS407_BLOB_SIZE - 4) ==
           crc32(store.data, JR_SETTINGS407_BLOB_SIZE - 4));
    const struct jr_settings407_data *d = jr_settings407_data(&settings);
    assert(d->touch_x_min == 100 && d->touch_x_max == 3000 &&
           d->touch_y_min == 200 && d->touch_y_max == 4000 &&
           d->swap_xy == 1 && d->invert_x == 1 && d->invert_y == 0);
    assert(jr_settings407_set_audio(&settings, 1, 44100, 1) == 1);
    assert(settings.writes == 2 && d->pcm_big_endian == 1 &&
           d->pcm_rate == 44100 && d->pcm_channels == 1);
    assert(jr_settings407_set_output(&settings, 350, 1) == 1);
    assert(settings.writes == 3 && d->output_gain == 350 &&
           d->output_muted == 1);
    assert(store.data[9] == 1 && store.data[26] == (350 & 0xff) &&
           store.data[27] == ((350 >> 8) & 0xff));
    struct jr_media407_mic_config mic;
    set_custom_mic(&mic);
    assert(jr_settings407_set_mic(&settings, &mic) == 1);
    assert(settings.writes == 4 && d->mic.gate_threshold == 150 &&
           d->mic.target_level == 5000 && d->mic.limiter_threshold == 22000 &&
           d->mic.agc_attack_ms == 8 && d->mic.agc_release_ms == 180 &&
           d->mic.gate_attack_ms == 12 && d->mic.gate_release_ms == 120 &&
           d->mic.min_gain_q8 == 192 && d->mic.max_gain_q8 == 1536 &&
           d->mic.highpass_hz == 180);

    uint8_t saved[JR_SETTINGS407_BLOB_SIZE];
    memcpy(saved, store.data, sizeof saved);
    struct jr_settings407 second;
    memset(&second, 0, sizeof second);
    assert(jr_settings407_init(&second, &ops) == 0);
    assert(second.loaded_valid && second.corrupt == 0 &&
           second.rejected == 0 && second.load_errors == 0);
    const struct jr_settings407_data *d2 = jr_settings407_data(&second);
    assert(d2->touch_x_min == 100 && d2->touch_x_max == 3000 &&
           d2->touch_y_min == 200 && d2->touch_y_max == 4000 &&
           d2->swap_xy == 1 && d2->invert_x == 1 && d2->invert_y == 0);
    assert(d2->pcm_big_endian == 1 && d2->pcm_rate == 44100 &&
           d2->pcm_channels == 1);
    assert(d2->output_gain == 350 && d2->output_muted == 1);
    assert(d2->mic.gate_threshold == 150 && d2->mic.target_level == 5000 &&
           d2->mic.limiter_threshold == 22000 &&
           d2->mic.agc_attack_ms == 8 && d2->mic.agc_release_ms == 180 &&
           d2->mic.gate_attack_ms == 12 && d2->mic.gate_release_ms == 120 &&
           d2->mic.min_gain_q8 == 192 && d2->mic.max_gain_q8 == 1536 &&
           d2->mic.highpass_hz == 180);

    store.write_fail = 1;
    struct jr_settings407_data before;
    memcpy(&before, &second.data, sizeof before);
    assert(jr_settings407_set_audio(&second, 0, 48000, 2) == 0);
    assert(second.write_errors == 1 && second.writes == 0 &&
           !memcmp(&before, &second.data, sizeof before));
    store.write_fail = 0;
    assert(jr_settings407_set_audio(&second, 0, 48000, 2) == 1);
    assert(second.writes == 1 && second.write_errors == 1);
    memcpy(store.data, saved, sizeof saved);
    store.length = sizeof saved;
}

static void expect_corrupt(void)
{
    struct jr_settings407 s;
    memset(&s, 0, sizeof s);
    assert(jr_settings407_init(&s, &ops) == 0);
    assert(!s.loaded_valid);
    default_data(jr_settings407_data(&s));
}

static void test_mic_config_persistence(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    struct jr_media407_mic_config mic;
    set_custom_mic(&mic);
    assert(jr_settings407_set_mic(&settings, &mic) == 1);
    assert(settings.writes == 1 && store.present &&
           store.length == JR_SETTINGS407_BLOB_SIZE);
    const struct jr_settings407_data *d = jr_settings407_data(&settings);
    assert(d->mic.gate_threshold == 150 && d->mic.highpass_hz == 180);

    struct jr_settings407 second;
    memset(&second, 0, sizeof second);
    assert(jr_settings407_init(&second, &ops) == 0);
    assert(second.loaded_valid && second.corrupt == 0 &&
           second.rejected == 0);
    const struct jr_settings407_data *d2 = jr_settings407_data(&second);
    assert(d2->mic.gate_threshold == 150 && d2->mic.target_level == 5000 &&
           d2->mic.limiter_threshold == 22000 &&
           d2->mic.agc_attack_ms == 8 && d2->mic.agc_release_ms == 180 &&
           d2->mic.gate_attack_ms == 12 && d2->mic.gate_release_ms == 120 &&
           d2->mic.min_gain_q8 == 192 && d2->mic.max_gain_q8 == 1536 &&
           d2->mic.highpass_hz == 180);

    struct jr_settings407_data before;
    memcpy(&before, &second.data, sizeof before);
    struct jr_media407_mic_config bad = mic;
    bad.highpass_hz = 10;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    bad = mic;
    bad.highpass_hz = 2001;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    bad = mic;
    bad.target_level = 0;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    bad = mic;
    bad.min_gain_q8 = 32;
    bad.max_gain_q8 = 16;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    bad = mic;
    bad.agc_attack_ms = 0;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    assert(second.rejected == 5 && second.writes == 0 &&
           !memcmp(&before, &second.data, sizeof before));

    store.write_fail = 1;
    bad = mic;
    bad.highpass_hz = 300;
    assert(jr_settings407_set_mic(&second, &bad) == 0);
    assert(second.write_errors == 1 && second.writes == 0 &&
           !memcmp(&before, &second.data, sizeof before));
    store.write_fail = 0;
    assert(jr_settings407_set_mic(&second, &bad) == 1);
    assert(second.writes == 1 && second.write_errors == 1 &&
           d2->mic.highpass_hz == 300);
}

static void test_display_config_persistence(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    set_custom_display();
    assert(settings.writes == 1 && store.write_calls == 1 &&
           store.present && store.length == JR_SETTINGS407_BLOB_SIZE);
    assert(store.data[54] == (900 & 0xff) &&
           store.data[55] == ((900 >> 8) & 0xff));
    assert(store.data[56] == 150);
    assert(store.data[58] == (2000 & 0xff) &&
           store.data[59] == ((2000 >> 8) & 0xff));
    assert(store.data[62] == (4000 & 0xff) &&
           store.data[63] == ((4000 >> 8) & 0xff));
    assert(store.data[66] == 100 && store.data[68] == (800 & 0xff) &&
           store.data[69] == ((800 >> 8) & 0xff));
    const struct jr_settings407_data *d = jr_settings407_data(&settings);
    assert(d && d->backlight_normal == 900 && d->backlight_dim == 150 &&
           d->idle_dim_ms == 2000 && d->idle_off_ms == 4000 &&
           d->ambient_min == 100 && d->ambient_max == 800);

    struct jr_settings407 second;
    memset(&second, 0, sizeof second);
    assert(jr_settings407_init(&second, &ops) == 0);
    assert(second.loaded_valid && second.corrupt == 0 &&
           second.rejected == 0 && second.writes == 0);
    const struct jr_settings407_data *d2 = jr_settings407_data(&second);
    assert(d2 && d2->backlight_normal == 900 && d2->backlight_dim == 150 &&
           d2->idle_dim_ms == 2000 && d2->idle_off_ms == 4000 &&
           d2->ambient_min == 100 && d2->ambient_max == 800);

    struct jr_settings407_data before;
    memcpy(&before, &second.data, sizeof before);
    store.write_fail = 1;
    assert(jr_settings407_set_display(&second, 950, 150, 2200, 4200,
                                      120, 780) == 0);
    assert(second.write_errors == 1 && second.writes == 0 &&
           !memcmp(&before, &second.data, sizeof before));
    store.write_fail = 0;
    assert(jr_settings407_set_display(&second, 950, 150, 2200, 4200,
                                      120, 780) == 1);
    assert(second.write_errors == 1 && second.writes == 1 &&
           d2->backlight_normal == 950 && d2->idle_dim_ms == 2200 &&
           d2->idle_off_ms == 4200 && d2->ambient_min == 120 &&
           d2->ambient_max == 780);
}

static void test_corrupt_and_invalid_blob(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    assert(jr_settings407_set_touch(&settings, 100, 3000, 200, 4000,
                                    1, 1, 0) == 1);
    assert(jr_settings407_set_audio(&settings, 1, 44100, 1) == 1);
    struct jr_media407_mic_config mic;
    set_custom_mic(&mic);
    assert(jr_settings407_set_mic(&settings, &mic) == 1);
    assert(jr_settings407_set_display(&settings, 1000, 200, 1500, 3000,
                                      150, 850) == 1);
    uint8_t valid[JR_SETTINGS407_BLOB_SIZE];
    memcpy(valid, store.data, sizeof valid);

    store.data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    expect_corrupt();
    struct jr_settings407 bad_check;
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.corrupt == 1 && bad_check.rejected == 0);
    memcpy(store.data, valid, sizeof valid);

    store.data[4] = 99;
    fix_crc(store.data);
    expect_corrupt();
    memcpy(store.data, valid, sizeof valid);

    /* Older version-2 blobs migrate with default microphone/display fields. */
    build_legacy_blob(store.data, 2, 1);
    store.length = JR_SETTINGS407_LEGACY_BLOB_SIZE;
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.loaded_valid && bad_check.corrupt == 0 &&
           bad_check.rejected == 0);
    const struct jr_settings407_data *mig = jr_settings407_data(&bad_check);
    assert(mig && mig->touch_x_min == 100 && mig->touch_x_max == 3000 &&
           mig->pcm_big_endian == 1 && mig->pcm_rate == 44100 &&
           mig->output_gain == 350 && mig->output_muted == 1);
    default_mic(&mig->mic);
    default_display(mig);

    /* Older version-1 blobs migrate with safe output/microphone/display
     * defaults. */
    build_legacy_blob(store.data, 1, 0);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.loaded_valid && bad_check.corrupt == 0 &&
           bad_check.rejected == 0);
    mig = jr_settings407_data(&bad_check);
    assert(mig && mig->touch_x_min == 100 && mig->pcm_rate == 44100 &&
           mig->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           mig->output_muted == JR_SETTINGS407_DEFAULT_OUTPUT_MUTED);
    default_mic(&mig->mic);
    default_display(mig);

    /* Version-3 blobs keep their fields and migrate display defaults. */
    build_v3_blob(store.data);
    store.length = JR_SETTINGS407_V3_BLOB_SIZE;
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.loaded_valid && bad_check.corrupt == 0 &&
           bad_check.rejected == 0);
    mig = jr_settings407_data(&bad_check);
    assert(mig && mig->touch_x_min == 50 && mig->touch_x_max == 3500 &&
           mig->touch_y_min == 100 && mig->touch_y_max == 4500 &&
           mig->swap_xy == 1 && mig->invert_y == 1 &&
           mig->pcm_big_endian == 1 && mig->pcm_rate == 44100 &&
           mig->pcm_channels == 1 && mig->output_gain == 450 &&
           mig->output_muted == 1 && mig->mic.gate_threshold == 150 &&
           mig->mic.highpass_hz == 180);
    default_display(mig);
    store.length = JR_SETTINGS407_BLOB_SIZE;
    memcpy(store.data, valid, sizeof valid);

    store.data[0] = 'X';
    fix_crc(store.data);
    expect_corrupt();
    memcpy(store.data, valid, sizeof valid);

    store.length = 20;
    expect_corrupt();
    store.length = 40;
    expect_corrupt();
    store.length = JR_SETTINGS407_BLOB_SIZE;
    memcpy(store.data, valid, sizeof valid);

    store.read_fail = 1;
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(!bad_check.loaded_valid && bad_check.load_errors == 1 &&
           bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    store.read_fail = 0;

    store.data[12] = store.data[10];
    store.data[13] = store.data[11];
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(!bad_check.loaded_valid && bad_check.rejected == 1 &&
           bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    store.data[5] = 2;
    fix_crc(store.data);
    expect_corrupt();
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    memcpy(store.data, valid, sizeof valid);

    put_u32(store.data + 18, 7999);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    store.data[26] = 0;
    store.data[27] = 0;
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    store.data[26] = 0xe9;
    store.data[27] = 0x03;
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    store.data[9] = 2;
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u16(store.data + 52, 10);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u32(store.data + 32, 0);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u16(store.data + 54, 1001);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u16(store.data + 56, 1000);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u32(store.data + 62, 1500);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u16(store.data + 66, 0);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    put_u16(store.data + 66, 900);
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.rejected == 1 && bad_check.corrupt == 0);
    default_data(jr_settings407_data(&bad_check));
    memcpy(store.data, valid, sizeof valid);

    store.data[4] = 3;
    store.length = JR_SETTINGS407_LEGACY_BLOB_SIZE;
    fix_crc_len(store.data, JR_SETTINGS407_LEGACY_BLOB_SIZE);
    expect_corrupt();
    store.length = sizeof valid;
    memcpy(store.data, valid, sizeof valid);
    store.length = sizeof valid;
    store.present = 1;
}

int main(void)
{
    test_init_and_defaults();
    test_invalid_changes();
    test_write_readback();
    test_mic_config_persistence();
    test_display_config_persistence();
    test_corrupt_and_invalid_blob();
    puts("PASS settings407: versioned CRC32 blob, validation, safe defaults "
         "and persistent readback");
    return 0;
}
