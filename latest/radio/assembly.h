#ifndef JR_ASSEMBLY_H
#define JR_ASSEMBLY_H
#include "packet_link.h"
/* Serialized input. On error or deadline expiry discard the entire link. */
struct jr_assembly {
    uint8_t frames[3][255];
    unsigned size[3],count,next,total;
};
int jr_collect(struct jr_assembly *,struct jr_link *,const uint8_t *,size_t);
int jr_take(struct jr_assembly *,uint8_t *,size_t,size_t *);
void jr_expire_partial(struct jr_assembly *,struct jr_link *);
#endif

