#include "../radio/early_usb.h"
#include "../radio/front_bluetooth.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    unsigned drains,resumes;
    int fail_drain;
};

static int probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,
                 size_t *used){
    (void)ctx;
    return jr_garmin_front_probe(q,n,r,cap,used);
}

static int read_ep0(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,
                    size_t cap,size_t *used){
    struct context *c=ctx;
    assert(key && setup[0]==0x80 && setup[1]==6 && cap>=18);
    memcpy(d,c->dev,18);
    *used=18;
    return 0;
}

static int send_event(void *ctx,const uint8_t *p,size_t n){
    struct context *c=ctx;
    return jarmin_radio_decode(&c->remote,p,n);
}

static int drain(void *ctx,uint32_t key){
    struct context *c=ctx;
    assert(key && key==c->mode.attachment);
    c->drains++;
    return c->fail_drain ? -1 : 0;
}

static int resume(void *ctx,uint32_t key){
    struct context *c=ctx;
    assert(key && key==c->mode.attachment);
    c->resumes++;
    return 0;
}

static int same_state(struct jr_bluetooth_state a,struct jr_bluetooth_state b){
    return a.enabled==b.enabled && a.connected==b.connected &&
        a.profile==b.profile;
}

static const uint8_t nonapple[18]={18,1,0,2,0,0,0,64,0x34,0x12,0x78,0x56,0,1,0,0,0,1};
static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

int main(void){
    struct context c={0};
    struct jr_front_bluetooth bt;
    struct jr_bluetooth_state initial={1,1,3};
    jr_front_bluetooth_init(&bt,initial);

    c.dev=nonapple;
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,43,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,43)==0);
    assert(bt.stage==JR_BLUETOOTH_STOCK && same_state(bt.current,initial));
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);

    c.dev=apple;
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,44,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==0);
    assert(jr_front_service_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==0);
    assert(jr_front_auth_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==1);
    assert(bt.stage==JR_BLUETOOTH_CARPLAY && bt.entries==1);
    assert(same_state(bt.current,initial));

    /* A CarPlay-side change cannot disable factory Bluetooth. */
    jr_front_bluetooth_update(&bt,(struct jr_bluetooth_state){0,0,0});
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==1);
    assert(bt.guards==1 && same_state(bt.current,initial));

    /* CarPlay error during return keeps Bluetooth operational. */
    c.fail_drain=1;
    assert(jr_front_service_result(&c.mode,44,-1,drain,resume,&c)==JR_FRONT_WAIT);
    assert(c.mode.returning==JR_DRAINING && c.mode.route==JR_FRONT_CARPLAY);
    jr_front_bluetooth_update(&bt,(struct jr_bluetooth_state){1,0,2});
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==0);
    assert(bt.stage==JR_BLUETOOTH_FALLBACK && bt.guards==2);
    assert(bt.current.enabled==1 && bt.current.connected==1 &&
           bt.current.profile==3);
    c.fail_drain=0;
    assert(jr_front_service_result(&c.mode,44,-1,drain,resume,&c)==JR_FRONT_STOCK);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,44)==0);
    assert(bt.stage==JR_BLUETOOTH_STOCK && bt.restores==1);
    assert(same_state(bt.current,initial));
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);

    /* Disconnect during CarPlay must not leave Bluetooth broken and restoring
     * to OEM returns the exact initial state. */
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,45,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,45)==1);
    assert(bt.entries==2);
    jr_front_bluetooth_update(&bt,(struct jr_bluetooth_state){0,1,0});
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);
    assert(jr_front_bluetooth_sync(&bt,&c.mode,45)==0);
    assert(bt.stage==JR_BLUETOOTH_STOCK && bt.restores==2);
    assert(same_state(bt.current,initial));
    assert(bt.current.enabled && bt.current.connected);
    puts("PASS factory Bluetooth preserved during CarPlay, safe on disconnect/error, restored on OEM return");
    return 0;
}
