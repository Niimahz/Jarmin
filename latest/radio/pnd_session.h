#ifndef JR_PND_SESSION_H
#define JR_PND_SESSION_H
#include "pnd407.h"
/* Serialized worker. Fresh zeroed session only after detach/drain.
 * These functions validate a single simulated bidirectional layout.
 * The owner must reserve the controller and handle completion/drain. */
struct jr_pnd_session { uint32_t generation, sequence, state, tx, pending, irq_packet, epoch, consumed; };
/* Controller owner must pin this lease before configuring hardware and
 * through drain. A snapshot alone cannot provide exclusion. */
struct jr_irq_owner {
 uint32_t generation, pipe, device, exclusive, hub_mask, epoch;
 int (*read)(void *,uint32_t,unsigned,uint32_t *);
 void *context;
};
int jr_pnd_manager(const struct jr_irq_owner *,unsigned,int);
struct jr_oem_irq;
int jr_pnd_interrupt(struct jr_pnd_session *,struct jr_oem_irq *,const struct jr_irq_owner *,uint8_t *,size_t);
int jr_pnd_begin(struct jr_pnd_session *,uint32_t,const struct jr_irq_owner *,const uint16_t *,size_t,uint8_t *,size_t);
int jr_pnd_confirm(struct jr_pnd_session *,uint32_t,const uint8_t *,size_t);
/* A zero forward/interrupt result means wait for a cumulative ACK.
 * Keep unsent bulk data and retry it. No IRQ read is issued while full. */
int jr_pnd_credit(struct jr_pnd_session *,const uint8_t *,size_t);
int jr_pnd_forward(struct jr_pnd_session *,uint32_t,uint8_t *,size_t,const uint8_t *,size_t);
void jr_pnd_stop(struct jr_pnd_session *);
int jr_pnd_take_write(struct jr_pnd_session *,uint32_t,uint8_t *,size_t,const uint8_t *,size_t);
int jr_pnd_written(struct jr_pnd_session *,uint32_t,uint32_t,size_t,int);
int jr_pnd_forward_done(struct jr_pnd_session *,uint32_t,uint32_t,size_t,int);
#endif

