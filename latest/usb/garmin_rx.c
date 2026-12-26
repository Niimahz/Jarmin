#include "garmin_rx.h"
#include "radio_io_wire.h"
/* Garmin record header is little endian. Jarmin payload is network order. */
int jr_garmin_receive(void *ctx,uint8_t *dst,size_t cap,size_t *used){
 struct jr_garmin_inbox *q=ctx;
 if(!used)return -1;
 *used=0;
 if(!q || !q->available)return -1;
 uint32_t size=q->available;
 q->available=0;
 const uint8_t *h=q->record,*p=h+8;
 if(!dst || !q->generation || !q->command || q->command>255 ||
    size<21 || size>sizeof q->record || h[0]!=q->command ||
    h[1] || h[2] || h[3] || h[5] || h[6] || h[7] || h[4]!=size-8 ||
    h[4]>cap || jr_get(p)!=q->generation || p[8]!=1)return -1;
 for(unsigned i=0;i<h[4];i++)dst[i]=p[i];
 *used=h[4];
 return 0;
}

