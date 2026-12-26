#ifndef JR_RPC_SEND_H
#define JR_RPC_SEND_H
#include <stdint.h>
#include <stddef.h>
/* Serialized provider. Keep the entire record pinned through confirmed drain.
 * No default channel, command, address or assumed ABI for live hardware. */
struct jr_rpc_tx {
 void *channel;
 uint32_t generation;
 int (*submit)(void *,const uint8_t *,size_t); /* 1 = completed synchronously */
 int (*idle)(void *,uint32_t); /* 1 = independently confirmed drained */
 unsigned state;
 uint8_t command;
 uint8_t frame[257];
};
int jr_rpc_send(void *,const uint8_t *,size_t);
int jr_rpc_retire(struct jr_rpc_tx *);
#endif

