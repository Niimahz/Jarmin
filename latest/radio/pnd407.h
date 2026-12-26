#ifndef JR_PND407_H
#define JR_PND407_H
#include "radio_io.h"
/* Lab only. No OEM registration for this message ID has been verified. */
enum { JR_RX_DEPTH=6, JR_RX_ACK=0x7e, JR_PND_TEST_ID=0x4a52, JR_PND_MAX=12+4+JR_HEADER+JR_CHUNK };
int jr_pnd_reply(uint8_t *,size_t,const uint8_t *,size_t,uint32_t,uint32_t);
int jr_pnd_accept(uint8_t *,size_t,const uint8_t *,size_t,uint32_t,uint32_t *);
int jr_pnd_request(uint8_t *,size_t,const uint8_t *,size_t,uint32_t,uint32_t);
#endif

