#include "../usb/backup407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct usb_file {
    uint8_t data[128];
    size_t length;
    int present;
    int open_write_calls, write_calls, close_write_calls;
    int open_read_calls, read_calls, close_read_calls;
    int open_write_fail, write_fail, open_read_fail, read_fail;
    size_t read_chunk;
    size_t size_override;
    int use_size_override;
    size_t read_pos;
    int apply_calls, apply_fail;
    struct jr_settings407_data applied;
    uint8_t previous_data[128];
    size_t previous_length;
    int previous_present;
    int previous_open_write_calls, previous_write_calls;
    int previous_close_write_calls;
    int previous_open_read_calls, previous_read_calls;
    int previous_close_read_calls;
    int previous_open_write_fail, previous_write_fail;
    int previous_open_read_fail, previous_read_fail;
    size_t previous_read_pos;
    int write_previous, read_previous;
};

struct dev_store {
    uint8_t data[JR_SETTINGS407_BLOB_SIZE];
    size_t length;
    int present, write_calls;
};

struct fake {
    struct usb_file usb;
    struct dev_store dev;
    struct jr_settings407 settings;
    struct jr_settings407_ops settings_ops;
    struct jr_backup407 backup;
    struct jr_backup407_ops backup_ops;
};

static struct fake f;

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

static void fix_crc_len(uint8_t *blob, size_t length)
{
    put_u32(blob + length - 4, crc32(blob, length - 4));
}

static void fix_crc(uint8_t *blob)
{
    fix_crc_len(blob, JR_SETTINGS407_BLOB_SIZE);
}

static int dev_read(void *ctx, uint8_t *buf, size_t cap, size_t *length)
{
    struct dev_store *d = ctx;
    assert(ctx == &f.dev && buf && length && cap >= d->length);
    if (!d->present) {
        *length = 0;
        return 1;
    }
    memcpy(buf, d->data, d->length);
    *length = d->length;
    return 1;
}

static int dev_write(void *ctx, const uint8_t *buf, size_t length)
{
    struct dev_store *d = ctx;
    assert(ctx == &f.dev && buf && length == JR_SETTINGS407_BLOB_SIZE);
    d->write_calls++;
    memcpy(d->data, buf, length);
    d->length = length;
    d->present = 1;
    return 1;
}

static int path_is_previous(const char *path)
{
    assert(path && (!strcmp(path, "settings.bak") ||
                    !strcmp(path, "settings.bak.prev")));
    return !strcmp(path, "settings.bak.prev");
}

static int usb_open_write(void *ctx, const char *path)
{
    (void)ctx;
    assert(ctx == &f.usb && path);
    int previous = path_is_previous(path);
    f.usb.write_previous = previous;
    if (previous) {
        f.usb.previous_open_write_calls++;
        if (f.usb.previous_open_write_fail) return 0;
        f.usb.previous_length = 0;
        f.usb.previous_present = 0;
        return 1;
    }
    f.usb.open_write_calls++;
    if (f.usb.open_write_fail) return 0;
    f.usb.length = 0;
    f.usb.present = 0;
    return 1;
}

static int usb_write(void *ctx, const uint8_t *data, size_t length)
{
    (void)ctx;
    assert(ctx == &f.usb && data && length <= sizeof f.usb.data);
    if (f.usb.write_previous) {
        f.usb.previous_write_calls++;
        if (f.usb.previous_write_fail) return 0;
        memcpy(f.usb.previous_data, data, length);
        f.usb.previous_length = length;
        f.usb.previous_present = 1;
        return 1;
    }
    f.usb.write_calls++;
    if (f.usb.write_fail) return 0;
    memcpy(f.usb.data, data, length);
    f.usb.length = length;
    f.usb.present = 1;
    return 1;
}

static void usb_close_write(void *ctx)
{
    (void)ctx;
    assert(ctx == &f.usb);
    if (f.usb.write_previous) f.usb.previous_close_write_calls++;
    else f.usb.close_write_calls++;
}

