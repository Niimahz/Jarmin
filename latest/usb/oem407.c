#include "oem407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void copy_state(struct jr_oem407_bluetooth *dst,
                       const struct jr_oem407_bluetooth *src)
{
    dst->enabled = src->enabled;
    dst->connected = src->connected;
    dst->profile = src->profile;
}

static int same_state(const struct jr_oem407_bluetooth *a,
                      const struct jr_oem407_bluetooth *b)
{
    return a->enabled == b->enabled && a->connected == b->connected &&
        a->profile == b->profile;
}

static int guard(struct jr_oem407 *d)
{
    struct jr_oem407_bluetooth cur;
    clear_bytes(&cur, sizeof cur);
    if (!d->ops->bluetooth_get(d->ops->ctx, &cur)) {
        d->errors++;
        return 0;
    }
    if (!same_state(&cur, &d->initial)) {
        if (!d->ops->bluetooth_set(d->ops->ctx, &d->initial)) {
            d->errors++;
            return 0;
        }
        copy_state(&d->current, &d->initial);
        d->guards++;
        return 1;
    }
    copy_state(&d->current, &cur);
    return 1;
}

int jr_oem407_init(struct jr_oem407 *d, const struct jr_oem407_ops *ops)
{
    if (!d || !ops || !ops->bluetooth_get || !ops->bluetooth_set ||
        !ops->rear_camera_get || !ops->rear_camera_set ||
        !ops->display_restore) return -1;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    if (!ops->bluetooth_get(ops->ctx, &d->initial)) return -1;
    int rear = 0;
    if (!ops->rear_camera_get(ops->ctx, &rear)) return -1;
    d->rear_initial = rear ? 1 : 0;
    copy_state(&d->current, &d->initial);
    d->stage = JR_OEM407_OEM;
    d->active = 1;
    return 0;
}

int jr_oem407_carplay(void *ctx)
{
    struct jr_oem407 *d = ctx;
    if (!d || !d->active || !d->ops) return 0;
    if (d->stage != JR_OEM407_CARPLAY) {
        d->stage = JR_OEM407_CARPLAY;
        d->entries++;
    }
    return guard(d);
}

int jr_oem407_disconnected(void *ctx)
{
    struct jr_oem407 *d = ctx;
    if (!d || !d->active || !d->ops) return 0;
    if (d->stage == JR_OEM407_OEM) return 0;
    if (d->stage == JR_OEM407_CARPLAY)
        d->stage = JR_OEM407_FALLBACK;
    return guard(d);
}

int jr_oem407_guard(void *ctx)
{
    struct jr_oem407 *d = ctx;
    if (!d || !d->active || !d->ops) return 0;
    if (d->stage == JR_OEM407_OEM) return 0;
    return guard(d);
}

int jr_oem407_return_oem(void *ctx)
{
    struct jr_oem407 *d = ctx;
    if (!d || !d->active || !d->ops) return 0;
    if (d->stage == JR_OEM407_OEM) return 0;
    int ok = 1;
    if (!d->ops->rear_camera_set(d->ops->ctx, d->rear_initial)) {
        d->errors++;
        ok = 0;
    }
    if (d->ops->audio_route_oem) {
        if (!d->ops->audio_route_oem(d->ops->ctx)) {
            d->errors++;
            d->audio_route_errors++;
            ok = 0;
        } else {
            d->audio_routes++;
        }
    }
    if (!d->ops->bluetooth_set(d->ops->ctx, &d->initial)) {
        d->errors++;
        ok = 0;
    }
    d->ops->display_restore(d->ops->ctx);
    if (!ok) {
        d->stage = JR_OEM407_FALLBACK;
        return 0;
    }
    copy_state(&d->current, &d->initial);
    d->stage = JR_OEM407_OEM;
    d->restores++;
    return 1;
}

int jr_oem407_stage(const struct jr_oem407 *d)
{
    return d && d->active ? d->stage : -1;
}
