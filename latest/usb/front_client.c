#include "front_client.h"
static int live(struct jr_front_client *c)
{
    return c && !c->failed && c->link && !c->link->fenced && !c->proxy.fenced &&
        c->session.state==1 && c->generation && c->generation==c->link->generation;
}
int jr_front_open(struct jr_front_client *c,const struct jr_front_config *a)
{
    if(!c || c->generation || c->failed || !a || !a->link || !a->generation ||
        a->generation!=a->link->generation || a->link->sequence || a->link->fenced ||
        !a->link->send || !a->link->receive)return -1;
    c->link=a->link;
    c->proxy.generation=c->generation=a->generation;
    c->proxy.slot=1;c->proxy.channel=a->link;c->proxy.exchange=jr_packet_exchange;
    if(jarmin_usb_open(&c->session,&jr_proxy_ops.session,&c->proxy,
        a->config,a->length,a->iface,a->alt)){c->failed=1;return -1;}
    return 0;
}
int jr_front_notice(struct jr_front_client *c,uint8_t *dst,size_t cap,int ms)
{
    if(!live(c) || !dst || !cap || ms<=0)return -1;
    size_t got=0;
    if(jr_interrupt_read(&c->proxy,dst,cap,ms,&got)){c->failed=1;return -1;}
    return (int)got;
}
int jr_front_close(struct jr_front_client *c)
{
    if(!live(c))return -1;
    c->failed=1;
    return jarmin_usb_close(&c->session);
}
/* One USB operation, fragmented only on the serial carrier. */
int jr_front_send(struct jr_front_client *c,const uint8_t *p,size_t n)
{
    if(!live(c)||!p||!n||n>JR_CHUNK||!c->session.ep.out_packet||
       c->session.ep.out_packet>JR_CHUNK)return -1;
    size_t done=0;
    if(jarmin_usb_transfer(&c->session,0,(void*)p,n,&done)||done!=n){
        c->failed=1;return -1;
    }
    return (int)done;
}
int jr_front_read(struct jr_front_client *c,uint8_t *p,size_t n,int ms)
{
    if(!live(c)||!p||!n||ms<=0)return -1;
    unsigned m=c->session.ep.in_packet;
    if(!m||m>JR_CHUNK||n<m)return -1;
    size_t cap=(n>JR_CHUNK?JR_CHUNK:n)/m*m,got=0;
    if(jr_proxy_ops.bulk_read(&c->proxy,c->session.ep.bulk_in,p,cap,ms,&got)||got>cap){
        c->failed=1;return -1;
    }
    return (int)got;
}