static int usb_open_read(void *ctx, const char *path, size_t *size)
{
    (void)ctx;
    assert(ctx == &f.usb && path && size);
    int previous = path_is_previous(path);
    f.usb.read_previous = previous;
    if (previous) {
        f.usb.previous_open_read_calls++;
        if (f.usb.previous_open_read_fail || !f.usb.previous_present)
            return 0;
        f.usb.previous_read_pos = 0;
        *size = f.usb.previous_length;
        return 1;
    }
    f.usb.open_read_calls++;
    if (f.usb.open_read_fail || !f.usb.present) return 0;
    f.usb.read_pos = 0;
    *size = f.usb.use_size_override ? f.usb.size_override : f.usb.length;
    return 1;
}

static int usb_read(void *ctx, uint8_t *buf, size_t cap, size_t *length)
{
    (void)ctx;
    assert(ctx == &f.usb && buf && length && cap > 0);
    size_t *pos;
    size_t total;
    const uint8_t *source;
    int fail;
    if (f.usb.read_previous) {
        f.usb.previous_read_calls++;
        pos = &f.usb.previous_read_pos;
        total = f.usb.previous_length;
        source = f.usb.previous_data;
        fail = f.usb.previous_read_fail;
    } else {
        f.usb.read_calls++;
        pos = &f.usb.read_pos;
        total = f.usb.length;
        source = f.usb.data;
        fail = f.usb.read_fail;
    }
    if (fail) return 0;
    if (*pos >= total) {
        *length = 0;
        return 1;
    }
    size_t remaining = total - *pos;
    size_t take = remaining < cap ? remaining : cap;
    if (f.usb.read_chunk && take > f.usb.read_chunk) take = f.usb.read_chunk;
    memcpy(buf, source + *pos, take);
    *pos += take;
    *length = take;
    return 1;
}

static void usb_close_read(void *ctx)
{
    (void)ctx;
    assert(ctx == &f.usb);
    if (f.usb.read_previous) f.usb.previous_close_read_calls++;
    else f.usb.close_read_calls++;
}

static int usb_apply(void *ctx, const struct jr_settings407_data *data)
{
    (void)ctx;
    assert(ctx == &f.usb && data);
    f.usb.apply_calls++;
    if (f.usb.apply_fail) return 0;
    return jr_settings407_import(&f.settings, data);
}

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    f.settings_ops.ctx = &f.dev;
    f.settings_ops.read = dev_read;
    f.settings_ops.write = dev_write;
    assert(jr_settings407_init(&f.settings, &f.settings_ops) == 0);
    f.backup_ops.ctx = &f.usb;
    f.backup_ops.open_write = usb_open_write;
    f.backup_ops.write = usb_write;
    f.backup_ops.close_write = usb_close_write;
    f.backup_ops.open_read = usb_open_read;
    f.backup_ops.read = usb_read;
    f.backup_ops.close_read = usb_close_read;
    f.backup_ops.apply = usb_apply;
    assert(jr_backup407_init(&f.backup, &f.backup_ops) == 0);
}

static void set_settings(uint16_t xmin, uint16_t xmax, uint16_t ymin,
                         uint16_t ymax, int swap, int ix, int iy,
                         int big_endian, unsigned rate, unsigned channels)
{
    assert(jr_settings407_set_touch(&f.settings, xmin, xmax, ymin, ymax,
                                    swap, ix, iy) == 1);
    assert(jr_settings407_set_audio(&f.settings, big_endian, rate,
                                    channels) == 1);
}

