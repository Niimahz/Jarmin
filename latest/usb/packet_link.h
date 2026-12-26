#ifndef JR_PACKET_LINK_H
#define JR_PACKET_LINK_H
#include "radio_io.h"
/* Serialized link. A provider must supply an exclusive ordered payload channel,
 * stripping the OEM envelope. No assumed service ID. No retransmission. */
struct jr_link {
    uint32_t generation, sequence;
    int fenced;
    void *context;
    int (*send)(void *,const uint8_t *,size_t);
    int (*receive)(void *,uint8_t *,size_t,size_t *);
    uint8_t scratch[JR_HEADER+JR_CHUNK];
};
int jr_packet_exchange(void *,const uint8_t *,size_t,uint8_t *,size_t,size_t *);
int jr_packet_serve(struct jr_link *,struct jr_lease *);
#endif

