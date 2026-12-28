#include "pnd_timing.h"
#include "pnd_session.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *pnd_state_name(int state)
{
    switch (state) {
    case 0: return "IDLE";
    case 1: return "WAITING";
    case 2: return "READY";
    case 3: return "CLOSED";
    case 4: return "PHONE_OUT";
    case 5: return "PND_OUT";
    case 6: return "IRQ_IN";
    case 7: return "PND_ACKED";
    default: return "UNKNOWN";
    }
}

void jr_pnd_timing_init(struct jr_pnd_timing *timing, uint32_t budget_ms)
{
    if (!timing) return;
    memset(timing,0,sizeof *timing);
    timing->budget_ms=budget_ms;
}

const char *jr_pnd_timing_direction_name(int direction)
{
    switch (direction) {
    case JR_PND_FRAME_OUT: return "pnd-out";
    case JR_PND_FRAME_PHONE_OUT: return "phone-out";
    default: return NULL;
    }
}

const char *jr_pnd_timing_reason_name(int reason)
{
    switch (reason) {
    case JR_PND_TIMING_NONE: return "none";
    case JR_PND_TIMING_LATE: return "late";
    case JR_PND_TIMING_NO_RESPONSE: return "no-response";
    default: return NULL;
    }
}

int jr_pnd_timing_observe(struct jr_pnd_timing *timing, int direction,
                          uint32_t sequence, size_t bytes, uint32_t start_ms,
                          uint32_t response_ms, int responded)
{
    if (!timing || !timing->budget_ms ||
        !jr_pnd_timing_direction_name(direction) ||
        timing->events>=JR_PND_TIMING_MAX) return -1;
    uint32_t elapsed=response_ms-start_ms;
    int accepted=0;
    int reason=JR_PND_TIMING_NONE;
    if (!responded) reason=JR_PND_TIMING_NO_RESPONSE;
    else if (elapsed>timing->budget_ms) reason=JR_PND_TIMING_LATE;
    else accepted=1;
    unsigned event=++timing->events;
    struct jr_pnd_timing_row *row=&timing->rows[event-1];
    row->event=event;
    row->direction=direction;
    row->sequence=sequence;
    row->bytes=bytes;
    row->start_ms=start_ms;
    row->response_ms=response_ms;
    row->elapsed_ms=elapsed;
    row->budget_ms=timing->budget_ms;
    row->accepted=accepted;
    row->reason=reason;
    return accepted;
}

static int append(char *out, size_t cap, size_t *used, const char *fmt, ...)
{
    if (*used>=cap) return -1;
    va_list ap;
    va_start(ap,fmt);
    int n=vsnprintf(out+*used,cap-*used,fmt,ap);
    va_end(ap);
    if (n<0 || (size_t)n>=cap-*used) return -1;
    *used+=(size_t)n;
    return 0;
}

int jr_pnd_timing_json(const struct jr_pnd_timing *timing,
                       const struct jr_pnd_session *session, char *out,
                       size_t cap)
{
    if (!timing || !out || !cap) return -1;
    int state=session ? (int)session->state : 0;
    uint32_t generation=session ? session->generation : 0;
    uint32_t epoch=session ? session->epoch : 0;
    uint32_t sequence=session ? session->sequence : 0;
    uint32_t consumed=session ? session->consumed : 0;
    uint32_t tx=session ? session->tx : 0;
    uint32_t pending=session ? session->pending : 0;
    uint32_t irq_packet=session ? session->irq_packet : 0;
    size_t used=0;
    if (append(out,cap,&used,
               "{\"budget_ms\":%u,\"pnd_session\":{\"state\":\"%s\","
               "\"state_code\":%d,\"generation\":%u,\"epoch\":%u,"
               "\"sequence\":%u,\"consumed\":%u,\"tx\":%u,\"pending\":%u,"
               "\"irq_packet\":%u},\"frames\":[",
               (unsigned)timing->budget_ms,pnd_state_name(state),state,
               (unsigned)generation,(unsigned)epoch,(unsigned)sequence,
               (unsigned)consumed,(unsigned)tx,(unsigned)pending,
               (unsigned)irq_packet)<0) return -1;
    for (unsigned i=0;i<timing->events;i++) {
        const struct jr_pnd_timing_row *row=&timing->rows[i];
        const char *direction=jr_pnd_timing_direction_name(row->direction);
        const char *reason=jr_pnd_timing_reason_name(row->reason);
        if (!direction || !reason) return -1;
        if (append(out,cap,&used,
                   "%s{\"event\":%u,\"direction\":\"%s\",\"sequence\":%u,"
                   "\"bytes\":%lu,\"start_ms\":%u,\"response_ms\":%u,"
                   "\"elapsed_ms\":%u,\"budget_ms\":%u,\"accepted\":%s,"
                   "\"reason\":\"%s\"}",
                   i ? "," : "",row->event,direction,
                   (unsigned)row->sequence,(unsigned long)row->bytes,
                   (unsigned)row->start_ms,(unsigned)row->response_ms,
                   (unsigned)row->elapsed_ms,(unsigned)row->budget_ms,
                   row->accepted ? "true" : "false",reason)<0)
            return -1;
    }
    if (append(out,cap,&used,"]}")<0) return -1;
    return (int)used;
}