static void setup_valid_backup(void)
{
    reset_env();
    f.usb.read_chunk = 7;
    set_settings(100, 1000, 200, 2000, 0, 0, 0, 0, 48000, 2);
    assert(jr_settings407_set_display(&f.settings, 900, 150, 2000, 4000,
                                      100, 800) == 1);
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup.backups == 1 && f.backup.result == JR_BACKUP407_OK);
    assert(f.usb.present && f.usb.length == JR_SETTINGS407_BLOB_SIZE);
    assert(f.usb.open_write_calls == 1 && f.usb.write_calls == 1 &&
           f.usb.close_write_calls == 1);
    assert(f.usb.data[0] == 'J' && f.usb.data[1] == 'S' &&
           f.usb.data[2] == '4' && f.usb.data[3] == '7' &&
           f.usb.data[4] == JR_SETTINGS407_VERSION);
    uint8_t expected[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&f.settings, expected, sizeof expected) ==
           (int)sizeof expected);
    assert(!memcmp(f.usb.data, expected, sizeof expected));
    set_settings(0, 500, 0, 800, 1, 1, 0, 1, 44100, 1);
    assert(jr_settings407_set_display(&f.settings, 800, 100, 1500, 3000,
                                      50, 400) == 1);
    f.usb.open_read_calls = f.usb.read_calls = f.usb.close_read_calls = 0;
    f.usb.apply_calls = 0;
}

static int backup_restore_expect(int expected)
{
    int r = jr_backup407_restore(&f.backup, "settings.bak");
    assert(r == expected && jr_backup407_result(&f.backup) == expected);
    assert(jr_backup407_result_name(r) &&
           strcmp(jr_backup407_result_name(r), "unknown"));
    return r;
}

static void assert_current_alternate(void)
{
    const struct jr_settings407_data *d = jr_settings407_data(&f.settings);
    assert(d && d->touch_x_min == 0 && d->touch_x_max == 500 &&
           d->touch_y_min == 0 && d->touch_y_max == 800 &&
           d->swap_xy == 1 && d->invert_x == 1 && d->invert_y == 0 &&
           d->pcm_big_endian == 1 && d->pcm_rate == 44100 &&
           d->pcm_channels == 1 && d->backlight_normal == 800 &&
           d->backlight_dim == 100 && d->idle_dim_ms == 1500 &&
           d->idle_off_ms == 3000 && d->ambient_min == 50 &&
           d->ambient_max == 400);
}

static void assert_source_settings(void)
{
    const struct jr_settings407_data *d = jr_settings407_data(&f.settings);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->touch_y_min == 200 && d->touch_y_max == 2000 &&
           d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0 &&
           d->pcm_big_endian == 0 && d->pcm_rate == 48000 &&
           d->pcm_channels == 2 && d->backlight_normal == 900 &&
           d->backlight_dim == 150 && d->idle_dim_ms == 2000 &&
           d->idle_off_ms == 4000 && d->ambient_min == 100 &&
           d->ambient_max == 800);
}

static void test_init_and_write_errors(void)
{
    reset_env();
    assert(jr_backup407_init(NULL, &f.backup_ops) < 0);
    assert(jr_backup407_init(&f.backup, NULL) < 0);
    struct jr_backup407_ops bad = f.backup_ops;
    bad.open_write = NULL;
    assert(jr_backup407_init(&f.backup, &bad) < 0);
    bad = f.backup_ops;
    bad.read = NULL;
    assert(jr_backup407_init(&f.backup, &bad) < 0);
    bad = f.backup_ops;
    bad.apply = NULL;
    assert(jr_backup407_init(&f.backup, &bad) < 0);
    assert(jr_backup407_result(NULL) == JR_BACKUP407_ERR_INPUT);
    const char *names[10] = {
        jr_backup407_result_name(JR_BACKUP407_OK),
        jr_backup407_result_name(JR_BACKUP407_ERR_INPUT),
        jr_backup407_result_name(JR_BACKUP407_ERR_FILE),
        jr_backup407_result_name(JR_BACKUP407_ERR_INCOMPLETE),
        jr_backup407_result_name(JR_BACKUP407_ERR_SIZE),
        jr_backup407_result_name(JR_BACKUP407_ERR_MAGIC),
        jr_backup407_result_name(JR_BACKUP407_ERR_VERSION),
        jr_backup407_result_name(JR_BACKUP407_ERR_CHECKSUM),
        jr_backup407_result_name(JR_BACKUP407_ERR_RANGE),
        jr_backup407_result_name(JR_BACKUP407_ERR_SAVE)
    };
    for (unsigned i = 0; i < 10; i++) assert(names[i] && names[i][0]);
    for (unsigned i = 1; i < 10; i++)
        assert(strcmp(names[0], names[i]) != 0);

    reset_env();
    set_settings(100, 1000, 200, 2000, 0, 0, 0, 0, 48000, 2);
    assert(jr_backup407_write(&f.backup, &f.settings, NULL) ==
           JR_BACKUP407_ERR_INPUT);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "invalid-input") == 0);
    f.usb.open_write_fail = 1;
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "usb-file-error") == 0);
    f.usb.open_write_fail = 0;
    f.usb.write_fail = 1;
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(f.usb.close_write_calls == 1);
    assert(f.backup.backups == 0 && f.backup.errors == 3);
}

