#ifndef JR_PIPE_BIND_H
#define JR_PIPE_BIND_H
#include "oem_irq.h"
/* Provider reports the three CPU0 channel results in OUT, IRQ, IN order.
 * All fields are host-order. Keep the configuration pinned while binding. */
struct jr_pipe_result { uint16_t status,config,packet; };
struct jr_pipe_set {
    uint32_t generation, device;
    struct jr_pipe_result channel[3];
};
int jr_bind_channels(struct jr_lease *,struct jr_oem_irq *,const struct jr_pipe_set *);
#endif

