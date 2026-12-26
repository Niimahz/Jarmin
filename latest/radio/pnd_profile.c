#include "front_bind.h"
/* Conservative compatibility check for the tested single-interface layout.
 * Not a device identity check. Never authorizes binding to an OEM channel. */
int jr_channel_profile(const uint8_t *d,size_t len,struct jr_channels *result)
{
    struct jarmin_usb_candidate a;
    if (!result || jarmin_usb_candidates(d,len,&a,1)!=1 || d[4]!=1 || !d[5] ||
        a.interface_number || a.alternate) return -1;
    unsigned interfaces=0;
    uint8_t interrupt=0; unsigned max_packet=0;
    for(size_t i=9;i<len;i+=d[i]){
        if(d[i+1]==4 && (++interfaces>1 || d[i+5]!=255 || d[i+4]!=3))return -1;
        if(d[i+1]==5 && (d[i+3]&3)==3){
            unsigned packet=d[i+4]+256u*d[i+5];
            if(interrupt || !(d[i+2]&128) || (!packet || packet>512) || !d[i+6])return -1;
            interrupt=d[i+2]; max_packet=packet;
        }
    }
    if(!interrupt || interfaces!=1)return -1;
    result->irq_packet=(uint16_t)max_packet; result->tx=a.bulk_out; result->irq=interrupt; result->rx=a.bulk_in;
    return 0;
}

