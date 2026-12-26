#include "ep0_descriptor.h"

static unsigned le16(const uint8_t *p)
{
    return p[0] | ((unsigned)p[1] << 8);
}

static int valid(const struct jr_descriptor *d)
{
    const uint8_t *p=d->bytes;
    if (!p || d->length<2 || d->length>65535 || p[0]<2 || p[0]>d->length)
        return 0;
    switch (p[1]) {
    case 1:
        return !d->index && !d->lang && p[0]==18 && d->length==18;
    case 6:
        return !d->index && !d->lang && p[0]==10 && d->length==10;
    case 3:
        return p[0]==d->length && !(p[0]&1) &&
               (d->index ? d->lang!=0 : !d->lang && p[0]>=4);
    case 2:
    case 7:
        if (d->lang || p[0]!=9 || le16(p+2)!=d->length) return 0;
        for (size_t i=9;i<d->length;i+=p[i])
            if (d->length-i<2 || p[i]<2 || p[i]>d->length-i) return 0;
        return 1;
    default:
        return 0;
    }
}

int jr_ep0_descriptor(const struct jr_descriptor_set *set,const uint8_t q[8],
                      unsigned max_packet,struct jr_descriptor_reply *reply)
{
    if (!q || !reply) return -1;
    reply->bytes=NULL;
    reply->length=0;
    reply->trailing_zlp=0;
    if (q[0]!=0x80 || q[1]!=6) return 0;
    unsigned type=q[3], index=q[2], lang=le16(q+4), requested=le16(q+6);
    if (type!=1 && type!=2 && type!=3 && type!=6 && type!=7) return 0;
    if (!set || !set->entries || (max_packet!=8 && max_packet!=16 &&
        max_packet!=32 && max_packet!=64)) return -1;
    const struct jr_descriptor *found=NULL;
    for (size_t i=0;i<set->count;i++) {
        const struct jr_descriptor *d=&set->entries[i];
        if (!valid(d)) return -1;
        if (d->bytes[1]!=type || d->index!=index || d->lang!=lang) continue;
        if (found) return -1;
        found=d;
    }
    if (!found) return -1;
    reply->bytes=found->bytes;
    reply->length=found->length<requested ? found->length : requested;
    reply->trailing_zlp=reply->length<requested && reply->length%max_packet==0;
    return 1;
}

