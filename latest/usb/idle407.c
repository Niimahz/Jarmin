#include "idle407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

int jr_idle407_init(struct jr_idle407 *d, const struct jr_idle407_ops *ops)
{
    if (!d || !ops) return -1;
    if (!ops->time_ms) {
        clear_bytes(d, sizeof *d);
        d->ops = ops;
        d->active = 1;
        d->enabled = 0;
        d->state = JR_IDLE407_DISABLED;
        return 0;
    }
    if (!ops->recover || !ops->timeout_ms || !ops->recovery_limit ||
        ops->recovery_limit > 32) return -1;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->active = 1;
    d->enabled = 1;
    d->state = JR_IDLE407_STOPPED;
    return 0;
}

int jr_idle407_start(struct jr_idle407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled) return 0;
    d->state = JR_IDLE407_WATCHING;
    d->last_activity_ms = d->ops->time_ms(d->ops->ctx);
    d->retry_due_ms = 0;
    d->attempts = 0;
    return 1;
}

int jr_idle407_activity(struct jr_idle407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled) return 0;
    if (d->state == JR_IDLE407_STOPPED ||
        d->state == JR_IDLE407_DISABLED) return 0;
    d->last_activity_ms = d->ops->time_ms(d->ops->ctx);
    d->attempts = 0;
    d->retry_due_ms = 0;
    d->state = JR_IDLE407_WATCHING;
    d->activity_events++;
    return 1;
}

int jr_idle407_stop(struct jr_idle407 *d)
{
    if (!d || !d->active) return -1;
    d->state = d->enabled ? JR_IDLE407_STOPPED : JR_IDLE407_DISABLED;
    d->last_activity_ms = 0;
    d->retry_due_ms = 0;
    d->attempts = 0;
    return 1;
}

int jr_idle407_update(struct jr_idle407 *d)
{
    if (!d || !d->active) return -1;
    if (!d->enabled || d->state == JR_IDLE407_DISABLED ||
        d->state == JR_IDLE407_STOPPED ||
        d->state == JR_IDLE407_FAILED) return 0;
    uint32_t now = d->ops->time_ms(d->ops->ctx);
    if (d->state == JR_IDLE407_WATCHING) {
        if ((uint32_t)(now - d->last_activity_ms) < d->ops->timeout_ms)
            return 0;
        d->timeouts++;
        d->attempts = 0;
    } else if ((int32_t)(now - d->retry_due_ms) < 0) {
        return 0;
    }
    unsigned attempt = d->attempts + 1;
    d->attempts = attempt;
    int ok = d->ops->recover(d->ops->ctx) == 1;
    if (ok) {
        d->recoveries++;
        d->attempts = 0;
        d->retry_due_ms = 0;
        d->state = JR_IDLE407_STOPPED;
        return 1;
    }
    d->failures++;
    d->attempts = attempt;
    if (attempt >= d->ops->recovery_limit) {
        d->exhausted++;
        d->retry_due_ms = 0;
        d->state = JR_IDLE407_FAILED;
        return -1;
    }
    d->retry_due_ms = now + d->ops->retry_ms;
    d->state = JR_IDLE407_RETRY_WAIT;
    return -1;
}

int jr_idle407_state(const struct jr_idle407 *d)
{
    return d && d->active ? d->state : JR_IDLE407_DISABLED;
}

int jr_idle407_watching(const struct jr_idle407 *d)
{
    return d && d->active && d->enabled &&
        (d->state == JR_IDLE407_WATCHING ||
         d->state == JR_IDLE407_RETRY_WAIT) ? 1 : 0;
}
