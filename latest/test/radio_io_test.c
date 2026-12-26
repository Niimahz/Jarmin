#include "../usb/radio_io.h"
#include <assert.h>
#include <string.h>

struct fixture {
    struct jr_lease lease;
    unsigned claims, releases, writes, reads;
    int lose_reply;
};
static int claim(void *ctx,uint8_t iface,uint8_t alt)
{
    assert(iface==2 && alt==1);
    ++((struct fixture *)ctx)->claims;
    return 0;
}
static int release(void *ctx,uint8_t iface)
{
    assert(iface==2);
    ++((struct fixture *)ctx)->releases;
    return 0;
}
static int write_bulk(void *ctx,uint8_t ep,void *buf,size_t size,size_t *done)
{
    assert(ep==2 && size==512 && !memcmp(buf,"from phone worker",17));
    ++((struct fixture *)ctx)->writes;
    *done=23;
    return 0;
}
static int read_bulk(void *ctx,uint8_t ep,void *buf,size_t size,int timeout,size_t *done)
{
    assert(ep==0x81 && size==512 && timeout==250);
    ++((struct fixture *)ctx)->reads;
    memcpy(buf,"receiver",8);
    *done=8;
    return 0;
}
static int exchange(void *ctx,const uint8_t *q,size_t len,uint8_t *r,size_t cap,size_t *n)
{
    struct fixture *f=ctx;
    uint8_t request[JR_HEADER+JR_CHUNK];
    assert(len<=sizeof(request));
    memcpy(request,q,len);
    int rc=jr_dispatch(&f->lease,request,len,r,cap,n);
    return f->lose_reply ? -1 : rc;
}
int main(void)
{
    const struct jarmin_usb_port_ops driver={{claim,release,write_bulk},read_bulk};
    struct fixture f={.lease={.port={.generation=3,.iface=2,.alternate=1,.ops=&driver},
                              .slot=1,.ep_in=0x81,.ep_out=2}};
    f.lease.port.ctx=&f;
    struct jr_proxy p={.generation=3,.slot=1,.channel=&f,.exchange=exchange};
    const struct jarmin_usb_port_ops *ops=&jr_proxy_ops;
    uint8_t buf[800]="from phone worker";
    size_t n=99;
    assert(ops->session.claim(&p,2,1)==0 && f.claims==1);
    assert(ops->session.bulk(&p,2,buf,sizeof(buf),&n)==0 && n==23);
    assert(ops->bulk_read(&p,0x81,buf,sizeof(buf),250,&n)==0 && n==8 && !memcmp(buf,"receiver",8));
    assert(ops->bulk_read(&p,0x82,buf,sizeof(buf),250,&n)<0 && n==0 && f.reads==1);
    ++p.generation;
    assert(ops->bulk_read(&p,0x81,buf,sizeof(buf),250,&n)<0 && n==0 && f.reads==1);
    --p.generation;
    assert(ops->session.release(&p,2)==0 && f.releases==1);
    assert(ops->session.claim(&p,2,1)==0);
    memcpy(buf,"from phone worker",17);
    f.lose_reply=1;
    assert(ops->session.bulk(&p,2,buf,sizeof(buf),&n)<0 && p.fenced && f.writes==2);
    assert(ops->session.bulk(&p,2,buf,sizeof(buf),&n)<0 && f.writes==2);
}

