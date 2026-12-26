#include "radio_events.h"
static void put(uint8_t *p, uint32_t x)
{
    p[0] = x >> 24; p[1] = x >> 16; p[2] = x >> 8; p[3] = x;
}
int jarmin_radio_snapshot(struct jarmin_radio_source *s, const uint32_t keys[2],
                          uint8_t out[JARMIN_RADIO_EVENT_SIZE])
{
    if (!s || !keys || !out) return -1;
    if (!s->state.serial || keys[0] != s->keys[0] || keys[1] != s->keys[1]) {
        if (s->state.serial == UINT32_MAX) return -1;
        ++s->state.serial;
        for (unsigned i = 0; i < 2; ++i) {
            if (keys[i] != s->keys[i]) {
                s->state.generation[i] = keys[i] ? s->state.serial : 0;
                s->keys[i] = keys[i];
            }
        }
    }
    put(out, 0x4a554501); /* JUE + version 1 */
    put(out + 4, s->state.serial);
    put(out + 8, s->state.generation[0]);
    put(out + 12, s->state.generation[1]);
    return 0;
}

#include "wired_events.h"
int jr_radio_publish(struct jr_event_sender *sender, const uint32_t keys[2],
                     jr_event_send send, void *context)
{
    uint8_t packet[JARMIN_RADIO_EVENT_SIZE];
    if (!sender || !send || jarmin_radio_snapshot(&sender->source, keys, packet))
        return -1;
    uint32_t serial = sender->source.state.serial;
    if (sender->acknowledged == serial) return 0;
    if (send(context, packet, sizeof(packet))) return -1;
    sender->acknowledged = serial;
    return 0;
}

