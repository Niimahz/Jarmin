#include "../radio/front_bind.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint8_t dev[]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};
static uint8_t cfg[]={9,2,39,0,1,1,0,128,50,9,4,0,0,3,255,0,0,0,
    7,5,2,2,64,0,0,7,5,129,2,64,0,0,7,5,131,3,8,0,10};
static struct jarmin_radio_state peer;
static int probe(void*c,const uint8_t*q,size_t n,uint8_t*r,size_t cap,size_t*u){
    (void)c;
    if(n==JR_PROBE_BYTES) assert(!memcmp(q+8,dev,18));
    return jr_garmin_front_probe(q,n,r,cap,u);
}
static int readdev(void*c,uint32_t key,const uint8_t*q,uint8_t*b,size_t n,size_t*u){
    (void)c; assert(key==42 && q[1]==6 && n==18);
    memcpy(b,dev,18); *u=18;return 0;
}
static int event(void*c,const uint8_t*q,size_t n){
    (void)c;return jarmin_radio_decode(&peer,q,n);
}
static int truncate_reply;
static int carrier(void*c,const uint8_t*q,size_t n,uint8_t*r,size_t cap,size_t*u){
    uint8_t tmp[JR_HEADER+JR_CHUNK];assert(n<=sizeof tmp);memcpy(tmp,q,n);
    int rc=jr_dispatch(c,tmp,n,r,cap,u);
    if (!rc && truncate_reply && *u) --*u;
    return rc;
}
static int opened, fail_release;
static int claim(void*c,uint8_t i,uint8_t a){
    (void)c;assert(!opened && !i && !a);opened=1;return 0;
}
static int release(void*c,uint8_t i){
    (void)c;assert(opened && !i);if(fail_release)return -1;opened=0;return 0;
}
static int tx(void*c,uint8_t ep,void*b,size_t n,size_t*u){
    (void)c;assert(opened && ep==2 && n==4 && !memcmp(b,"PING",4));*u=n;return 0;
}
static int rx(void*c,uint8_t ep,void*b,size_t n,int t,size_t*u){
    (void)c;assert(opened && ep==129 && n==4 && t==25);memcpy(b,"PONG",4);*u=4;return 0;
}
static int behavior, calls;
static int irq(void*c,uint8_t ep,uint8_t*b,size_t cap,int t,size_t*u){
    (void)c;
    assert(opened && ep==131 && cap==8 && t==20);
    calls++;
    if(behavior==1){*u=0;return 0;}
    memcpy(b,"EVT",3); *u=behavior==3 ? cap+1 : 3;
    return behavior==2 ? -1 : 0;
}
int main(void){
    const struct jarmin_usb_port_ops drv={{claim,release,tx},rx};
    struct jr_manual_usb m={0};
    struct jr_lease lease={0};
    struct jarmin_phone_port port={.ops=&drv,.configuration=cfg,.length=sizeof cfg};
    jr_usb_button_pressed(&m);
    assert(jr_manual_front_changed(&m,42,probe,readdev,event,NULL)==JR_FRONT_NEGOTIATE);
    assert(peer.generation[1]);
    assert(jr_bind_front(&m,42,&port,&lease)<0);
    port.generation=peer.generation[1];
    assert(jr_bind_front(&m,41,&port,&lease)<0);
    cfg[14]=8;assert(jr_bind_front(&m,42,&port,&lease)<0);cfg[14]=255;
    cfg[27]=3;assert(jr_bind_front(&m,42,&port,&lease)<0);cfg[27]=129;
    port.length--;assert(jr_bind_front(&m,42,&port,&lease)<0);port.length++;
    assert(!jr_bind_front(&m,42,&port,&lease));
    assert(lease.observed_interrupt_in==0x83);
    assert(jr_bind_front(&m,42,&port,&lease)<0);
    struct jr_proxy proxy={.slot=1,.generation=port.generation,.channel=&lease,.exchange=carrier};
    struct jarmin_usb_session session={0};
    assert(!jarmin_usb_open(&session,&jr_proxy_ops.session,&proxy,cfg,sizeof cfg,0,0));
    uint8_t notice[16]={0}; size_t got;
    assert(jr_interrupt_read(&proxy,notice,16,20,&got)<0 && !got);
    lease.interrupt_read=irq;
    assert(jr_interrupt_read(&proxy,notice,7,20,&got)<0 && !got);
    assert(jr_interrupt_read(&proxy,notice,16,0,&got)<0 && !got && !calls);
    assert(!jr_interrupt_read(&proxy,notice,16,20,&got) && got==3 && !memcmp(notice,"EVT",3));
    behavior=1; notice[0]=42;
    assert(!jr_interrupt_read(&proxy,notice,16,20,&got) && !got && notice[0]==42);
    for(behavior=2;behavior<=3;behavior++)
        assert(jr_interrupt_read(&proxy,notice,16,20,&got)<0 && !got && notice[0]==42);
    behavior=0;truncate_reply=1;
    struct jr_proxy damaged=proxy;
    assert(jr_interrupt_read(&damaged,notice,16,20,&got)<0 && !got && damaged.fenced);
    assert(jr_interrupt_read(&damaged,notice,16,20,&got)<0 && calls==5);
    truncate_reply=0;
    char buf[4]={'P','I','N','G'};size_t n;
    assert(!jarmin_usb_transfer(&session,0,buf,4,&n) && n==4);
    assert(!jr_proxy_ops.bulk_read(&proxy,session.ep.bulk_in,buf,4,25,&n) && n==4 && !memcmp(buf,"PONG",4));
    assert(!jarmin_usb_close(&session) && !opened && !lease.claimed);
    assert(jr_interrupt_read(&proxy,notice,16,20,&got)<0 && !got && calls==5);
    assert(!jr_proxy_ops.session.claim(&proxy,0,0));
    fail_release=1;
    assert(jr_retire_front(&lease)<0 && opened && !lease.port.generation);
    assert(jr_proxy_ops.bulk_read(&proxy,129,buf,4,25,&n)<0 && !n);
    assert(jr_interrupt_read(&proxy,notice,16,20,&got)<0 && !got && calls==5);
    fail_release=0;
    assert(!jr_retire_front(&lease) && !opened);
    assert(jr_manual_front_changed(&m,0,probe,readdev,event,NULL)==JR_FRONT_STOCK);
    assert(!peer.generation[1]);
    jr_usb_button_pressed(&m);
    assert(jr_manual_front_changed(&m,42,probe,readdev,event,NULL)==JR_FRONT_NEGOTIATE);
    assert(port.generation!=peer.generation[1]);
    assert(jr_bind_front(&m,42,&port,&lease)<0);
    port.generation=peer.generation[1];
    assert(!jr_bind_front(&m,42,&port,&lease));
    assert(lease.observed_interrupt_in==0x83);
    assert(jr_proxy_ops.session.claim(&proxy,0,0)<0 && !opened);
    assert(!lease.interrupt_read);
    lease.interrupt_read=irq;
    struct jr_proxy fresh={.slot=1,.generation=port.generation,.channel=&lease,.exchange=carrier};
    assert(!jr_proxy_ops.session.claim(&fresh,0,0));
    assert(jr_interrupt_read(&proxy,notice,16,20,&got)<0 && !got && calls==5);
    assert(!jr_interrupt_read(&fresh,notice,16,20,&got) && got==3 && calls==6);
    puts("PASS mock IRQ read, timeout, errors, short capacity, oversized count, truncated reply, stale generation");
    assert(!jr_retire_front(&lease));
    puts("PASS 05ac:12a8 manual, generation, interface, endpoints, mock OUT/IN, release, detach");

    /* Dashboard socket (0) uses the same binding path and retains slot 0. */
    memset(&peer, 0, sizeof peer);
    memset(&m, 0, sizeof m);
    memset(&lease, 0, sizeof lease);
    m.dashboard = 1;
    jr_usb_button_pressed(&m);
    assert(jr_manual_front_changed(&m, 42, probe, readdev, event, NULL) ==
           JR_FRONT_NEGOTIATE);
    assert(peer.generation[0]);
    port.generation = peer.generation[0];
    assert(jr_bind_front(&m, 42, &port, &lease) < 0);
    assert(!jr_bind_front_slot(&m, 42, 0, &port, &lease));
    assert(lease.slot == 0 && lease.observed_interrupt_in == 0x83);
    assert(!jr_retire_front(&lease) && lease.slot == 0 &&
           !lease.port.generation);
    assert(jr_manual_front_changed(&m, 0, probe, readdev, event, NULL) ==
           JR_FRONT_STOCK);
    assert(!peer.generation[0] && !peer.generation[1]);
    puts("PASS dashboard socket binding and detach");
}

