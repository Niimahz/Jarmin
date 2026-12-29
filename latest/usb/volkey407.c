#include "volkey407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

int jr_volkey407_init(struct jr_volkey407 *k,
                      const struct jr_volkey407_ops *ops)
{
    if (!k || !ops || !ops->read_keys || !ops->get_output ||
        !ops->apply_output || !ops->debounce_ms || !ops->step ||
        ops->step > 1000 || !ops->min_gain || ops->min_gain > 1000 ||
        !ops->max_gain || ops->max_gain > 1000 ||
        ops->min_gain > ops->max_gain) return -1;
    clear_bytes(k, sizeof *k);
    k->ops = ops;
    k->active = 1;
    k->last_gain = ops->min_gain;
    return 0;
}

static int key_action(struct jr_volkey407 *k, int key)
{
    const struct jr_volkey407_ops *o = k->ops;
    unsigned gain = 0;
    int muted = 0;
    if (!o->get_output(o->ctx, &gain, &muted) || gain < 1 || gain > 1000 ||
        (muted != 0 && muted != 1)) {
        k->errors++;
        return 0;
    }
    k->last_gain = gain;
    k->last_muted = muted;
    unsigned next_gain = gain;
    int next_muted = muted;
    if (key == JR_VOLKEY407_KEY_UP) {
        if (gain >= o->max_gain) {
            k->clamped++;
        } else {
            next_gain = gain + o->step;
            if (next_gain > o->max_gain || next_gain < gain)
                next_gain = o->max_gain;
        }
    } else if (key == JR_VOLKEY407_KEY_DOWN) {
        if (gain <= o->min_gain) {
            k->clamped++;
        } else {
            next_gain = gain > o->step ? gain - o->step : 0;
            if (next_gain < o->min_gain) next_gain = o->min_gain;
        }
    } else {
        next_muted = muted ? 0 : 1;
    }
    if (next_gain < o->min_gain) next_gain = o->min_gain;
    if (next_gain > o->max_gain) next_gain = o->max_gain;
    if (next_gain == gain && next_muted == muted) return 0;
    if (!o->apply_output(o->ctx, next_gain, next_muted)) {
        k->errors++;
        return 0;
    }
    k->last_gain = next_gain;
    k->last_muted = next_muted;
    k->applied++;
    k->actions[key]++;
    return 1;
}

int jr_volkey407_update(struct jr_volkey407 *k, uint32_t now_ms)
{
    if (!k || !k->active || !k->ops || !k->ops->read_keys) return -1;
    int mask = k->ops->read_keys(k->ops->ctx);
    if (mask < 0 || mask > JR_VOLKEY407_MASK_ALL) {
        k->errors++;
        return -1;
    }
    for (unsigned key = 0; key < JR_VOLKEY407_KEYS; key++) {
        int raw = (mask & (1 << key)) ? 1 : 0;
        if (raw == k->stable[key]) {
            if (k->candidate_valid[key]) k->bounces++;
            k->candidate_valid[key] = 0;
        } else if (!k->candidate_valid[key]) {
            k->candidate[key] = raw;
            k->candidate_valid[key] = 1;
            k->candidate_since[key] = now_ms;
        } else if (k->candidate[key] != raw) {
            k->bounces++;
            k->candidate[key] = raw;
            k->candidate_since[key] = now_ms;
        } else if ((uint32_t)(now_ms - k->candidate_since[key]) >=
                   k->ops->debounce_ms) {
            k->stable[key] = raw;
            k->candidate_valid[key] = 0;
            if (k->stable[key]) (void)key_action(k, (int)key);
        }
    }
    return 1;
}

int jr_volkey407_last_gain(const struct jr_volkey407 *k)
{
    return k && k->active ? (int)k->last_gain : 0;
}

int jr_volkey407_last_muted(const struct jr_volkey407 *k)
{
    return k && k->active ? k->last_muted : 0;
}
