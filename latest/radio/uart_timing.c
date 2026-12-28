#include "uart_timing.h"
#include <stdio.h>
#include <string.h>

void jr_uart_timing_init(struct jr_uart_timing *timing, uint32_t budget_ms)
{
    if (!timing) return;
    memset(timing,0,sizeof *timing);
    timing->budget_ms=budget_ms;
}

const char *jr_uart_timing_channel_name(int channel)
{
    switch (channel) {
    case JR_UART_CHANNEL_UART: return "uart";
    case JR_UART_CHANNEL_SCIF: return "scif";
    default: return NULL;
    }
}

const char *jr_uart_timing_reason_name(int reason)
{
    switch (reason) {
    case JR_UART_REASON_NONE: return "none";
    case JR_UART_REASON_LATE: return "late";
    case JR_UART_REASON_NO_RESPONSE: return "no-response";
    default: return NULL;
    }
}

int jr_uart_timing_observe(struct jr_uart_timing *timing, int channel,
                           uint8_t command, uint32_t start_ms,
                           uint32_t response_ms, int responded)
{
    if (!timing || !timing->budget_ms ||
        !jr_uart_timing_channel_name(channel) ||
        timing->events>=JR_UART_TIMING_MAX) return -1;
    uint32_t elapsed=response_ms-start_ms;
    int accepted=0;
    int reason=JR_UART_REASON_NONE;
    if (!responded) reason=JR_UART_REASON_NO_RESPONSE;
    else if (elapsed>timing->budget_ms) reason=JR_UART_REASON_LATE;
    else accepted=1;
    unsigned event=++timing->events;
    struct jr_uart_timing_row *row=&timing->rows[event-1];
    row->event=event;
    row->channel=channel;
    row->command=command;
    row->start_ms=start_ms;
    row->response_ms=response_ms;
    row->elapsed_ms=elapsed;
    row->budget_ms=timing->budget_ms;
    row->accepted=accepted;
    row->reason=reason;
    return accepted;
}

int jr_uart_timing_json(const struct jr_uart_timing *timing, char *out,
                        size_t cap)
{
    if (!timing || !out || !cap) return -1;
    size_t used=0;
    int n=snprintf(out,cap,"{\"budget_ms\":%u,\"commands\":[",
                   (unsigned)timing->budget_ms);
    if (n<0 || (size_t)n>=cap) return -1;
    used=(size_t)n;
    for (unsigned i=0;i<timing->events;i++) {
        const struct jr_uart_timing_row *row=&timing->rows[i];
        const char *channel=jr_uart_timing_channel_name(row->channel);
        const char *reason=jr_uart_timing_reason_name(row->reason);
        if (!channel || !reason || used>=cap) return -1;
        n=snprintf(out+used,cap-used,
                   "%s{\"event\":%u,\"channel\":\"%s\",\"command\":%u,"
                   "\"start_ms\":%u,\"response_ms\":%u,\"elapsed_ms\":%u,"
                   "\"budget_ms\":%u,\"accepted\":%s,\"reason\":\"%s\"}",
                   i ? "," : "",row->event,channel,(unsigned)row->command,
                   (unsigned)row->start_ms,(unsigned)row->response_ms,
                   (unsigned)row->elapsed_ms,(unsigned)row->budget_ms,
                   row->accepted ? "true" : "false",reason);
        if (n<0 || (size_t)n>=cap-used) return -1;
        used+=(size_t)n;
    }
    if (used>=cap) return -1;
    n=snprintf(out+used,cap-used,"]}");
    if (n<0 || (size_t)n>=cap-used) return -1;
    used+=(size_t)n;
    return (int)used;
}
