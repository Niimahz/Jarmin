#ifndef JR_SETTINGS407_H
#define JR_SETTINGS407_H
#include <stddef.h>
#include <stdint.h>
#include "media407.h"

/* Persistent device settings with versioned blob and CRC32 checksum. Touch
 * calibration, default audio path settings, output gain/mute, microphone
 * filter/AGC configuration and LCD backlight/idle/ambient settings are loaded
 * through the storage callbacks at init; corrupt or out-of-range blobs are
 * rejected and safe defaults are used. Version 1 and 2 blobs are migrated with
 * output/microphone/display fields at their defaults, and version 3 blobs with
 * display fields at their defaults. Valid changes are written back with a
 * fresh checksum. */
enum { JR_SETTINGS407_VERSION = 4 };
enum { JR_SETTINGS407_V3_VERSION = 3 };
enum { JR_SETTINGS407_BLOB_SIZE = 80 };
enum { JR_SETTINGS407_V3_BLOB_SIZE = 64 };
enum { JR_SETTINGS407_LEGACY_BLOB_SIZE = 32 };
enum {
    JR_SETTINGS407_DEFAULT_X_MAX = 4095,
    JR_SETTINGS407_DEFAULT_Y_MAX = 4095,
    JR_SETTINGS407_DEFAULT_RATE = 48000,
    JR_SETTINGS407_DEFAULT_CHANNELS = 2,
    JR_SETTINGS407_DEFAULT_OUTPUT_GAIN = 800,
    JR_SETTINGS407_DEFAULT_OUTPUT_MUTED = 0,
    JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL = 1000,
    JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM = 200,
    JR_SETTINGS407_DEFAULT_IDLE_DIM_MS = 1000,
    JR_SETTINGS407_DEFAULT_IDLE_OFF_MS = 2500,
    JR_SETTINGS407_DEFAULT_AMBIENT_MIN = 200,
    JR_SETTINGS407_DEFAULT_AMBIENT_MAX = 900
};
enum jr_settings407_error {
    JR_SETTINGS407_ERR_NONE = 0,
    JR_SETTINGS407_ERR_LENGTH,
    JR_SETTINGS407_ERR_MAGIC,
    JR_SETTINGS407_ERR_VERSION,
    JR_SETTINGS407_ERR_CHECKSUM,
    JR_SETTINGS407_ERR_RANGE
};

struct jr_settings407_data {
    uint16_t touch_x_min, touch_x_max;
    uint16_t touch_y_min, touch_y_max;
    int swap_xy, invert_x, invert_y;
    int pcm_big_endian;
    unsigned pcm_rate, pcm_channels;
    unsigned output_gain;
    int output_muted;
    struct jr_media407_mic_config mic;
    unsigned backlight_normal, backlight_dim;
    uint32_t idle_dim_ms, idle_off_ms;
    unsigned ambient_min, ambient_max;
};

struct jr_settings407_ops {
    void *ctx;
    /* Return 1 with *length set (0 means no stored blob), 0 on failure. */
    int (*read)(void *, uint8_t *, size_t cap, size_t *length);
    int (*write)(void *, const uint8_t *, size_t length);
};

struct jr_settings407 {
    const struct jr_settings407_ops *ops;
    int active, loaded_valid;
    struct jr_settings407_data data;
    unsigned writes, load_errors, corrupt, rejected, write_errors;
};

int jr_settings407_init(struct jr_settings407 *,
                        const struct jr_settings407_ops *);
const struct jr_settings407_data *jr_settings407_data(
    const struct jr_settings407 *);
int jr_settings407_set_touch(struct jr_settings407 *, uint16_t x_min,
                             uint16_t x_max, uint16_t y_min, uint16_t y_max,
                             int swap_xy, int invert_x, int invert_y);
int jr_settings407_set_audio(struct jr_settings407 *, int big_endian,
                             unsigned rate, unsigned channels);
int jr_settings407_set_output(struct jr_settings407 *, unsigned gain,
                              int muted);
int jr_settings407_set_mic(struct jr_settings407 *,
                           const struct jr_media407_mic_config *);
int jr_settings407_set_display(struct jr_settings407 *, unsigned normal,
                               unsigned dim, uint32_t idle_dim_ms,
                               uint32_t idle_off_ms, unsigned ambient_min,
                               unsigned ambient_max);
int jr_settings407_save(struct jr_settings407 *);
/* Fill out with the safe factory-default settings used when no stored blob
 * is valid. Returns 1 on success. */
int jr_settings407_defaults(struct jr_settings407_data *out);
/* Versioned blob export/parse and transactional replacement of all settings. */
int jr_settings407_export(const struct jr_settings407 *, uint8_t *blob,
                          size_t cap);
int jr_settings407_parse(const uint8_t *blob, size_t length,
                         struct jr_settings407_data *out, int *error);
int jr_settings407_import(struct jr_settings407 *,
                          const struct jr_settings407_data *);
#endif
