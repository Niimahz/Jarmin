#ifndef JR_FRONT_PROBE_H
#define JR_FRONT_PROBE_H
#include <stddef.h>
#include <stdint.h>
enum jr_front_route { JR_FRONT_WAIT=-1, JR_FRONT_STOCK=0, JR_FRONT_NEGOTIATE=1 };
enum { JR_ATTACH_MAGIC=0x4a464131, JR_ATTACH_BYTES=8, JR_SETUP_REPLY_BYTES=16 };
enum { JR_PROBE_BYTES=26, JR_DECISION_BYTES=9 };
/* Ordered synchronous exchange. Radio pins the physical attachment until
 * this worker returns. Receiver makes a pure decision, without claiming USB. */
typedef int (*jr_probe_exchange)(void *,const uint8_t *,size_t,uint8_t *,size_t,size_t *);
int jr_garmin_front_probe(const uint8_t *,size_t,uint8_t *,size_t,size_t *);
#endif

