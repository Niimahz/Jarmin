#include "backup407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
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

int jr_backup407_write(struct jr_backup407 *b,
                       const struct jr_settings407 *settings,
                       const char *path)
{
    if (!b || !b->active || !b->ops || !settings || !text_present(path))
        return fail(b ? b : NULL, JR_BACKUP407_ERR_INPUT);
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    if (jr_settings407_export(settings, blob, sizeof blob) !=
        JR_SETTINGS407_BLOB_SIZE) return fail(b, JR_BACKUP407_ERR_INPUT);
    if (!b->ops->open_write(b->ops->ctx, path))
        return fail(b, JR_BACKUP407_ERR_FILE);
    int ok = b->ops->write(b->ops->ctx, blob, sizeof blob) == 1;
    b->ops->close_write(b->ops->ctx);
    if (!ok) return fail(b, JR_BACKUP407_ERR_FILE);
    b->backups++;
    b->result = JR_BACKUP407_OK;
    return JR_BACKUP407_OK;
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

int jr_backup407_restore(struct jr_backup407 *b, const char *path)
{
    if (!b || !b->active || !b->ops || !text_present(path))
        return fail(b ? b : NULL, JR_BACKUP407_ERR_INPUT);
    size_t declared = 0;
    if (!b->ops->open_read(b->ops->ctx, path, &declared))
        return fail(b, JR_BACKUP407_ERR_FILE);
    if (declared > JR_SETTINGS407_BLOB_SIZE) {
        b->ops->close_read(b->ops->ctx);
        return fail(b, JR_BACKUP407_ERR_SIZE);
    }
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    clear_bytes(blob, sizeof blob);
    size_t total = 0;
    int read_ok = 1;
    for (;;) {
        if (total >= sizeof blob) {
            uint8_t extra = 0;
            size_t got = 0;
            if (!b->ops->read(b->ops->ctx, &extra, 1, &got)) read_ok = 0;
            else if (got) total++;
            break;
        }
        size_t got = 0;
        if (!b->ops->read(b->ops->ctx, blob + total, sizeof blob - total,
                          &got)) {
            read_ok = 0;
            break;
        }
        if (got == 0) break;
        if (got > sizeof blob - total) {
            read_ok = 0;
            break;
        }
        total += got;
    }
    b->ops->close_read(b->ops->ctx);
    if (!read_ok) return fail(b, JR_BACKUP407_ERR_FILE);
    if (total < JR_SETTINGS407_LEGACY_BLOB_SIZE)
        return fail(b, JR_BACKUP407_ERR_INCOMPLETE);
    if (total != JR_SETTINGS407_LEGACY_BLOB_SIZE &&
        total != JR_SETTINGS407_V3_BLOB_SIZE &&
        total != JR_SETTINGS407_BLOB_SIZE)
        return fail(b, JR_BACKUP407_ERR_SIZE);
    struct jr_settings407_data data;
    int error = JR_SETTINGS407_ERR_NONE;
    if (!jr_settings407_parse(blob, total, &data, &error))
        return fail(b, map_parse_error(error));
    if (b->ops->apply(b->ops->ctx, &data) != 1)
        return fail(b, JR_BACKUP407_ERR_SAVE);
    b->restores++;
    b->result = JR_BACKUP407_OK;
    return JR_BACKUP407_OK;
}
