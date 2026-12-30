#include "settings407.h"
#include "display407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void copy_data(struct jr_settings407_data *dst,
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

static int valid_flag(int value)
{
    return value == 0 || value == 1;
}

static int valid_touch(const struct jr_settings407_data *d)
{
    return d->touch_x_max > d->touch_x_min &&
        d->touch_y_max > d->touch_y_min && valid_flag(d->swap_xy) &&
        valid_flag(d->invert_x) && valid_flag(d->invert_y);
}

static int valid_audio(const struct jr_settings407_data *d)
{
    return valid_flag(d->pcm_big_endian) &&
        d->pcm_rate >= 8000 && d->pcm_rate <= 192000 &&
        d->pcm_channels >= 1 && d->pcm_channels <= 8;
}

static int valid_output(const struct jr_settings407_data *d)
{
    return d->output_gain >= 1 && d->output_gain <= 1000 &&
        valid_flag(d->output_muted);
}

static int valid_mic(const struct jr_settings407_data *d)
{
    return jr_media407_mic_config_valid(&d->mic);
}

static int valid_display(const struct jr_settings407_data *d)
{
    return jr_display407_idle_config_valid(d->backlight_normal,
                                           d->backlight_dim,
                                           d->idle_dim_ms, d->idle_off_ms) &&
        jr_display407_ambient_config_valid(d->ambient_min, d->ambient_max);
}

static void set_defaults(struct jr_settings407_data *d)
{
    d->touch_x_min = 0;
    d->touch_x_max = JR_SETTINGS407_DEFAULT_X_MAX;
    d->touch_y_min = 0;
    d->touch_y_max = JR_SETTINGS407_DEFAULT_Y_MAX;
    d->swap_xy = d->invert_x = d->invert_y = 0;
    d->pcm_big_endian = 0;
    d->pcm_rate = JR_SETTINGS407_DEFAULT_RATE;
    d->pcm_channels = JR_SETTINGS407_DEFAULT_CHANNELS;
    d->output_gain = JR_SETTINGS407_DEFAULT_OUTPUT_GAIN;
    d->output_muted = JR_SETTINGS407_DEFAULT_OUTPUT_MUTED;
    jr_media407_default_mic_config(&d->mic);
    d->backlight_normal = JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL;
    d->backlight_dim = JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM;
    d->idle_dim_ms = JR_SETTINGS407_DEFAULT_IDLE_DIM_MS;
    d->idle_off_ms = JR_SETTINGS407_DEFAULT_IDLE_OFF_MS;
    d->ambient_min = JR_SETTINGS407_DEFAULT_AMBIENT_MIN;
    d->ambient_max = JR_SETTINGS407_DEFAULT_AMBIENT_MAX;
}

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

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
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

static void encode_blob(const struct jr_settings407_data *d, uint8_t *blob)
{
    clear_bytes(blob, JR_SETTINGS407_BLOB_SIZE);
    blob[0] = 'J';
    blob[1] = 'S';
    blob[2] = '4';
    blob[3] = '7';
    blob[4] = JR_SETTINGS407_VERSION;
    blob[5] = (uint8_t)d->swap_xy;
    blob[6] = (uint8_t)d->invert_x;
    blob[7] = (uint8_t)d->invert_y;
    blob[8] = (uint8_t)d->pcm_big_endian;
    blob[9] = (uint8_t)d->output_muted;
    put_u16(blob + 10, d->touch_x_min);
    put_u16(blob + 12, d->touch_x_max);
    put_u16(blob + 14, d->touch_y_min);
    put_u16(blob + 16, d->touch_y_max);
    put_u32(blob + 18, d->pcm_rate);
    put_u32(blob + 22, d->pcm_channels);
    put_u16(blob + 26, (uint16_t)d->output_gain);
    put_u32(blob + 28, (uint32_t)d->mic.gate_threshold);
    put_u32(blob + 32, (uint32_t)d->mic.target_level);
    put_u32(blob + 36, (uint32_t)d->mic.limiter_threshold);
    put_u16(blob + 40, d->mic.agc_attack_ms);
    put_u16(blob + 42, d->mic.agc_release_ms);
    put_u16(blob + 44, d->mic.gate_attack_ms);
    put_u16(blob + 46, d->mic.gate_release_ms);
    put_u16(blob + 48, d->mic.min_gain_q8);
    put_u16(blob + 50, d->mic.max_gain_q8);
    put_u16(blob + 52, d->mic.highpass_hz);
    put_u16(blob + 54, (uint16_t)d->backlight_normal);
    put_u16(blob + 56, (uint16_t)d->backlight_dim);
    put_u32(blob + 58, d->idle_dim_ms);
    put_u32(blob + 62, d->idle_off_ms);
    put_u16(blob + 66, (uint16_t)d->ambient_min);
    put_u16(blob + 68, (uint16_t)d->ambient_max);
    uint32_t sum = crc32(blob, JR_SETTINGS407_BLOB_SIZE - 4);
    put_u32(blob + JR_SETTINGS407_BLOB_SIZE - 4, sum);
}

