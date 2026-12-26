#ifndef JR_GARMIN_TX_H
#define JR_GARMIN_TX_H
#include "garmin_rx.h"
/* Serialized lab link. The stock encoder has no confirmed success result.
 * A provider must independently confirm completion before returning 0. */
struct jr_garmin_link {
 struct jr_garmin_inbox inbox;
 unsigned port;
 void (*encode)(unsigned,const uint8_t *,unsigned,unsigned);
 int (*complete)(void *,const uint8_t *,size_t);
 unsigned busy;
 unsigned count,next;
 struct jr_garmin_inbox replies[3];
};
int jr_garmin_send(void *,const uint8_t *,size_t);
int jr_garmin_next(void *,uint8_t *,size_t,size_t *);
#endif