static void test_valid_restore(void)
{
    setup_valid_backup();
    assert_current_alternate();
    int writes = f.dev.write_calls;
    assert(backup_restore_expect(JR_BACKUP407_OK) == JR_BACKUP407_OK);
    assert(f.usb.apply_calls == 1 && f.usb.read_calls >= 5 &&
           f.usb.close_read_calls == 1);
    assert_source_settings();
    assert(f.dev.write_calls == writes + 1);
    assert(f.backup.restores == 1 && f.backup.result == JR_BACKUP407_OK);
}

static void test_v3_restore_migration(void)
{
    setup_valid_backup();
    uint8_t v3[JR_SETTINGS407_V3_BLOB_SIZE];
    memset(v3, 0, sizeof v3);
    memcpy(v3, f.usb.data, 54);
    v3[4] = JR_SETTINGS407_V3_VERSION;
    fix_crc_len(v3, sizeof v3);
    memcpy(f.usb.data, v3, sizeof v3);
    f.usb.length = sizeof v3;
    f.usb.present = 1;
    f.usb.apply_calls = 0;
    assert(backup_restore_expect(JR_BACKUP407_OK) == JR_BACKUP407_OK);
    assert(f.usb.apply_calls == 1 && f.backup.restores == 1);
    const struct jr_settings407_data *d = jr_settings407_data(&f.settings);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->pcm_big_endian == 0 && d->pcm_rate == 48000 &&
           d->pcm_channels == 2 &&
           d->backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           d->backlight_dim == JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           d->idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           d->idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           d->ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           d->ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
}

static void test_corrupt_and_version_magic(void)
{
    setup_valid_backup();
    uint8_t valid[JR_SETTINGS407_BLOB_SIZE];
    memcpy(valid, f.usb.data, sizeof valid);
    f.usb.data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(backup_restore_expect(JR_BACKUP407_ERR_CHECKSUM) ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "backup-checksum-mismatch") == 0);
    assert(f.usb.apply_calls == 0);
    assert_current_alternate();
    assert(f.usb.close_read_calls == 1);

    memcpy(f.usb.data, valid, sizeof valid);
    f.usb.data[4] = (uint8_t)(JR_SETTINGS407_VERSION + 1);
    assert(backup_restore_expect(JR_BACKUP407_ERR_VERSION) ==
           JR_BACKUP407_ERR_VERSION);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "backup-version-mismatch") == 0);
    assert(f.usb.apply_calls == 0);
    assert_current_alternate();

    memcpy(f.usb.data, valid, sizeof valid);
    f.usb.data[0] = 'X';
    fix_crc(f.usb.data);
    assert(backup_restore_expect(JR_BACKUP407_ERR_MAGIC) ==
           JR_BACKUP407_ERR_MAGIC);
    assert(f.usb.apply_calls == 0);
    assert_current_alternate();
}

