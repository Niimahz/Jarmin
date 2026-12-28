#ifndef JR_UART_TIMING_H
#define JR_UART_TIMING_H
#include <stddef.h>
#include <stdint.h>

/* Response-latency monitor for UART and SCIF commands. Commands whose response
 * exceeds the budget (or never arrives) are rejected with a named reason and
 * recorded in the JSON status report. */
enum jr_uart_channel {
    JR_UART_CHANNEL_UART=1,
    JR_UART_CHANNEL_SCIF
};

enum jr_uart_reason {
    JR_UART_REASON_NONE=0,
    JR_UART_REASON_LATE,
    JR_UART_REASON_NO_RESPONSE
};

enum { JR_UART_TIMING_MAX=64 };

struct jr_uart_timing_row {
    unsigned event;
    int channel;
    uint8_t command;
    uint32_t start_ms,response_ms,elapsed_ms,budget_ms;
    int accepted,reason;
};

struct jr_uart_timing {
    uint32_t budget_ms;
    unsigned events;
    struct jr_uart_timing_row rows[JR_UART_TIMING_MAX];
};

void jr_uart_timing_init(struct jr_uart_timing *, uint32_t budget_ms);
/* Records one command response. Returns 1 if accepted, 0 if rejected, -1 if
 * the observation is invalid. Elapsed time uses unsigned millisecond wrap. */
int jr_uart_timing_observe(struct jr_uart_timing *, int channel,
                           uint8_t command, uint32_t start_ms,
                           uint32_t response_ms, int responded);
const char *jr_uart_timing_channel_name(int channel);
const char *jr_uart_timing_reason_name(int reason);
int jr_uart_timing_json(const struct jr_uart_timing *, char *out, size_t cap);
#endif
