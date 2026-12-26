#include "wired_events.h"
#include "radio_io.h"

int jr_worker_poll_radio(struct jr_event_worker *worker, uint32_t now, uint32_t timeout,
                         struct jr_remote_role *radio, struct jr_run_result *result)
{
    if (!worker || !radio || !result) return JR_BAD_EVENT;
    if (!worker->received.serial) return JR_IDLE;
    return jr_dual_tick(&worker->role, worker->snapshot, sizeof(worker->snapshot),
                        now, timeout, &jr_remote_roles, radio, result);
}

