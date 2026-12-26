#ifndef JR_RECEIVER_H
#define JR_RECEIVER_H
#include "pnd407.h"
/* ARM 4.07 lab ABI. Dedicated queue and pinned record supplied by the
 * platform. Caller serializes dispatch and supplies one live binding.
 * Unknown ownership or failed drop quarantines this context. Never retry
 * a quarantined descriptor. Output must be disjoint from context and RX. */
struct jr_descriptor { uint32_t handle,length,meta0,meta1; };

struct jr_frame407 { uint32_t length; uint8_t data[JR_HEADER+JR_CHUNK]; };
struct jr_receiver {
 uint8_t *(*lookup)(uint32_t);
 int (*pop)(void *,struct jr_descriptor *);
 uint32_t port,generation,last;
 uint8_t *pinned;
 uint32_t span;
 struct jr_descriptor item;
 uint32_t outstanding;
 /* Only resolve a known live handle held by the serialized caller. */
 uint32_t handle;
 uint8_t *(*resolve)(uint32_t);
 void (*drop)(uint8_t **,uint32_t *);
 uint8_t staged[JR_HEADER+JR_CHUNK];
 uint32_t dispatching,notified,count,epoch;
 int32_t result;
 uint32_t head,full;
 struct jr_frame407 fifo[JR_RX_DEPTH];
 uint32_t tx_generation,queued;
 int32_t tx_status;
};
/* Single serialized worker only. A positive result is a snapshot, not
 * a reservation. Never change generation on a live receiver. */
int jr_space407(const struct jr_receiver *,uint32_t);
int jr_bind407(struct jr_receiver *,uint32_t,uint8_t *,uint32_t);
int jr_receive407(struct jr_receiver *,uint8_t *,size_t);
/* Only for a trusted allocator-produced pair, under the RX producer lock. */
struct jr_rx_pair { uint32_t handle,length; };
int jr_enqueue407(uint32_t *,const struct jr_rx_pair *,struct jr_receiver *);
int jr_notify407(const uint8_t *,uint32_t,struct jr_receiver *);
int jr_forward407(const uint16_t *,uint32_t,uint32_t,struct jr_receiver *);
int jr_enable_tx407(struct jr_receiver *,uint32_t);
int jr_send407(struct jr_receiver *,const uint8_t *,uint32_t,uint32_t);
int jr_flush407(struct jr_receiver *,uint32_t,int);
int jr_credit407(const struct jr_receiver *,uint8_t *,size_t);
int jr_take407(struct jr_receiver *,uint8_t *,size_t,uint32_t);
#endif

