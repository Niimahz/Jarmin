#include "../radio/early_usb.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct jarmin_radio_state remote;
static int probe_bad;
static uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

static int probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,size_t *used){
    (void)ctx;
    if(probe_bad) return -1;
    return jr_garmin_front_probe(q,n,r,cap,used);
}
static int send_event(void *ctx,const uint8_t *p,size_t n){
    (void)ctx;
    return jarmin_radio_decode(&remote,p,n);
}
static int read_ep0(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,size_t cap,size_t *used){
    (void)ctx;
    assert(key && setup[0]==0x80 && setup[1]==6 && cap==18);
    memcpy(d,apple,18);
    *used=18;
    return 0;
}
struct oem_steps { unsigned drains,resumes; int fail_drain; };
static int drain(void *ctx,uint32_t key){
    struct oem_steps *s=ctx;
    assert(key);
    s->drains++;
    return s->fail_drain ? -1 : 0;
}
static int resume(void *ctx,uint32_t key){
    struct oem_steps *s=ctx;
    assert(key);
    s->resumes++;
    return 0;
}

int main(void){
    struct jr_manual_usb mode={0};
    struct oem_steps st={0};
    struct jr_front_ops ops={.probe=probe,.read=read_ep0,.send=send_event,.drain=drain,.resume=resume};
    uint32_t key=31;

    /* Error state: probe failure keeps the stock/rear-camera path until the
     * timeout drain/resume retires the attempt. */
    jr_usb_button_pressed(&mode);
    probe_bad=1;
    assert(jr_front_service(&mode,key,100,10,&ops,&st)==JR_FRONT_WAIT);
    assert(mode.route==JR_FRONT_WAIT && mode.attachment==key && mode.waiting);
    assert(jr_front_service(&mode,key,109,10,&ops,&st)==JR_FRONT_WAIT);
    assert(!st.drains && !st.resumes);
    assert(jr_front_service(&mode,key,110,10,&ops,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.armed && !mode.waiting);
    assert(st.drains==1 && st.resumes==1 && !remote.generation[1]);
    assert(jr_manual_front_changed(&mode,0,probe,read_ep0,send_event,&st)==JR_FRONT_STOCK);
    assert(!mode.attachment && mode.route==JR_FRONT_STOCK);

    /* Successful service enters the authentication gate; stock/rear-camera
     * output stays selected until iPhone verification also succeeds. */
    probe_bad=0;
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key,probe,read_ep0,send_event,&st)==JR_FRONT_NEGOTIATE);
    assert(mode.route==JR_FRONT_NEGOTIATE && mode.attachment==key && mode.armed);
    assert(remote.generation[1] && mode.sender.source.state.generation[1]);
    st=(struct oem_steps){0};
    assert(jr_front_service(&mode,key,200,10,&ops,&st)==JR_FRONT_NEGOTIATE);
    assert(mode.route==JR_FRONT_NEGOTIATE && !st.drains && !st.resumes);
    assert(jr_front_auth_result(&mode,key,0,drain,resume,&st)==JR_FRONT_WAIT);
    assert(mode.route==JR_FRONT_NEGOTIATE && !st.drains && !st.resumes);
    assert(jr_front_service_result(&mode,key,0,drain,resume,&st)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && mode.route!=JR_FRONT_CARPLAY);
    assert(!st.drains && !st.resumes);
    assert(jr_front_service(&mode,key,205,10,&ops,&st)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && !st.drains && !st.resumes);
    assert(jr_front_auth_result(&mode,key,0,drain,resume,&st)==JR_FRONT_CARPLAY);
    assert(mode.route==JR_FRONT_CARPLAY && !st.drains && !st.resumes);
    assert(jr_front_service(&mode,key,210,10,&ops,&st)==JR_FRONT_CARPLAY);
    assert(mode.route==JR_FRONT_CARPLAY && !st.drains && !st.resumes);

    /* iPhone disconnect returns selection to stock front/rear camera. */
    assert(jr_manual_front_changed(&mode,0,probe,read_ep0,send_event,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.attachment && !mode.armed);
    assert(!mode.sender.source.keys[1] && !remote.generation[1]);

    /* App failure during CarPlay drains then resumes back to the stock path;
     * it does not re-enter CarPlay without another successful service/auth. */
    st=(struct oem_steps){0};
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key+1,probe,read_ep0,send_event,&st)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key+1,0,drain,resume,&st)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&mode,key+1,0,drain,resume,&st)==JR_FRONT_CARPLAY);
    st.fail_drain=1;
    assert(jr_front_service_result(&mode,key+1,-1,drain,resume,&st)==JR_FRONT_WAIT);
    assert(mode.route==JR_FRONT_CARPLAY && st.drains==1 && st.resumes==0);
    st.fail_drain=0;
    assert(jr_front_service_result(&mode,key+1,-1,drain,resume,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.armed && st.drains==2 && st.resumes==1);
    assert(!mode.sender.source.keys[1] && !mode.sender.source.state.generation[1]);
    assert(jr_front_service(&mode,key+1,300,10,&ops,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && st.drains==2 && st.resumes==1);

    /* Authentication failure at the gate returns to OEM without CarPlay. */
    assert(jr_manual_front_changed(&mode,0,probe,read_ep0,send_event,&st)==JR_FRONT_STOCK);
    st=(struct oem_steps){0};
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key+2,probe,read_ep0,send_event,&st)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key+2,0,drain,resume,&st)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && mode.route!=JR_FRONT_CARPLAY);
    assert(jr_front_auth_result(&mode,key+2,-1,drain,resume,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.armed && st.drains==1 && st.resumes==1);
    assert(!mode.sender.source.keys[1] && !mode.sender.source.state.generation[1]);

    /* iPhone disconnect while authentication is pending also returns to OEM. */
    assert(jr_manual_front_changed(&mode,0,probe,read_ep0,send_event,&st)==JR_FRONT_STOCK);
    st=(struct oem_steps){0};
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key+3,probe,read_ep0,send_event,&st)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key+3,0,drain,resume,&st)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && mode.route!=JR_FRONT_CARPLAY);
    assert(jr_manual_front_changed(&mode,0,probe,read_ep0,send_event,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.attachment && !mode.armed);
    assert(!mode.sender.source.keys[1] && !remote.generation[1]);

    /* Missing authentication result times out through drain/resume back to
     * stock and records the timeout cause in the status reason. */
    st=(struct oem_steps){0};
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,key+4,probe,read_ep0,send_event,&st)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&mode,key+4,0,drain,resume,&st)==JR_FRONT_AUTH);
    assert(mode.reason==JR_FRONT_REASON_NONE);
    assert(jr_front_service(&mode,key+4,400,10,&ops,&st)==JR_FRONT_AUTH);
    assert(mode.route==JR_FRONT_AUTH && mode.waiting && !st.drains && !st.resumes);
    assert(jr_front_service(&mode,key+4,409,10,&ops,&st)==JR_FRONT_AUTH);
    assert(!st.drains && !st.resumes && mode.reason==JR_FRONT_REASON_NONE);
    assert(jr_front_service(&mode,key+4,410,10,&ops,&st)==JR_FRONT_STOCK);
    assert(mode.route==JR_FRONT_STOCK && !mode.armed && !mode.waiting);
    assert(st.drains==1 && st.resumes==1);
    assert(mode.reason==JR_FRONT_REASON_AUTH_TIMEOUT);
    assert(!strcmp(jr_front_reason_name(&mode),"auth-timeout"));
    assert(!mode.sender.source.keys[1] && !mode.sender.source.state.generation[1]);

    puts("PASS: stock/rear camera stays selected through negotiation and auth gate; failure, unplug and auth timeout fall back to OEM");
    return 0;
}
