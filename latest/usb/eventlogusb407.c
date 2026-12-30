#include "eventlogusb407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

int jr_eventlogusb407_path(const char *backup_path, char *out, size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 6) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".log";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_eventlogusb407_init(struct jr_eventlogusb407 *b,
                           const struct jr_eventlogusb407_ops *ops)
{
    if (!b || !ops || !ops->open_write || !ops->write ||
        !ops->close_write || !ops->open_read || !ops->read ||
        !ops->close_read) return -1;
    clear_bytes(b, sizeof *b);
    b->ops = ops;
    b->active = 1;
    b->result = JR_EVENTLOGUSB407_OK;
    return 0;
}

int jr_eventlogusb407_result(const struct jr_eventlogusb407 *b)
{
    return b && b->active ? b->result : JR_EVENTLOGUSB407_ERR_INPUT;
}

const char *jr_eventlogusb407_result_name(int result)
{
    switch (result) {
    case JR_EVENTLOGUSB407_OK: return "ok";
    case JR_EVENTLOGUSB407_ERR_INPUT: return "invalid-input";
    case JR_EVENTLOGUSB407_ERR_FILE: return "usb-file-error";
    case JR_EVENTLOGUSB407_ERR_SIZE: return "eventlog-size-error";
    case JR_EVENTLOGUSB407_ERR_MAGIC: return "eventlog-magic-mismatch";
    case JR_EVENTLOGUSB407_ERR_VERSION: return "eventlog-version-mismatch";
    case JR_EVENTLOGUSB407_ERR_CHECKSUM: return "eventlog-checksum-mismatch";
    case JR_EVENTLOGUSB407_ERR_RANGE: return "eventlog-out-of-range";
    case JR_EVENTLOGUSB407_ERR_STORAGE: return "eventlog-storage-error";
    default: return "unknown";
    }
}

static int fail(struct jr_eventlogusb407 *b, int result)
{
    if (b) {
        b->result = result;
        b->errors++;
    }
    return result;
}

static int map_package_result(int result)
{
    switch (result) {
    case JR_EVENTLOG407_PACKAGE_OK: return JR_EVENTLOGUSB407_OK;
    case JR_EVENTLOG407_PACKAGE_ERR_INPUT:
        return JR_EVENTLOGUSB407_ERR_INPUT;
    case JR_EVENTLOG407_PACKAGE_ERR_SIZE: return JR_EVENTLOGUSB407_ERR_SIZE;
    case JR_EVENTLOG407_PACKAGE_ERR_MAGIC:
        return JR_EVENTLOGUSB407_ERR_MAGIC;
    case JR_EVENTLOG407_PACKAGE_ERR_VERSION:
        return JR_EVENTLOGUSB407_ERR_VERSION;
    case JR_EVENTLOG407_PACKAGE_ERR_CHECKSUM:
        return JR_EVENTLOGUSB407_ERR_CHECKSUM;
    case JR_EVENTLOG407_PACKAGE_ERR_RANGE:
        return JR_EVENTLOGUSB407_ERR_RANGE;
    case JR_EVENTLOG407_PACKAGE_ERR_STORAGE:
        return JR_EVENTLOGUSB407_ERR_STORAGE;
    default: return JR_EVENTLOGUSB407_ERR_INPUT;
    }
}

int jr_eventlogusb407_export(struct jr_eventlogusb407 *b,
                             const struct jr_eventlog407 *log,
                             const char *path)
{
    if (!b || !b->active || !b->ops || !log || !text_present(path))
        return fail(b, JR_EVENTLOGUSB407_ERR_INPUT);
    uint8_t blob[JR_EVENTLOG407_PACKAGE_MAX_SIZE];
    size_t length = 0;
    int result = jr_eventlog407_export(log, blob, sizeof blob, &length);
    if (result != JR_EVENTLOG407_PACKAGE_OK)
        return fail(b, map_package_result(result));
    if (!b->ops->open_write(b->ops->ctx, path))
        return fail(b, JR_EVENTLOGUSB407_ERR_FILE);
    int ok = b->ops->write(b->ops->ctx, blob, length) == 1;
    b->ops->close_write(b->ops->ctx);
    if (!ok) return fail(b, JR_EVENTLOGUSB407_ERR_FILE);
    b->exports++;
    b->result = JR_EVENTLOGUSB407_OK;
    return JR_EVENTLOGUSB407_OK;
}

int jr_eventlogusb407_restore(struct jr_eventlogusb407 *b,
                              struct jr_eventlog407 *log,
                              const char *path)
{
    if (!b || !b->active || !b->ops || !log || !text_present(path))
        return fail(b, JR_EVENTLOGUSB407_ERR_INPUT);
    size_t declared = 0;
    if (!b->ops->open_read(b->ops->ctx, path, &declared))
        return fail(b, JR_EVENTLOGUSB407_ERR_FILE);
    if (declared > JR_EVENTLOG407_PACKAGE_MAX_SIZE) {
        b->ops->close_read(b->ops->ctx);
        return fail(b, JR_EVENTLOGUSB407_ERR_SIZE);
    }
    uint8_t blob[JR_EVENTLOG407_PACKAGE_MAX_SIZE];
    size_t total = 0;
    int read_ok = 1;
    int too_big = 0;
    for (;;) {
        if (total >= JR_EVENTLOG407_PACKAGE_MAX_SIZE) {
            uint8_t extra = 0;
            size_t got = 0;
            if (!b->ops->read(b->ops->ctx, &extra, 1, &got)) read_ok = 0;
            else if (got) too_big = 1;
            break;
        }
        size_t got = 0;
        if (!b->ops->read(b->ops->ctx, blob + total,
                          JR_EVENTLOG407_PACKAGE_MAX_SIZE - total, &got)) {
            read_ok = 0;
            break;
        }
        if (got == 0) break;
        if (got > JR_EVENTLOG407_PACKAGE_MAX_SIZE - total) {
            read_ok = 0;
            break;
        }
        total += got;
    }
    b->ops->close_read(b->ops->ctx);
    if (!read_ok) return fail(b, JR_EVENTLOGUSB407_ERR_FILE);
    if (too_big) return fail(b, JR_EVENTLOGUSB407_ERR_SIZE);
    int result = jr_eventlog407_import(log, blob, total);
    if (result != JR_EVENTLOG407_PACKAGE_OK)
        return fail(b, map_package_result(result));
    b->restores++;
    b->result = JR_EVENTLOGUSB407_OK;
    return JR_EVENTLOGUSB407_OK;
}
