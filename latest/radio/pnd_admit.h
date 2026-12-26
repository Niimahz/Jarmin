#ifndef JR_ADMIT_H
#define JR_ADMIT_H
#include <stdint.h>
/* Serialized CPU0 adapter, supplied by a trusted dispatcher, never USB data.
 * Session remains active between requests. Clear ticket before OS enqueue.
 * On send failure retire the claim, never retry with the consumed ticket. */
struct jr_window { uint32_t active,worker,epoch,ticket,address,device,pipe; };
struct jr_post { uint32_t queue,op,worker,epoch,ticket,address,device,pipe,isolated; };
/* 0 pass unchanged, 1 consume reservation and pass, -1 refuse. */
int jr_admit(struct jr_window *,const struct jr_post *);
#endif

