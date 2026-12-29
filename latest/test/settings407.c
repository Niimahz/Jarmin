#include "../usb/settings407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct storage {
    uint8_t data[64];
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

static void fix_crc(uint8_t *blob)
{
    put_u32(blob + JR_SETTINGS407_BLOB_SIZE - 4,
            crc32(blob, JR_SETTINGS407_BLOB_SIZE - 4));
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
    assert(settings.rejected == 13 && settings.writes == 0 &&
           settings.write_errors == 0);
    assert(!memcmp(&before, &settings.data, sizeof before));
    assert(store.write_calls == 0 && !store.present);
    assert(jr_settings407_set_touch(NULL, 0, 1, 0, 1, 0, 0, 0) == 0);
    assert(jr_settings407_set_audio(NULL, 0, 48000, 2) == 0);
    assert(jr_settings407_set_output(NULL, 800, 0) == 0);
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

static void test_corrupt_and_invalid_blob(void)
{
    reset_env();
    assert(jr_settings407_init(&settings, &ops) == 0);
    assert(jr_settings407_set_touch(&settings, 100, 3000, 200, 4000,
                                    1, 1, 0) == 1);
    assert(jr_settings407_set_audio(&settings, 1, 44100, 1) == 1);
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

    /* Older version-1 blobs migrate with safe output defaults. */
    store.data[4] = 1;
    store.data[9] = 0;
    store.data[26] = 0;
    store.data[27] = 0;
    fix_crc(store.data);
    memset(&bad_check, 0, sizeof bad_check);
    assert(jr_settings407_init(&bad_check, &ops) == 0);
    assert(bad_check.loaded_valid && bad_check.corrupt == 0 &&
           bad_check.rejected == 0);
    const struct jr_settings407_data *mig = jr_settings407_data(&bad_check);
    assert(mig && mig->touch_x_min == 100 && mig->touch_x_max == 3000 &&
           mig->pcm_big_endian == 1 && mig->pcm_rate == 44100 &&
           mig->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           mig->output_muted == JR_SETTINGS407_DEFAULT_OUTPUT_MUTED);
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
    store.length = sizeof valid;
    store.present = 1;
}

int main(void)
{
    test_init_and_defaults();
    test_invalid_changes();
    test_write_readback();
    test_corrupt_and_invalid_blob();
    puts("PASS settings407: versioned CRC32 blob, validation, safe defaults "
         "and persistent readback");
    return 0;
}
