#include "wired_events.h"
#include <assert.h>

static struct jr_event_worker worker;
static unsigned deliveries, begins, restores;
static int lose_ack = 1;
static uint8_t old[JARMIN_RADIO_EVENT_SIZE];

static int deliver(void *ctx, const uint8_t *p, size_t n)
{
    assert(ctx == &worker && !jr_worker_receive(&worker,p,n));
    ++deliveries;
    if (lose_ack) {
        for (size_t i=0;i<n;++i) old[i]=p[i];
        lose_ack=0;
        return -1;
    }
    return 0;
}
static int begin(void *ctx,unsigned slot,uint32_t gen)
{
    assert(ctx && slot == 1 && gen);
    ++begins;
    return 0;
}
static int pending(void *ctx,unsigned s,uint32_t g,const struct rhb_bridge_v1 **b)
{
    assert(ctx && s<2 && g && b);
    return 0;
}
static int restore(void *ctx,unsigned s,uint32_t g)
{
    assert(ctx && s==1 && g);
    ++restores;
    return 0;
}
const struct jr_role_ops jr_r8_roles={begin,pending,restore};
int rhb_bridge_valid(const struct rhb_bridge_v1 *b) { (void)b; assert(0); return 0; }
int rhb_bridge_run(const struct rhb_bridge_v1 *b) { (void)b; assert(0); return -1; }
static int arm(void *ctx,const struct jr_descriptor_set *s,
               int (*f)(const struct jr_descriptor_set *,const uint8_t *,unsigned,
                        struct jr_descriptor_reply *))
{
    (void)ctx; (void)s; (void)f; assert(0); return -1;
}
int main(void)
{
    struct jr_event_sender sender={0};
    struct jr_host_control host={0};
    struct jr_descriptor_set descriptors={0};
    struct jr_r8 board={.host=&host,.descriptors=&descriptors,.arm_ep0=arm};
    struct jr_run_result result;
    uint32_t keys[2]={10,20};
    assert(jr_worker_poll(&worker,0,10,&board,&result)==JR_IDLE);
    assert(jr_radio_publish(&sender,keys,deliver,&worker)<0);
    assert(jr_worker_poll(&worker,0,10,&board,&result)==JR_WAITING);
    assert(!jr_radio_publish(&sender,keys,deliver,&worker));
    assert(!jr_radio_publish(&sender,keys,deliver,&worker) && deliveries==2);
    assert(jr_worker_poll(&worker,10,10,&board,&result)==JR_IDLE);
    assert(begins==1 && restores==1);
    keys[0]=keys[1]=0;
    assert(!jr_radio_publish(&sender,keys,deliver,&worker));
    assert(jr_worker_receive(&worker,old,sizeof(old))<0);
    assert(jr_worker_poll(&worker,11,10,&board,&result)==JR_IDLE && restores==1);
}