int jr_settings407_export(const struct jr_settings407 *s, uint8_t *blob,
                          size_t cap)
{
    if (!s || !s->active || !blob || cap < JR_SETTINGS407_BLOB_SIZE)
        return 0;
    if (!valid_touch(&s->data) || !valid_audio(&s->data) ||
        !valid_output(&s->data) || !valid_mic(&s->data) ||
        !valid_display(&s->data)) return 0;
    encode_blob(&s->data, blob);
    return JR_SETTINGS407_BLOB_SIZE;
}

int jr_settings407_parse(const uint8_t *blob, size_t length,
                         struct jr_settings407_data *out, int *error)
{
    if (error) *error = JR_SETTINGS407_ERR_NONE;
    if (!blob || !out) {
        if (error) *error = JR_SETTINGS407_ERR_LENGTH;
        return 0;
    }
    size_t size = 0;
    if (length == JR_SETTINGS407_LEGACY_BLOB_SIZE) size = length;
    else if (length == JR_SETTINGS407_V3_BLOB_SIZE) size = length;
    else if (length == JR_SETTINGS407_BLOB_SIZE) size = length;
    else {
        if (error) *error = JR_SETTINGS407_ERR_LENGTH;
        return 0;
    }
    if (blob[0] != 'J' || blob[1] != 'S' || blob[2] != '4' ||
        blob[3] != '7') {
        if (error) *error = JR_SETTINGS407_ERR_MAGIC;
        return 0;
    }
    if (size == JR_SETTINGS407_LEGACY_BLOB_SIZE) {
        if (blob[4] != 1 && blob[4] != 2) {
            if (error) *error = JR_SETTINGS407_ERR_VERSION;
            return 0;
        }
    } else if (size == JR_SETTINGS407_V3_BLOB_SIZE) {
        if (blob[4] != JR_SETTINGS407_V3_VERSION) {
            if (error) *error = JR_SETTINGS407_ERR_VERSION;
            return 0;
        }
    } else if (blob[4] != JR_SETTINGS407_VERSION) {
        if (error) *error = JR_SETTINGS407_ERR_VERSION;
        return 0;
    }
    if (get_u32(blob + size - 4) != crc32(blob, size - 4)) {
        if (error) *error = JR_SETTINGS407_ERR_CHECKSUM;
        return 0;
    }
    struct jr_settings407_data d;
    set_defaults(&d);
    d.touch_x_min = get_u16(blob + 10);
    d.touch_x_max = get_u16(blob + 12);
    d.touch_y_min = get_u16(blob + 14);
    d.touch_y_max = get_u16(blob + 16);
    d.swap_xy = blob[5];
    d.invert_x = blob[6];
    d.invert_y = blob[7];
    d.pcm_big_endian = blob[8];
    d.pcm_rate = get_u32(blob + 18);
    d.pcm_channels = get_u32(blob + 22);
    if (blob[4] != 1) {
        d.output_gain = get_u16(blob + 26);
        d.output_muted = blob[9];
    }
    if (size == JR_SETTINGS407_V3_BLOB_SIZE ||
        size == JR_SETTINGS407_BLOB_SIZE) {
        d.mic.gate_threshold = (int32_t)get_u32(blob + 28);
        d.mic.target_level = (int32_t)get_u32(blob + 32);
        d.mic.limiter_threshold = (int32_t)get_u32(blob + 36);
        d.mic.agc_attack_ms = get_u16(blob + 40);
        d.mic.agc_release_ms = get_u16(blob + 42);
        d.mic.gate_attack_ms = get_u16(blob + 44);
        d.mic.gate_release_ms = get_u16(blob + 46);
        d.mic.min_gain_q8 = get_u16(blob + 48);
        d.mic.max_gain_q8 = get_u16(blob + 50);
        d.mic.highpass_hz = get_u16(blob + 52);
    }
    if (size == JR_SETTINGS407_BLOB_SIZE) {
        d.backlight_normal = get_u16(blob + 54);
        d.backlight_dim = get_u16(blob + 56);
        d.idle_dim_ms = get_u32(blob + 58);
        d.idle_off_ms = get_u32(blob + 62);
        d.ambient_min = get_u16(blob + 66);
        d.ambient_max = get_u16(blob + 68);
    }
    if (!valid_touch(&d) || !valid_audio(&d) || !valid_output(&d) ||
        !valid_mic(&d) || !valid_display(&d)) {
        if (error) *error = JR_SETTINGS407_ERR_RANGE;
        return 0;
    }
    copy_data(out, &d);
    return 1;
}

