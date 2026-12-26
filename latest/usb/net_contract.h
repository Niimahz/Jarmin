#ifndef RHB_NET_CONTRACT_H
#define RHB_NET_CONTRACT_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Contract only: no hardware driver. Handles are opaque non-null pointers.
 * Provider/context must outlive adapters; close/stop must wake blocked calls,
 * release must be safe after stop; calls must be synchronized by provider.
 * All status functions: 1 success, 0 failure. Reads: >0 bytes, 0 timeout, -1 failure.
 */
struct rhb_net {
 void *ctx;
 void *(*tcp_listen)(void*,const char*,uint16_t,uint16_t*);
 void *(*tcp_accept)(void*,void*,int);
 int (*tcp_read)(void*,void*,uint8_t*,size_t,int);
 int (*tcp_write)(void*,void*,const uint8_t*,size_t);
 void (*tcp_stop)(void*,void*);
 void (*tcp_close)(void*,void*);
 void *(*udp_bind)(void*,uint16_t,uint16_t*);
 int (*udp_recv)(void*,void*,uint8_t*,size_t,int);
 int (*udp_reply)(void*,void*,const uint8_t*,size_t);
 void (*udp_close)(void*,void*);
};
/* A legitimate accessory identity only. No synthetic identity or key extraction.
 * Certificate callback copies into caller's bounded buffer and returns bytes.
 * Sign callback succeeds only for a real authorized provider; raw 64-byte ECDSA signature.
 */
struct rhb_identity {
 void *ctx;
 int (*protocol_major)(void*); /* 3 required by this AllPlay adapter */
 size_t (*certificate)(void*,uint8_t*,size_t);
 int (*sign_digest)(void*,const uint8_t[32],uint8_t[64]);
};
#ifdef __cplusplus
}
#endif
#endif

