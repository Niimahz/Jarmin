#include "../radio/early_usb.h"
#include <assert.h>
static struct jarmin_radio_state remote;
static unsigned probes;
static int stale;
static int probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,size_t *used)
{
    (void)ctx;
    ++probes;
    int rc=jr_garmin_front_probe(q,n,r,cap,used);
    if (!rc && stale) r[7]^=1;
    return rc;
}
static int send(void *ctx,const uint8_t *p,size_t n)
{
    (void)ctx;
    return jarmin_radio_decode(&remote,p,n);
}
static unsigned reads;
static unsigned expected_probes;
static uint8_t vendor_low=0xac;
static int control_read(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,size_t cap,size_t *used)
{
    (void)ctx;
    assert(key && probes==expected_probes && cap==18 && setup[0]==0x80 && setup[1]==6);
    for (size_t i=0;i<18;++i) d[i]=0;
    d[0]=18; d[1]=1; d[7]=64; d[8]=vendor_low; d[9]=5; d[10]=0xa8; d[11]=0x12; d[17]=1;
    *used=18;
    ++reads;
    return 0;
}
static unsigned drained, resumed;
static int drain(void *ctx,uint32_t key)
{
    (void)ctx;
    assert(key==14);
    return ++drained==1 ? -1 : 0;
}
static int resume(void *ctx,uint32_t key)
{
    (void)ctx;
    assert(key==14 && drained>=2);
    return ++resumed==1 ? -1 : 0;
}
int main(void)
{
    uint8_t d[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};
    struct jr_event_sender sender={0};
    struct jr_enumerated_usb slots[2]={{0,NULL,0},{0,NULL,0}};
    assert(jr_radio_enumerated(&sender,slots,probe,send,NULL)==JR_FRONT_STOCK && !probes);
    slots[1]=(struct jr_enumerated_usb){1,d,8};
    assert(jr_radio_enumerated(&sender,slots,probe,send,NULL)==JR_FRONT_WAIT && !probes);
    slots[1].length=18;
    stale=1;
    assert(jr_radio_enumerated(&sender,slots,probe,send,NULL)==JR_FRONT_WAIT && !remote.generation[1]);
    stale=0;
    assert(jr_radio_enumerated(&sender,slots,probe,send,NULL)==JR_FRONT_NEGOTIATE && remote.generation[1]);
    slots[1].attachment=2;
    d[8]=0x34;
    assert(jr_radio_enumerated(&sender,slots,probe,send,NULL)==JR_FRONT_STOCK && probes==3);
    assert(!remote.generation[0] && !remote.generation[1]);
    expected_probes=probes+1;
    assert(jr_radio_front_changed(&sender,3,probe,control_read,send,NULL)==JR_FRONT_NEGOTIATE);
    assert(reads==1 && remote.generation[1]);
    stale=1;
    assert(jr_radio_front_changed(&sender,4,probe,control_read,send,NULL)==JR_FRONT_WAIT);
    assert(reads==1 && !remote.generation[1]);
    stale=0;
    vendor_low=0x34;
    expected_probes=probes+1;
    assert(jr_radio_front_changed(&sender,4,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    assert(reads==2 && !remote.generation[1]);
    struct jr_event_sender dash_sender={0};
    remote=(struct jarmin_radio_state){0};
    stale=0;
    vendor_low=0xac;
    d[8]=0xac;
    struct jr_enumerated_usb dash[2]={{9,d,18},{0,NULL,0}};
    expected_probes=probes+1;
    assert(jr_radio_enumerated(&dash_sender,dash,probe,send,NULL)==JR_FRONT_NEGOTIATE);
    assert(probes==expected_probes && remote.generation[0] &&
           !remote.generation[1]);
    dash[0].attachment=0;
    assert(jr_radio_enumerated(&dash_sender,dash,probe,send,NULL)==JR_FRONT_STOCK &&
           probes==expected_probes);
    assert(!remote.generation[0] && !remote.generation[1]);
    struct jr_manual_usb mode={0};
    remote=(struct jarmin_radio_state){0};
    unsigned before=probes;
    assert(jr_manual_front_changed(&mode,10,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    jr_usb_button_pressed(&mode); /* Existing stock attachment stays under its owner. */
    assert(!mode.armed && probes==before);
    assert(jr_manual_front_changed(&mode,0,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    jr_usb_button_pressed(&mode);
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,0,probe,control_read,send,NULL)==JR_FRONT_STOCK && mode.armed);
    vendor_low=0xac;
    stale=1;
    assert(jr_manual_front_changed(&mode,11,probe,control_read,send,NULL)==JR_FRONT_WAIT);
    stale=0;
    expected_probes=probes+1;
    assert(jr_manual_front_changed(&mode,11,probe,control_read,send,NULL)==JR_FRONT_NEGOTIATE);
    before=probes;
    assert(jr_manual_front_changed(&mode,11,probe,control_read,send,NULL)==JR_FRONT_NEGOTIATE && probes==before);
    assert(jr_manual_front_changed(&mode,12,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    assert(!mode.armed && !remote.generation[1] && probes==before);
    assert(jr_manual_front_changed(&mode,0,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    jr_usb_button_pressed(&mode);
    expected_probes=probes+1;
    vendor_low=0x34;
    assert(jr_manual_front_changed(&mode,13,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    assert(jr_manual_front_changed(&mode,0,probe,control_read,send,NULL)==JR_FRONT_STOCK);
    jr_usb_button_pressed(&mode);
    stale=1;
    assert(jr_manual_front_changed(&mode,14,probe,control_read,send,NULL)==JR_FRONT_WAIT);
    assert(jr_manual_return_stock(&mode,13,drain,resume,NULL)==JR_FRONT_WAIT && !drained);
    assert(jr_manual_return_stock(&mode,14,drain,resume,NULL)==JR_FRONT_WAIT && !resumed);
    assert(jr_manual_front_changed(&mode,14,probe,control_read,send,NULL)==JR_FRONT_WAIT);
    assert(jr_manual_return_stock(&mode,14,drain,resume,NULL)==JR_FRONT_WAIT);
    assert(jr_manual_return_stock(&mode,14,drain,resume,NULL)==JR_FRONT_STOCK);
    assert(jr_manual_return_stock(&mode,14,drain,resume,NULL)==JR_FRONT_STOCK && drained==2 && resumed==2);
}

