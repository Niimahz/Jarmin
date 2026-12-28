#ifndef JR_CHAIN_HEALTH_H
#define JR_CHAIN_HEALTH_H
#include <stddef.h>
#include <stdint.h>

struct jr_manual_usb;
struct jr_pnd_session;

enum {
    JR_CHAIN_AUTH_NONE=0,
    JR_CHAIN_AUTH_PENDING,
    JR_CHAIN_AUTH_VERIFIED
};

enum { JR_CHAIN_MAX_ERRORS=8 };
enum { JR_CHAIN_MAX_RECOVERIES=8 };

struct jr_chain_error {
    int code;
    const char *source;
    const char *reason;
};

struct jr_chain_recovery {
    unsigned event;
    const char *target;
    const char *action;
    const char *reason;
};

struct jr_chain_health {
    int route;
    uint32_t key;
    const char *route_reason;
    int returning;
    int auth_state,authenticated,auth_pending;
    int pnd_state;
    uint32_t pnd_generation,pnd_epoch,pnd_sequence,pnd_consumed;
    uint32_t pnd_tx,pnd_pending,pnd_irq_packet;
    int startup_result;
    const char *startup_stage;
    const void *heap;
    size_t heap_size;
    int heap_aligned,heap_ok;
    unsigned error_count;
    struct jr_chain_error errors[JR_CHAIN_MAX_ERRORS];
    unsigned recovery_count;
    struct jr_chain_recovery recoveries[JR_CHAIN_MAX_RECOVERIES];
};

void jr_chain_health_init(struct jr_chain_health *);
/* Refresh the front/PND/startup/heap status. Keeps previously recorded errors
 * and appends automatically derived front/heap/startup errors. */
int jr_chain_health_collect(struct jr_chain_health *,
                            const struct jr_manual_usb *front,
                            const struct jr_pnd_session *pnd,
                            int startup_result, const char *startup_stage,
                            const void *heap, size_t heap_size);
int jr_chain_health_add_error(struct jr_chain_health *, int code,
                              const char *source, const char *reason);
int jr_chain_health_add_recovery(struct jr_chain_health *,
                                 const char *target, const char *action,
                                 const char *reason);
int jr_chain_health_json(const struct jr_chain_health *, char *out, size_t cap);
#endif
