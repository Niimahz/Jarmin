#include "backup407.h"

enum { PREVIOUS_PATH_MAX = 160 };

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

static int previous_path(const char *path, char *out, size_t cap)
{
    if (!text_present(path) || !out || cap < 6) return 0;
    size_t used = 0;
    while (path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = path[used];
        used++;
    }
    const char *suffix = ".prev";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_backup407_init(struct jr_backup407 *b,
                      const struct jr_backup407_ops *ops)
{
    if (!b || !ops || !ops->open_write || !ops->write ||
        !ops->close_write || !ops->open_read || !ops->read ||
        !ops->close_read || !ops->apply) return -1;
    clear_bytes(b, sizeof *b);
    b->ops = ops;
    b->active = 1;
    b->result = JR_BACKUP407_OK;
    return 0;
}

int jr_backup407_result(const struct jr_backup407 *b)
{
    return b && b->active ? b->result : JR_BACKUP407_ERR_INPUT;
}

const char *jr_backup407_result_name(int result)
{
    switch (result) {
    case JR_BACKUP407_OK: return "ok";
    case JR_BACKUP407_RESTORED_PREVIOUS:
        return "restored-previous-backup";
    case JR_BACKUP407_ERR_INPUT: return "invalid-input";
    case JR_BACKUP407_ERR_FILE: return "usb-file-error";
    case JR_BACKUP407_ERR_INCOMPLETE: return "backup-incomplete";
    case JR_BACKUP407_ERR_SIZE: return "backup-size-error";
    case JR_BACKUP407_ERR_MAGIC: return "backup-magic-mismatch";
    case JR_BACKUP407_ERR_VERSION: return "backup-version-mismatch";
    case JR_BACKUP407_ERR_CHECKSUM: return "backup-checksum-mismatch";
    case JR_BACKUP407_ERR_RANGE: return "backup-out-of-range";
    case JR_BACKUP407_ERR_SAVE: return "apply-failed";
    default: return "unknown";
    }
}

static int fail(struct jr_backup407 *b, int result)
{
    if (b) {
        b->result = result;
        b->errors++;
    }
    return result;
}

static int map_parse_error(int error)
{
    switch (error) {
    case JR_SETTINGS407_ERR_LENGTH: return JR_BACKUP407_ERR_SIZE;
    case JR_SETTINGS407_ERR_MAGIC: return JR_BACKUP407_ERR_MAGIC;
    case JR_SETTINGS407_ERR_VERSION: return JR_BACKUP407_ERR_VERSION;
    case JR_SETTINGS407_ERR_CHECKSUM: return JR_BACKUP407_ERR_CHECKSUM;
    case JR_SETTINGS407_ERR_RANGE: return JR_BACKUP407_ERR_RANGE;
    default: return JR_BACKUP407_ERR_FILE;
    }
}

static int load_blob(struct jr_backup407 *b, const char *path,
                     uint8_t *blob, size_t *length,
                     struct jr_settings407_data *out)
{
    size_t declared = 0;
    if (!b->ops->open_read(b->ops->ctx, path, &declared))
        return JR_BACKUP407_ERR_FILE;
    if (declared > JR_SETTINGS407_BLOB_SIZE) {
        b->ops->close_read(b->ops->ctx);
        return JR_BACKUP407_ERR_SIZE;
    }
    clear_bytes(blob, JR_SETTINGS407_BLOB_SIZE);
    size_t total = 0;
    int read_ok = 1;
    for (;;) {
        if (total >= JR_SETTINGS407_BLOB_SIZE) {
            uint8_t extra = 0;
            size_t got = 0;
            if (!b->ops->read(b->ops->ctx, &extra, 1, &got)) read_ok = 0;
            else if (got) total++;
            break;
        }
        size_t got = 0;
        if (!b->ops->read(b->ops->ctx, blob + total,
                          JR_SETTINGS407_BLOB_SIZE - total, &got)) {
            read_ok = 0;
            break;
        }
        if (got == 0) break;
        if (got > JR_SETTINGS407_BLOB_SIZE - total) {
            read_ok = 0;
            break;
        }
        total += got;
    }
    b->ops->close_read(b->ops->ctx);
    if (!read_ok) return JR_BACKUP407_ERR_FILE;
    if (total < JR_SETTINGS407_LEGACY_BLOB_SIZE)
        return JR_BACKUP407_ERR_INCOMPLETE;
    if (total != JR_SETTINGS407_LEGACY_BLOB_SIZE &&
        total != JR_SETTINGS407_V3_BLOB_SIZE &&
        total != JR_SETTINGS407_BLOB_SIZE)
        return JR_BACKUP407_ERR_SIZE;
    struct jr_settings407_data data;
    int error = JR_SETTINGS407_ERR_NONE;
    if (!jr_settings407_parse(blob, total, &data, &error))
        return map_parse_error(error);
    *length = total;
    if (out) *out = data;
    return JR_BACKUP407_OK;
}

static int write_blob(struct jr_backup407 *b, const char *path,
                      const uint8_t *blob, size_t length)
{
    if (!b->ops->open_write(b->ops->ctx, path)) return 0;
    int ok = b->ops->write(b->ops->ctx, blob, length) == 1;
    b->ops->close_write(b->ops->ctx);
    return ok;
}

static int restore_blob(struct jr_backup407 *b, const char *path)
{
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length = 0;
    struct jr_settings407_data data;
    int result = load_blob(b, path, blob, &length, &data);
    if (result != JR_BACKUP407_OK) return result;
    if (b->ops->apply(b->ops->ctx, &data) != 1)
        return JR_BACKUP407_ERR_SAVE;
    b->restores++;
    return JR_BACKUP407_OK;
}

static int can_restore_previous(int result)
{
    return result == JR_BACKUP407_ERR_FILE ||
        result == JR_BACKUP407_ERR_INCOMPLETE ||
        result == JR_BACKUP407_ERR_SIZE ||
        result == JR_BACKUP407_ERR_MAGIC ||
        result == JR_BACKUP407_ERR_VERSION ||
        result == JR_BACKUP407_ERR_CHECKSUM ||
        result == JR_BACKUP407_ERR_RANGE;
}

int jr_backup407_write(struct jr_backup407 *b,
                       const struct jr_settings407 *settings,
                       const char *path)
{
    if (!b || !b->active || !b->ops || !settings || !text_present(path))
        return fail(b ? b : NULL, JR_BACKUP407_ERR_INPUT);
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    if (jr_settings407_export(settings, blob, sizeof blob) !=
        JR_SETTINGS407_BLOB_SIZE) return fail(b, JR_BACKUP407_ERR_INPUT);
    char previous[PREVIOUS_PATH_MAX];
    if (previous_path(path, previous, sizeof previous)) {
        uint8_t old[JR_SETTINGS407_BLOB_SIZE];
        size_t old_length = 0;
        if (load_blob(b, path, old, &old_length, NULL) ==
            JR_BACKUP407_OK) {
            if (!write_blob(b, previous, old, old_length)) {
                b->previous_errors++;
                return fail(b, JR_BACKUP407_ERR_FILE);
            }
            b->previous_writes++;
        }
    }
    if (!write_blob(b, path, blob, sizeof blob))
        return fail(b, JR_BACKUP407_ERR_FILE);
    b->backups++;
    b->result = JR_BACKUP407_OK;
    return JR_BACKUP407_OK;
}

int jr_backup407_restore(struct jr_backup407 *b, const char *path)
{
    if (!b || !b->active || !b->ops || !text_present(path))
        return fail(b ? b : NULL, JR_BACKUP407_ERR_INPUT);
    int result = restore_blob(b, path);
    if (result == JR_BACKUP407_OK) {
        b->result = JR_BACKUP407_OK;
        return JR_BACKUP407_OK;
    }
    if (can_restore_previous(result)) {
        char previous[PREVIOUS_PATH_MAX];
        if (previous_path(path, previous, sizeof previous)) {
            int previous_result = restore_blob(b, previous);
            if (previous_result == JR_BACKUP407_OK) {
                b->errors++;
                b->fallbacks++;
                b->result = JR_BACKUP407_RESTORED_PREVIOUS;
                return JR_BACKUP407_OK;
            }
            b->previous_errors++;
        }
    }
    return fail(b, result);
}
