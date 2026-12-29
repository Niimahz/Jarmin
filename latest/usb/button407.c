#include "button407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void push_event(struct jr_button407 *d, unsigned phase,
                       uint32_t time_ms)
{
    if (d->event_count >= JR_BUTTON407_EVENT_QUEUE) {
        d->dropped++;
        return;
    }
    unsigned idx = d->event_head + d->event_count;
    if (idx >= JR_BUTTON407_EVENT_QUEUE) idx -= JR_BUTTON407_EVENT_QUEUE;
    d->events[idx].code = JR_BUTTON407_CODE_OEM;
    d->events[idx].phase = phase;
    d->events[idx].time_ms = time_ms;
    d->event_count++;
}

int jr_button407_init(struct jr_button407 *d,
                      const struct jr_button407_ops *ops)
{
    if (!d || !ops || !ops->read_pressed || !ops->debounce_ms ||
        ops->long_press_ms <= ops->debounce_ms) return -1;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->active = 1;
    return 0;
}

int jr_button407_update(void *ctx, uint32_t now_ms)
{
    struct jr_button407 *d = ctx;
    if (!d || !d->active || !d->ops || !d->ops->read_pressed) return -1;
    int raw = d->ops->read_pressed(d->ops->ctx);
    if (raw < 0) {
        d->errors++;
        return -1;
    }
    raw = raw ? 1 : 0;
    if (raw == d->stable) {
        if (d->candidate_valid) d->bounces++;
        d->candidate_valid = 0;
    } else if (!d->candidate_valid) {
        d->candidate = raw;
        d->candidate_valid = 1;
        d->candidate_since = now_ms;
    } else if (d->candidate != raw) {
        d->bounces++;
        d->candidate = raw;
        d->candidate_since = now_ms;
    } else if ((uint32_t)(now_ms - d->candidate_since) >=
               d->ops->debounce_ms) {
        d->stable = raw;
        d->candidate_valid = 0;
        if (d->stable) {
            d->pressed_at = now_ms;
            d->long_fired = 0;
            d->presses++;
            push_event(d, JR_BUTTON407_PHASE_DOWN, now_ms);
        } else {
            d->releases++;
            if (!d->long_fired) {
                d->shorts++;
                push_event(d, JR_BUTTON407_PHASE_SHORT, now_ms);
                if (d->ops->short_press)
                    d->ops->short_press(d->ops->ctx);
            }
            push_event(d, JR_BUTTON407_PHASE_UP, now_ms);
        }
    }
    if (d->stable && !d->long_fired &&
        (uint32_t)(now_ms - d->pressed_at) >= d->ops->long_press_ms) {
        d->long_fired = 1;
        d->longs++;
        push_event(d, JR_BUTTON407_PHASE_LONG, now_ms);
        if (d->ops->long_press)
            d->ops->long_press(d->ops->ctx);
    }
    return 1;
}

int jr_button407_poll(void *ctx, struct jr_button407_event *events,
                      unsigned count)
{
    struct jr_button407 *d = ctx;
    if (!d || !d->active) return -1;
    if (!events && count) return -1;
    unsigned out = 0;
    while (out < count && d->event_count) {
        const struct jr_button407_event *src = &d->events[d->event_head];
        struct jr_button407_event *dst = &events[out++];
        dst->code = src->code;
        dst->phase = src->phase;
        dst->time_ms = src->time_ms;
        d->event_head++;
        if (d->event_head >= JR_BUTTON407_EVENT_QUEUE) d->event_head = 0;
        d->event_count--;
    }
    return (int)out;
}
