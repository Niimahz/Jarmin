#include "radio_events.h"
static uint32_t get(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}
int jarmin_radio_decode(struct jarmin_radio_state *last, const uint8_t *p, size_t length)
{
    if (!last || !p || length != JARMIN_RADIO_EVENT_SIZE || get(p) != 0x4a554501)
        return -1;
    struct jarmin_radio_state next = { get(p + 4), { get(p + 8), get(p + 12) } };
    if (!next.serial || next.serial < last->serial) return -1;
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t gen = next.generation[i];
        if (gen > next.serial ||
            (next.serial == last->serial && gen != last->generation[i]) ||
            (gen && gen != last->generation[i] && gen <= last->serial)) return -1;
    }
    *last = next; /* A delayed older snapshot cannot undo even a failed resolve. */
    return 0;
}

