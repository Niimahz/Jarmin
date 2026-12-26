#ifndef JR_PND_CLAIM_H
#define JR_PND_CLAIM_H
#include "pnd_session.h"
#include "pnd_admit.h"
/* One serialized worker per client. Clients share ONE private FIFO with
 * one persistent token. Do not borrow any live OEM mailbox or IRQ context.
 * Platform must exclude nonparticipants and confirm previous drain first. */
typedef int (*jr_token_io)(void *,unsigned,uint32_t *);
struct jr_claim {
 struct jr_irq_owner owner;
 jr_token_io io;
 void *queue;
 uint32_t token,packet,next,pending,state;
 struct jr_window window;
};
int jr_claim_start(struct jr_claim *,jr_token_io,void *,uint32_t,
                   const struct jr_irq_owner *,unsigned);
int jr_claim_submit(struct jr_claim *,uint32_t,uint32_t,unsigned,unsigned,uint32_t,uint32_t,uint32_t *);
int jr_claim_complete(struct jr_claim *,uint32_t,uint32_t,uint32_t,int);
int jr_claim_release(struct jr_claim *,uint32_t,uint32_t,int);
#endif

