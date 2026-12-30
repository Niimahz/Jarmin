#include "front_bluetooth.h"
#include "early_usb.h"

static int same_state(const struct jr_bluetooth_state *a,
                      const struct jr_bluetooth_state *b)
{
    return a->enabled==b->enabled && a->connected==b->connected &&
        a->profile==b->profile;
}

void jr_front_bluetooth_init(struct jr_front_bluetooth *bt,
                             struct jr_bluetooth_state initial)
{
    if (!bt) return;
    bt->initial=initial;
    bt->current=initial;
    bt->stage=JR_BLUETOOTH_STOCK;
    bt->entries=bt->guards=bt->restores=0;
}

void jr_front_bluetooth_update(struct jr_front_bluetooth *bt,
                               struct jr_bluetooth_state current)
{
    if (bt) bt->current=current;
}

int jr_front_bluetooth_sync(struct jr_front_bluetooth *bt,
                            const struct jr_manual_usb *mode, uint32_t key)
{
    if (!bt || !mode) return -1;
    unsigned slot=mode->dashboard ? 0u : 1u;
    int active=key && mode->attachment==key &&
        mode->route==JR_FRONT_CARPLAY && !mode->returning &&
        mode->armed && mode->sender.source.keys[slot]==key &&
        mode->sender.source.state.generation[slot] &&
        mode->sender.acknowledged==mode->sender.source.state.serial;
    if (active) {
        if (bt->stage!=JR_BLUETOOTH_CARPLAY) {
            bt->stage=JR_BLUETOOTH_CARPLAY;
            bt->entries++;
        }
        if (!same_state(&bt->current,&bt->initial)) {
            bt->current=bt->initial;
            bt->guards++;
        }
        return 1;
    }
    if (bt->stage==JR_BLUETOOTH_CARPLAY) {
        if (mode->route==JR_FRONT_STOCK) {
            bt->stage=JR_BLUETOOTH_STOCK;
            bt->current=bt->initial;
            bt->restores++;
        } else {
            bt->stage=JR_BLUETOOTH_FALLBACK;
            if (!same_state(&bt->current,&bt->initial)) {
                bt->current=bt->initial;
                bt->guards++;
            }
        }
        return 0;
    }
    if (bt->stage==JR_BLUETOOTH_FALLBACK) {
        if (!same_state(&bt->current,&bt->initial)) {
            bt->current=bt->initial;
            bt->guards++;
        }
        if (mode->route==JR_FRONT_STOCK) {
            bt->stage=JR_BLUETOOTH_STOCK;
            bt->restores++;
        }
        return 0;
    }
    if (!same_state(&bt->current,&bt->initial)) {
        bt->current=bt->initial;
        bt->guards++;
    }
    return 0;
}
