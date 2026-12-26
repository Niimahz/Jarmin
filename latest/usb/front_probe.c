#include "front_probe.h"
#include "radio_io_wire.h"

int jr_garmin_front_probe(const uint8_t *q,size_t len,uint8_t *r,size_t cap,size_t *used)
{
    if (!used) return -1;
    *used=0;
    if (!q || !r) return -1;
    if (len==JR_ATTACH_BYTES && jr_get(q)==JR_ATTACH_MAGIC && jr_get(q+4)) {
        if (cap<JR_SETUP_REPLY_BYTES) return -1;
        const uint8_t setup[8]={0x80,6,0,1,0,0,18,0};
        for (unsigned i=0;i<8;++i) {
            r[i]=q[i];
            r[8+i]=setup[i];
        }
        *used=JR_SETUP_REPLY_BYTES;
        return 0;
    }
    if (len!=JR_PROBE_BYTES || cap<JR_DECISION_BYTES ||
        jr_get(q)!=0x4a465031 || !jr_get(q+4)) return -1;
    const uint8_t *d=q+8;
    if (d[0]!=18 || d[1]!=1 || !d[17]) return -1;
    unsigned vid=d[8] | ((unsigned)d[9]<<8);
    unsigned pid=d[10] | ((unsigned)d[11]<<8);
    for (unsigned i=0;i<8;++i) r[i]=q[i];
    /* Apple mobile candidates still require a successful phone negotiation. */
    r[8]=(vid==0x05ac && pid>=0x1290 && pid<=0x12af)
        ? JR_FRONT_NEGOTIATE : JR_FRONT_STOCK;
    *used=JR_DECISION_BYTES;
    return 0;
}

