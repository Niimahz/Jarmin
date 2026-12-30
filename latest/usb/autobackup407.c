#include "autobackup407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int bytes_same(const uint8_t *a, const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

int jr_autobackup407_init(struct jr_autobackup407 *d,
                          const struct jr_autobackup407_ops *ops)
{
    if (!d || !ops || !ops->snapshot || !ops->write || !ops->delay_ms)
        return -1;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->active = 1;
    d->enabled = 1;
    return 0;
}

static int snapshot(struct jr_autobackup407 *d, uint8_t *blob,
                    size_t *length)
{
    int n = d->ops->snapshot(d->ops->ctx, blob, JR_SETTINGS407_BLOB_SIZE);
    if (n <= 0 || n > JR_SETTINGS407_BLOB_SIZE) return 0;
    *length = (size_t)n;
    return 1;
}

int jr_autobackup407_notify(struct jr_autobackup407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled) return 0;
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length = 0;
    if (!snapshot(d, blob, &length)) {
        d->errors++;
        return -1;
    }
    d->changes++;
    if (d->have_last && length == d->last_length &&
        bytes_same(blob, d->last, length)) {
        d->pending = 0;
        d->due_ms = 0;
        d->skipped++;
        return 0;
    }
    if (!d->pending) d->scheduled++;
    d->pending = 1;
    d->due_ms = d->ops->time_ms ?
        d->ops->time_ms(d->ops->ctx) + d->ops->delay_ms : 0;
    return 1;
}

int jr_autobackup407_update(struct jr_autobackup407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled || !d->pending) return 0;
    if (d->ops->time_ms) {
        uint32_t now = d->ops->time_ms(d->ops->ctx);
        if ((int32_t)(now - d->due_ms) < 0) return 0;
    }
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length = 0;
    if (!snapshot(d, blob, &length)) {
        d->pending = 0;
        d->due_ms = 0;
        d->errors++;
        return -1;
    }
    if (d->have_last && length == d->last_length &&
        bytes_same(blob, d->last, length)) {
        d->pending = 0;
        d->due_ms = 0;
        d->skipped++;
        return 0;
    }
    if (!d->ops->write(d->ops->ctx, blob, length)) {
        d->pending = 0;
        d->due_ms = 0;
        d->errors++;
        return -1;
    }
    for (size_t i = 0; i < length; i++) d->last[i] = blob[i];
    d->last_length = length;
    d->have_last = 1;
    d->pending = 0;
    d->due_ms = 0;
    d->writes++;
    return 1;
}

int jr_autobackup407_mark(struct jr_autobackup407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled) return 0;
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length = 0;
    if (!snapshot(d, blob, &length)) {
        d->errors++;
        return -1;
    }
    for (size_t i = 0; i < length; i++) d->last[i] = blob[i];
    d->last_length = length;
    d->have_last = 1;
    d->pending = 0;
    d->due_ms = 0;
    return 1;
}

int jr_autobackup407_pending(const struct jr_autobackup407 *d)
{
    return d && d->active && d->enabled && d->pending ? 1 : 0;
}

int jr_autobackup407_enabled(const struct jr_autobackup407 *d)
{
    return d && d->active && d->enabled ? 1 : 0;
}