static void test_incomplete_size_and_range(void)
{
    setup_valid_backup();
    uint8_t valid[JR_SETTINGS407_BLOB_SIZE];
    memcpy(valid, f.usb.data, sizeof valid);
    f.usb.length = 20;
    assert(backup_restore_expect(JR_BACKUP407_ERR_INCOMPLETE) ==
           JR_BACKUP407_ERR_INCOMPLETE);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "backup-incomplete") == 0);
    assert(f.usb.apply_calls == 0);
    assert_current_alternate();
    assert(f.usb.close_read_calls == 1);

    memcpy(f.usb.data, valid, sizeof valid);
    f.usb.length = JR_SETTINGS407_BLOB_SIZE;
    f.usb.use_size_override = 1;
    f.usb.size_override = 32;
    uint8_t prefix[32];
    memcpy(prefix, valid, sizeof prefix);
    f.usb.length = 20;
    memcpy(f.usb.data, prefix, f.usb.length);
    assert(backup_restore_expect(JR_BACKUP407_ERR_INCOMPLETE) ==
           JR_BACKUP407_ERR_INCOMPLETE);
    assert(f.usb.apply_calls == 0 && f.usb.close_read_calls == 2);
    f.usb.use_size_override = 0;

    memcpy(f.usb.data, valid, sizeof valid);
    f.usb.length = 40;
    for (unsigned i = 32; i < 40; i++) f.usb.data[i] = (uint8_t)i;
    assert(backup_restore_expect(JR_BACKUP407_ERR_SIZE) ==
           JR_BACKUP407_ERR_SIZE);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "backup-size-error") == 0);
    assert(f.usb.apply_calls == 0 && f.usb.close_read_calls == 3);

    memcpy(f.usb.data, valid, sizeof valid);
    f.usb.length = JR_SETTINGS407_BLOB_SIZE;
    f.usb.data[12] = f.usb.data[10];
    f.usb.data[13] = f.usb.data[11];
    fix_crc(f.usb.data);
    assert(backup_restore_expect(JR_BACKUP407_ERR_RANGE) ==
           JR_BACKUP407_ERR_RANGE);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "backup-out-of-range") == 0);
    assert(f.usb.apply_calls == 0);
    assert_current_alternate();
    assert(f.usb.close_read_calls == 4);
}

static void test_file_and_apply_failures(void)
{
    setup_valid_backup();
    f.usb.open_read_fail = 1;
    assert(backup_restore_expect(JR_BACKUP407_ERR_FILE) ==
           JR_BACKUP407_ERR_FILE);
    assert(f.usb.apply_calls == 0);
    f.usb.open_read_fail = 0;

    f.usb.read_fail = 1;
    assert(backup_restore_expect(JR_BACKUP407_ERR_FILE) ==
           JR_BACKUP407_ERR_FILE);
    assert(f.usb.apply_calls == 0 && f.usb.close_read_calls == 1);
    f.usb.read_fail = 0;

    f.usb.apply_fail = 1;
    assert(backup_restore_expect(JR_BACKUP407_ERR_SAVE) ==
           JR_BACKUP407_ERR_SAVE);
    assert(strcmp(jr_backup407_result_name(f.backup.result),
                  "apply-failed") == 0);
    assert(f.usb.apply_calls == 1);
    assert_current_alternate();
    assert(f.backup.restores == 0);
}

