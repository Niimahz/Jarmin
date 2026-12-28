#ifndef JR_PND_TIMING_H
#define JR_PND_TIMING_H
#include <stddef.h>
#include <stdint.h>

struct jr_pnd_session;

enum jr_pnd_frame_direction {
    JR_PND_FRAME_OUT=1,
    JR_PND_FRAME_PHONE_OUT
};

enum jr_pnd_timing_reason {
    JR_PND_TIMING_NONE=0,
    JR_PND_TIMING_LATE,
    JR_PND_TIMING_NO_RESPONSE
};

enum { JR_PND_TIMING_MAX=64 };

struct jr_pnd_timing_row {
    unsigned event;
    int direction;
    uint32_t sequence;
    size_t bytes;
    uint32_t start_ms,response_ms,elapsed_ms,budget_ms;
    int accepted,reason;
};

struct jr_pnd_timing {
    uint32_t budget_ms;
    unsigned events;
    struct jr_pnd_timing_row rows[JR_PND_TIMING_MAX];
};

void jr_pnd_timing_init(struct jr_pnd_timing *, uint32_t budget_ms);
/* Measure one PND frame round trip. Accepted=1 when the response arrives
 * within budget; late/no-response frames are rejected with a named reason. */
int jr_pnd_timing_observe(struct jr_pnd_timing *, int direction,
                          uint32_t sequence, size_t bytes, uint32_t start_ms,
                          uint32_t response_ms, int responded);
const char *jr_pnd_timing_direction_name(int direction);
const char *jr_pnd_timing_reason_name(int reason);
/* JSON report of frame timings placed alongside the current PND session. */
int jr_pnd_timing_json(const struct jr_pnd_timing *,
                       const struct jr_pnd_session *, char *out, size_t cap);
#endif