static void load(struct jr_settings407 *s)
{
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length = 0;
    clear_bytes(blob, sizeof blob);
    set_defaults(&s->data);
    s->loaded_valid = 0;
    if (!s->ops->read(s->ops->ctx, blob, sizeof blob, &length)) {
        s->load_errors++;
        return;
    }
    if (length == 0) return;
    struct jr_settings407_data d;
    int error = JR_SETTINGS407_ERR_NONE;
    if (!jr_settings407_parse(blob, length, &d, &error)) {
        if (error == JR_SETTINGS407_ERR_RANGE) s->rejected++;
        else s->corrupt++;
        return;
    }
    copy_data(&s->data, &d);
    s->loaded_valid = 1;
}

int jr_settings407_init(struct jr_settings407 *s,
                        const struct jr_settings407_ops *ops)
{
    if (!s || !ops || !ops->read || !ops->write) return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->active = 1;
    load(s);
    return 0;
}

const struct jr_settings407_data *jr_settings407_data(
    const struct jr_settings407 *s)
{
    return s && s->active ? &s->data : NULL;
}

int jr_settings407_save(struct jr_settings407 *s)
{
    if (!s || !s->active || !s->ops || !s->ops->write) return 0;
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    encode_blob(&s->data, blob);
    if (!s->ops->write(s->ops->ctx, blob, sizeof blob)) {
        s->write_errors++;
        return 0;
    }
    s->writes++;
    return 1;
}

int jr_settings407_defaults(struct jr_settings407_data *out)
{
    if (!out) return 0;
    clear_bytes(out, sizeof *out);
    set_defaults(out);
    return 1;
}

int jr_settings407_set_touch(struct jr_settings407 *s, uint16_t x_min,
                             uint16_t x_max, uint16_t y_min, uint16_t y_max,
                             int swap_xy, int invert_x, int invert_y)
{
    if (!s || !s->active) return 0;
    struct jr_settings407_data next;
    copy_data(&next, &s->data);
    next.touch_x_min = x_min;
    next.touch_x_max = x_max;
    next.touch_y_min = y_min;
    next.touch_y_max = y_max;
    next.swap_xy = swap_xy;
    next.invert_x = invert_x;
    next.invert_y = invert_y;
    if (!valid_touch(&next)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, &next);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}

int jr_settings407_set_audio(struct jr_settings407 *s, int big_endian,
                             unsigned rate, unsigned channels)
{
    if (!s || !s->active) return 0;
    struct jr_settings407_data next;
    copy_data(&next, &s->data);
    next.pcm_big_endian = big_endian;
    next.pcm_rate = rate;
    next.pcm_channels = channels;
    if (!valid_audio(&next)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, &next);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}

int jr_settings407_set_output(struct jr_settings407 *s, unsigned gain,
                              int muted)
{
    if (!s || !s->active) return 0;
    struct jr_settings407_data next;
    copy_data(&next, &s->data);
    next.output_gain = gain;
    next.output_muted = muted;
    if (!valid_output(&next)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, &next);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}

int jr_settings407_set_mic(struct jr_settings407 *s,
                           const struct jr_media407_mic_config *mic)
{
    if (!s || !s->active || !mic) return 0;
    struct jr_settings407_data next;
    copy_data(&next, &s->data);
    next.mic = *mic;
    if (!valid_mic(&next)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, &next);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}

int jr_settings407_set_display(struct jr_settings407 *s, unsigned normal,
                               unsigned dim, uint32_t idle_dim_ms,
                               uint32_t idle_off_ms, unsigned ambient_min,
                               unsigned ambient_max)
{
    if (!s || !s->active) return 0;
    struct jr_settings407_data next;
    copy_data(&next, &s->data);
    next.backlight_normal = normal;
    next.backlight_dim = dim;
    next.idle_dim_ms = idle_dim_ms;
    next.idle_off_ms = idle_off_ms;
    next.ambient_min = ambient_min;
    next.ambient_max = ambient_max;
    if (!valid_display(&next)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, &next);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}

int jr_settings407_import(struct jr_settings407 *s,
                          const struct jr_settings407_data *in)
{
    if (!s || !s->active || !in) return 0;
    if (!valid_touch(in) || !valid_audio(in) || !valid_output(in) ||
        !valid_mic(in) || !valid_display(in)) {
        s->rejected++;
        return 0;
    }
    struct jr_settings407_data old;
    copy_data(&old, &s->data);
    copy_data(&s->data, in);
    if (!jr_settings407_save(s)) {
        copy_data(&s->data, &old);
        return 0;
    }
    return 1;
}