static void test_previous_backup_and_fallback(void)
{
    reset_env();
    set_settings(100, 1000, 200, 2000, 0, 0, 0, 0, 48000, 2);
    assert(jr_settings407_set_display(&f.settings, 900, 150, 2000, 4000,
                                      100, 800) == 1);
    uint8_t blob_a[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&f.settings, blob_a, sizeof blob_a) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.usb.present && !f.usb.previous_present);

    /* Healthy replacement preserves the last valid main backup. */
    set_settings(0, 500, 0, 800, 1, 1, 0, 1, 44100, 1);
    assert(jr_settings407_set_display(&f.settings, 800, 100, 1500, 3000,
                                      50, 400) == 1);
    uint8_t blob_b[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&f.settings, blob_b, sizeof blob_b) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup.backups == 2 && f.backup.previous_writes == 1 &&
           f.backup.errors == 0);
    assert(f.usb.previous_present &&
           f.usb.previous_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.usb.previous_data, blob_a, sizeof blob_a));
    assert(f.usb.present && f.usb.length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.usb.data, blob_b, sizeof blob_b));
    assert(f.usb.previous_open_write_calls == 1 &&
           f.usb.previous_write_calls == 1 &&
           f.usb.previous_close_write_calls == 1);
    assert(backup_restore_expect(JR_BACKUP407_OK) == JR_BACKUP407_OK);
    assert(f.usb.apply_calls == 1 && f.backup.result == JR_BACKUP407_OK);
    assert_current_alternate();

    /* Corrupt checksum in the new main backup restores the previous one. */
    f.usb.data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_backup407_restore(&f.backup, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_backup407_result(&f.backup) ==
           JR_BACKUP407_RESTORED_PREVIOUS);
    assert(!strcmp(jr_backup407_result_name(f.backup.result),
                   "restored-previous-backup"));
    assert(f.backup.fallbacks == 1 && f.usb.apply_calls == 2);
    assert_source_settings();

    /* Wrong version in the new main backup also falls back. */
    memcpy(f.usb.data, blob_b, sizeof blob_b);
    f.usb.length = JR_SETTINGS407_BLOB_SIZE;
    f.usb.present = 1;
    f.usb.data[4] = (uint8_t)(JR_SETTINGS407_VERSION + 1);
    int applies = f.usb.apply_calls;
    assert(jr_backup407_restore(&f.backup, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_backup407_result(&f.backup) ==
           JR_BACKUP407_RESTORED_PREVIOUS);
    assert(f.backup.fallbacks == 2 && f.usb.apply_calls == applies + 1);
    assert_source_settings();

    /* Failed overwrite of the new main backup still leaves the last valid
     * backup as the previous one and restores it. */
    memcpy(f.usb.data, blob_b, sizeof blob_b);
    f.usb.length = JR_SETTINGS407_BLOB_SIZE;
    f.usb.present = 1;
    f.usb.write_fail = 1;
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(f.usb.previous_present &&
           f.usb.previous_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.usb.previous_data, blob_b, sizeof blob_b));
    assert(!f.usb.present);
    f.usb.write_fail = 0;
    applies = f.usb.apply_calls;
    assert(jr_backup407_restore(&f.backup, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_backup407_result(&f.backup) ==
           JR_BACKUP407_RESTORED_PREVIOUS);
    assert(f.backup.fallbacks == 3 && f.usb.apply_calls == applies + 1);
    assert_current_alternate();

    /* Without a previous backup, the main error is reported unchanged. */
    reset_env();
    set_settings(100, 1000, 200, 2000, 0, 0, 0, 0, 48000, 2);
    assert(jr_backup407_write(&f.backup, &f.settings, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(!f.usb.previous_present && f.backup.previous_writes == 0);
    f.usb.data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    applies = f.usb.apply_calls;
    assert(jr_backup407_restore(&f.backup, "settings.bak") ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_backup407_result(&f.backup) ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(!strcmp(jr_backup407_result_name(f.backup.result),
                   "backup-checksum-mismatch"));
    assert(f.usb.apply_calls == applies && f.backup.fallbacks == 0);
}

int main(void)
{
    test_init_and_write_errors();
    test_valid_restore();
    test_v3_restore_migration();
    test_corrupt_and_version_magic();
    test_incomplete_size_and_range();
    test_file_and_apply_failures();
    test_previous_backup_and_fallback();
    puts("PASS backup407: USB versioned backup/restore, checksum/version/range "
         "errors, previous backup fallback and rollback on failure");
    return 0;
}
