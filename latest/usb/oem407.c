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

static void clear_audio_retry(struct jr_oem407 *d)
{
    d->audio_retry_pending = 0;
    d->audio_retry_exhausted = 0;
    d->audio_retry_due_ms = 0;
    d->audio_retry_attempts = 0;
}

static int audio_retry_enabled(const struct jr_oem407 *d)
{
    return d->ops->time_ms && d->ops->retry_interval_ms &&
        d->ops->retry_max;
}

static void schedule_audio_retry(struct jr_oem407 *d)
{
    clear_audio_retry(d);
    if (!audio_retry_enabled(d)) return;
    d->audio_retry_pending = 1;
    d->audio_retry_due_ms =
        d->ops->time_ms(d->ops->ctx) + d->ops->retry_interval_ms;
}

int jr_oem407_init(struct jr_oem407 *d, const struct jr_oem407_ops *ops)
{
    if (!d || !ops || !ops->bluetooth_get || !ops->bluetooth_set ||
        !ops->rear_camera_get || !ops->rear_camera_set ||
        !ops->display_restore) return -1;
    if (ops->time_ms && (!ops->retry_interval_ms || !ops->retry_max ||
                         ops->retry_max > 32)) return -1;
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
        clear_audio_retry(d);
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
    int route_failed = 0;
    if (!d->ops->rear_camera_set(d->ops->ctx, d->rear_initial)) {
        d->errors++;
        ok = 0;
    }
    if (d->ops->audio_route_oem) {
        if (!d->ops->audio_route_oem(d->ops->ctx)) {
            d->errors++;
            d->audio_route_errors++;
            route_failed = 1;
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
        if (route_failed) schedule_audio_retry(d);
        else clear_audio_retry(d);
        return 0;
    }
    copy_state(&d->current, &d->initial);
    d->stage = JR_OEM407_OEM;
    d->restores++;
    clear_audio_retry(d);
    return 1;
}

int jr_oem407_audio_retry_update(void *ctx)
{
    struct jr_oem407 *d = ctx;
    if (!d || !d->active || !d->ops) return -1;
    if (d->stage == JR_OEM407_OEM) return 1;
    if (d->stage != JR_OEM407_FALLBACK || !d->audio_retry_pending)
        return 0;
    if (!audio_retry_enabled(d)) return 0;
    uint32_t now = d->ops->time_ms(d->ops->ctx);
    if ((int32_t)(now - d->audio_retry_due_ms) < 0) return 0;
    d->audio_retries++;
    int attempt_ok = 1;
    if (d->ops->audio_route_oem) {
        if (!d->ops->audio_route_oem(d->ops->ctx)) {
            d->errors++;
            d->audio_route_errors++;
            attempt_ok = 0;
        } else {
            d->audio_routes++;
        }
    }
    if (!d->ops->bluetooth_set(d->ops->ctx, &d->initial)) {
        d->errors++;
        attempt_ok = 0;
    }
    if (!attempt_ok) {
        d->audio_retry_attempts++;
        d->audio_retry_failures++;
        d->stage = JR_OEM407_FALLBACK;
        if (d->audio_retry_attempts >= d->ops->retry_max) {
            d->audio_retry_pending = 0;
            d->audio_retry_due_ms = 0;
            d->audio_retry_exhausted = 1;
        } else {
            d->audio_retry_due_ms = now + d->ops->retry_interval_ms;
        }
        return 0;
    }
    copy_state(&d->current, &d->initial);
    d->stage = JR_OEM407_OEM;
    d->restores++;
    d->audio_retry_successes++;
    clear_audio_retry(d);
    return 1;
}

int jr_oem407_stage(const struct jr_oem407 *d)
{
    return d && d->active ? d->stage : -1;
}
