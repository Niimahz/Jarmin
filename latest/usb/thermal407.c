#include "thermal407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int valid_ops(const struct jr_thermal407_ops *ops)
{
    if (!ops || !ops->read_temperature || !ops->read_time_ms ||
        !ops->on_critical || !ops->safe_shutdown) return 0;
    if (ops->warning_millic <= 0 ||
        ops->critical_millic <= ops->warning_millic) return 0;
    if (ops->hysteresis_millic <= 0) return 0;
    if (ops->hysteresis_millic >=
        ops->critical_millic - ops->warning_millic) return 0;
    if (ops->confirm_samples == 0 || ops->confirm_samples > 32) return 0;
    return 1;
}

int jr_thermal407_init(struct jr_thermal407 *t,
                       const struct jr_thermal407_ops *ops)
{
    if (!t || !valid_ops(ops)) return JR_THERMAL407_ERR_INPUT;
    clear_bytes(t, sizeof *t);
    t->ops = ops;
    t->active = 1;
    t->state = JR_THERMAL407_NORMAL;
    t->pending_target = JR_THERMAL407_NORMAL;
    return JR_THERMAL407_OK;
}

static void run_critical(struct jr_thermal407 *t)
{
    if (t->shutdown_latched) return;
    t->shutdown_latched = 1;
    if (!t->ops->on_critical(t->ops->ctx)) t->action_errors++;
    t->ops->safe_shutdown(t->ops->ctx);
    t->shutdowns++;
}

static int desired_state(const struct jr_thermal407 *t, int32_t temp)
{
    const struct jr_thermal407_ops *o = t->ops;
    if (t->state == JR_THERMAL407_NORMAL) {
        if (temp >= o->critical_millic) return JR_THERMAL407_CRITICAL;
        if (temp >= o->warning_millic) return JR_THERMAL407_WARNING;
        return JR_THERMAL407_NORMAL;
    }
    if (t->state == JR_THERMAL407_WARNING) {
        if (temp >= o->critical_millic) return JR_THERMAL407_CRITICAL;
        if (temp <= o->warning_millic - o->hysteresis_millic)
            return JR_THERMAL407_NORMAL;
        return JR_THERMAL407_WARNING;
    }
    if (temp <= o->critical_millic - o->hysteresis_millic)
        return JR_THERMAL407_WARNING;
    return JR_THERMAL407_CRITICAL;
}

int jr_thermal407_update(struct jr_thermal407 *t)
{
    if (!t || !t->active || !t->ops)
        return JR_THERMAL407_ERR_INPUT;
    const struct jr_thermal407_ops *o = t->ops;
    uint32_t now = o->read_time_ms(o->ctx);
    if (t->have_time && o->sample_interval_ms) {
        uint32_t elapsed = now - t->last_ms;
        if (elapsed < o->sample_interval_ms) return 0;
    }
    t->last_ms = now;
    t->have_time = 1;
    int32_t temp = 0;
    if (!o->read_temperature(o->ctx, &temp)) {
        t->sensor_errors++;
        t->fault = 1;
        t->pending = 0;
        t->pending_target = t->state;
        if (t->state == JR_THERMAL407_NORMAL) {
            t->state = JR_THERMAL407_WARNING;
            t->warnings++;
        }
        return JR_THERMAL407_ERR_SENSOR;
    }
    t->fault = 0;
    t->have_sample = 1;
    t->last_millic = temp;
    t->samples++;
    int desired = desired_state(t, temp);
    if (desired == t->state) {
        t->pending = 0;
        t->pending_target = t->state;
        return 1;
    }
    if (t->pending_target == desired) {
        if (t->pending < 0xffffffffu) t->pending++;
    } else {
        t->pending_target = desired;
        t->pending = 1;
    }
    if (t->pending < o->confirm_samples) return 1;
    int previous = t->state;
    t->state = desired;
    t->pending = 0;
    t->pending_target = desired;
    if (desired == JR_THERMAL407_CRITICAL) {
        t->criticals++;
        run_critical(t);
    } else if (desired == JR_THERMAL407_WARNING) {
        if (previous == JR_THERMAL407_CRITICAL) t->recoveries++;
        else t->warnings++;
    } else {
        t->recoveries++;
    }
    return 1;
}

int jr_thermal407_state(const struct jr_thermal407 *t)
{
    if (!t || !t->active) return JR_THERMAL407_NORMAL;
    return t->state;
}

int jr_thermal407_fault(const struct jr_thermal407 *t)
{
    if (!t || !t->active) return 0;
    return t->fault;
}

int jr_thermal407_temperature(const struct jr_thermal407 *t, int32_t *out)
{
    if (!t || !t->active || !t->have_sample || !out) return 0;
    *out = t->last_millic;
    return 1;
}
