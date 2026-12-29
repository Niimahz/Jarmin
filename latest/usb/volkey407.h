#ifndef JR_VOLKEY407_H
#define JR_VOLKEY407_H
#include <stddef.h>
#include <stdint.h>

/* Production physical volume/mute key handler. Raw key samples are
 * debounced per key; a debounced press applies exactly one bounded output
 * change and held keys do not repeat. Read errors and invalid key masks leave
 * the current output untouched. */
enum {
    JR_VOLKEY407_UP = 1,
    JR_VOLKEY407_DOWN = 2,
    JR_VOLKEY407_MUTE = 4,
    JR_VOLKEY407_MASK_ALL = 7
};

enum jr_volkey407_key {
    JR_VOLKEY407_KEY_UP = 0,
    JR_VOLKEY407_KEY_DOWN = 1,
    JR_VOLKEY407_KEY_MUTE = 2,
    JR_VOLKEY407_KEYS = 3
};

struct jr_volkey407_ops {
    void *ctx;
    /* Raw key sample bitmask (UP/DOWN/MUTE) or -1 on read error. */
    int (*read_keys)(void *);
    /* Current persisted output: gain per-mille 1..1000, muted 0/1. 1 ok. */
    int (*get_output)(void *, unsigned *gain, int *muted);
    /* Persist and apply a valid output setting. 1 ok. */
    int (*apply_output)(void *, unsigned gain, int muted);
    uint32_t debounce_ms;
    unsigned step, min_gain, max_gain;
};

struct jr_volkey407 {
    const struct jr_volkey407_ops *ops;
    int active;
    int stable[JR_VOLKEY407_KEYS];
    int candidate[JR_VOLKEY407_KEYS];
    int candidate_valid[JR_VOLKEY407_KEYS];
    uint32_t candidate_since[JR_VOLKEY407_KEYS];
    unsigned actions[JR_VOLKEY407_KEYS];
    unsigned bounces, clamped, applied, errors;
    unsigned last_gain;
    int last_muted;
};

int jr_volkey407_init(struct jr_volkey407 *,
                      const struct jr_volkey407_ops *);
/* Sample raw keys at now_ms and apply one action per debounced press.
 * Returns 1 on a valid sample, -1 on input/read error. */
int jr_volkey407_update(struct jr_volkey407 *, uint32_t now_ms);
int jr_volkey407_last_gain(const struct jr_volkey407 *);
int jr_volkey407_last_muted(const struct jr_volkey407 *);
#endif
