#include "../radio/front_bind.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct jarmin_radio_state remote;
static uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

static int probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,
                 size_t *used){
    (void)ctx;
    return jr_garmin_front_probe(q,n,r,cap,used);
}
static int read_ep0(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,
                    size_t cap,size_t *used){
    (void)ctx;
    assert(key && setup[0]==0x80 && setup[1]==6 && cap>=18);
    memcpy(d,apple,18);
    *used=18;
    return 0;
}
static int send_event(void *ctx,const uint8_t *p,size_t n){
    (void)ctx;
    return jarmin_radio_decode(&remote,p,n);
}
static int drain(void *ctx,uint32_t key){
    (void)ctx;
    assert(key);
    return 0;
}
static int resume(void *ctx,uint32_t key){
    (void)ctx;
    assert(key);
    return 0;
}

static unsigned releases;
static int fail_release;
static int release(void *ctx,uint8_t iface){
    (void)ctx;
    assert(iface==0);
    releases++;
    return fail_release ? -1 : 0;
}

int main(void){
    struct jr_manual_usb mode={0};
    struct jr_front_ops front_ops={.probe=probe,.read=read_ep0,
                                   .send=send_event,.drain=drain,.resume=resume};
    uint32_t key=44;

    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key,probe,read_ep0,send_event,NULL)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key,0,drain,resume,NULL)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&mode,key,0,drain,resume,NULL)==JR_FRONT_CARPLAY);
    assert(mode.route==JR_FRONT_CARPLAY);

    struct jr_lease lease={0};
    struct jarmin_usb_port_ops port_ops={0};
    port_ops.session.release=release;
    lease.slot=1;
    lease.claimed=1;
    lease.port.generation=7;
    lease.port.iface=0;
    lease.port.ops=&port_ops;

    /* Radio restart: stale CarPlay route and active lease are cleared. */
    assert(jr_front_recover(&mode,&lease)==0);
    assert(releases==1);
    struct jr_lease empty={0};
    assert(!memcmp(&lease,&empty,sizeof lease));
    assert(mode.route==JR_FRONT_STOCK && !mode.attachment && !mode.armed);
    assert(!mode.returning && !mode.waiting && mode.reason==JR_FRONT_REASON_NONE);
    assert(!mode.sender.source.keys[1] && !mode.sender.source.state.generation[1]);

    /* Next attach stays on stock/negotiate until service and auth succeed. */
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key,probe,read_ep0,send_event,NULL)==JR_FRONT_NEGOTIATE);
    assert(mode.route==JR_FRONT_NEGOTIATE && mode.route!=JR_FRONT_CARPLAY);
    assert(jr_front_service(&mode,key,100,10,&front_ops,NULL)==JR_FRONT_NEGOTIATE);
    assert(mode.route==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key,0,drain,resume,NULL)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && mode.route!=JR_FRONT_CARPLAY);
    assert(jr_front_auth_result(&mode,key,0,drain,resume,NULL)==JR_FRONT_CARPLAY);
    assert(mode.route==JR_FRONT_CARPLAY);

    /* Sudden loss where provider release fails still clears the local lease. */
    lease.slot=1;
    lease.claimed=1;
    lease.port.generation=11;
    lease.port.iface=0;
    lease.port.ops=&port_ops;
    fail_release=1;
    assert(jr_front_recover(&mode,&lease)==0);
    fail_release=0;
    assert(releases==2);
    assert(!memcmp(&lease,&empty,sizeof lease));
    assert(mode.route==JR_FRONT_STOCK && !mode.attachment && !mode.armed);
    assert(!mode.sender.source.keys[1] && !mode.sender.source.state.generation[1]);

    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key+1,probe,read_ep0,send_event,NULL)==JR_FRONT_NEGOTIATE);
    assert(mode.route==JR_FRONT_NEGOTIATE && mode.route!=JR_FRONT_CARPLAY);

    puts("PASS front recovery clears stale route/lease and keeps next attach stock until service/auth");
    return 0;
}
