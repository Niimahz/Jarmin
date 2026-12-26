#include "r8_role.h"
/* Serialized Garmin session-worker entry. The board supplies the latest
 * OEM snapshot, monotonic clock and live R8/EP0 services. */
int jr_wired_worker_tick(struct jr_dual_role *worker,const uint8_t *snapshot,
                         size_t length,uint32_t now,uint32_t timeout,
                         struct jr_r8 *board,struct jr_run_result *result)
{
    if (!board || !board->host || !board->arm_ep0 || !board->descriptors)
        return JR_BAD_EVENT;
    return jr_dual_tick(worker,snapshot,length,now,timeout,&jr_r8_roles,board,result);
}

#include "wired_events.h"
int jr_worker_receive(struct jr_event_worker *worker, const uint8_t *event, size_t length)
{
    if (!worker || jarmin_radio_decode(&worker->received, event, length))
        return -1;
    for (size_t i = 0; i < sizeof(worker->snapshot); ++i)
        worker->snapshot[i] = event[i];
    return 0;
}

int jr_worker_poll(struct jr_event_worker *worker, uint32_t now, uint32_t timeout,
                   struct jr_r8 *board, struct jr_run_result *result)
{
    if (!worker) return JR_BAD_EVENT;
    if (!worker->received.serial) return JR_IDLE;
    return jr_wired_worker_tick(&worker->role, worker->snapshot, sizeof(worker->snapshot),
                                now, timeout, board, result);
}

