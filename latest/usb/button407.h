#ifndef JR_BUTTON407_H
#define JR_BUTTON407_H
#include <stddef.h>
#include <stdint.h>

/* Production physical OEM/rear-camera key handler. Raw key samples are
 * debounced, a short press is classified on debounced release and a long
 * press fires once at the hold threshold; release edges after a long press
 * and repeated held samples do not generate extra actions. Each debounced
 * edge or classified action is queued as an event with a fixed code and
 * phase for the upper layer. */
enum { JR_BUTTON407_CODE_OEM = 1 };
enum {
    JR_BUTTON407_PHASE_DOWN = 1,
    JR_BUTTON407_PHASE_SHORT = 2,
    JR_BUTTON407_PHASE_LONG = 3,
    JR_BUTTON407_PHASE_UP = 4
};
enum { JR_BUTTON407_EVENT_QUEUE = 8 };

struct jr_button407_event {
    unsigned code, phase;
    uint32_t time_ms;
};

struct jr_button407_ops {
    void *ctx;
    /* 1 pressed, 0 released, -1 on input error. */
    int (*read_pressed)(void *);
    void (*short_press)(void *);
    void (*long_press)(void *);
    uint32_t debounce_ms;
    uint32_t long_press_ms;
};

struct jr_button407 {
    const struct jr_button407_ops *ops;
    int active, stable, candidate_valid, candidate, long_fired;
    uint32_t candidate_since, pressed_at;
    struct jr_button407_event events[JR_BUTTON407_EVENT_QUEUE];
    unsigned event_head, event_count;
    unsigned presses, shorts, longs, releases, bounces, dropped, errors;
};

int jr_button407_init(struct jr_button407 *,
                      const struct jr_button407_ops *);
/* Sample the raw key at now_ms and update debounce/classification. Returns
 * 1 on a successful sample, -1 on invalid input or a read error. */
int jr_button407_update(void *, uint32_t now_ms);
/* Drain queued key events. Returns number written or -1 on invalid input. */
int jr_button407_poll(void *, struct jr_button407_event *, unsigned count);
#endif
