#ifndef JR_WIRED_EVENTS_H
#define JR_WIRED_EVENTS_H
#include "r8_role.h"

/* Zero initialize per carrier session. Serialize these calls on each CPU.
 * On the radio, pass a coherent pair of attachment keys after enumeration
 * or detach. Retry the current pair on carrier recovery. Send returns zero
 * once the peer has accepted the complete snapshot, and may not retain it. */
struct jr_event_sender {
    struct jarmin_radio_source source;
    uint32_t acknowledged;
};
typedef int (*jr_event_send)(void *, const uint8_t *, size_t);
int jr_radio_publish(struct jr_event_sender *, const uint32_t [2],
                     jr_event_send, void *);

/* On Garmin, deliver and poll on the same worker. Poll periodically while a
 * role switch or restore is pending, even when enumeration stays unchanged. */
struct jr_event_worker {
    struct jarmin_radio_state received;
    uint8_t snapshot[JARMIN_RADIO_EVENT_SIZE];
    struct jr_dual_role role;
};
int jr_worker_receive(struct jr_event_worker *, const uint8_t *, size_t);
int jr_worker_poll(struct jr_event_worker *, uint32_t, uint32_t,
                   struct jr_r8 *, struct jr_run_result *);
struct jr_remote_role;
int jr_worker_poll_radio(struct jr_event_worker *, uint32_t, uint32_t,
                         struct jr_remote_role *, struct jr_run_result *);
#endif

