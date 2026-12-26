#include "../radio/early_usb.h"
#include <assert.h>

static int no_response(void *ctx, const uint8_t *q, size_t len, uint8_t *r,
                       size_t cap, size_t *used)
{
    (void)ctx; (void)q; (void)len; (void)r; (void)cap; (void)used;
    return -1;
}
static int unexpected_read(void *ctx,uint32_t key,const uint8_t *q,uint8_t *data,
                           size_t cap,size_t *used)
{
    (void)ctx; (void)key; (void)q; (void)data; (void)cap; (void)used;
    assert(0);
    return -1;
}
static int send_event(void *ctx,const uint8_t *p,size_t n)
{
    (void)ctx; (void)p; (void)n;
    return 0;
}
static int drained;
static int drain(void *ctx,uint32_t key)
{
    (void)ctx;
    assert(key==17);
    ++drained;
    return drained<2 ? -1 : 0;
}
int exercise_return(jr_oem_step resume)
{
    struct jr_manual_usb mode={0};
    struct jr_front_ops ops={no_response,unexpected_read,send_event,drain,resume};
    drained=0;
    jr_usb_button_pressed(&mode);
    assert(jr_front_service(&mode,17,UINT32_MAX-4,10,&ops,NULL)==JR_FRONT_WAIT);
    assert(jr_front_service(&mode,17,4,10,&ops,NULL)==JR_FRONT_WAIT && !drained);
    assert(jr_front_service(&mode,17,5,10,&ops,NULL)==JR_FRONT_WAIT && drained==1);
    int rc=jr_front_service(&mode,17,6,10,&ops,NULL);
    if (rc==JR_FRONT_WAIT) rc=jr_front_service(&mode,17,7,10,&ops,NULL);
    assert(drained==2);
    return rc;
}

