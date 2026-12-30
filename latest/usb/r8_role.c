#include "r8_role.h"
enum { CFG=0, STATUS=0x40, CLOCK=0x400, HOST=0x40, DOWN=0x20, UP=0x10,
       ENABLE=1, VBUS=0x80, STATE=0x70, CONFIGURED=0x30 };
static int change(struct jr_r8 *r,unsigned clear,unsigned set)
{
    uint16_t old,actual;
    if (r->ops->read(r->ctx,CFG,&old) || !(old&CLOCK)) return -1;
    uint16_t wanted=(uint16_t)((old & ~clear)|set);
    if (r->ops->write(r->ctx,CFG,wanted) || r->ops->read(r->ctx,CFG,&actual))
        return -1;
    return ((actual^wanted)&(clear|set)) ? -1 : 0;
}
static int enable_device(struct jr_r8 *r)
{
    uint16_t cfg;
    if (r->ops->read(r->ctx,CFG,&cfg) || (cfg&(CLOCK|HOST))!=(CLOCK|HOST)) return -1;
    r->changed=1;
    if (change(r,UP|DOWN|ENABLE,0) || change(r,HOST,0) ||
        change(r,0,ENABLE)) return -1;
    if (r->arm_ep0) return r->arm_ep0(r->ctx,r->descriptors,jr_ep0_descriptor);
    if (r->ops->arm(r->ctx)) return -1;
    return 0;
}
int jr_r8_begin_local(struct jr_r8 *r,unsigned slot,uint32_t generation)
{
    if (!r || r->owned || slot > 1 || !generation) return -1;
    const struct jr_r8_board *b=r->ops;
    if (!b || !b->acquire || !b->alive || !b->read || !b->write || (!b->arm && !r->arm_ep0) ||
        (r->arm_ep0 && !r->descriptors) ||
        !b->finish || b->acquire(r->ctx,slot,generation)) return -1;
    r->owned=1;
    r->slot=slot;
    r->generation=generation;
    if (!r->host) return enable_device(r);
    if (!r->host->submit || !r->host->complete || !r->host->quiesce) return -1;
    static const uint8_t capabilities[8]={0xc0,0x53,0,0,0,0,4,0};
    r->phase=1;
    return r->host->submit(r->ctx,capabilities,r->capability);
}
static int advance_host(struct jr_r8 *r)
{
    if (r->phase==3) {
        int rc=r->host->quiesce(r->ctx);
        if (rc!=1) return rc<0 ? -1 : 0;
        r->phase=0;
        return enable_device(r);
    }
    unsigned actual=0;
    int rc=r->host->complete(r->ctx,&actual);
    if (rc!=1) return rc<0 ? -1 : 0;
    if (r->phase==1) {
        if (actual!=4 || r->capability[0] || r->capability[1]) return -1;
        static const uint8_t swap[8]={0x40,0x51,0,0,0,0,0,0};
        r->phase=2;
        return r->host->submit(r->ctx,swap,0);
    }
    if (actual) return -1;
    r->phase=3;
    return 0;
}
int jr_r8_poll_local(struct jr_r8 *r,unsigned slot,uint32_t gen)
{
    uint16_t status,cfg;
    if (!r || !r->owned || slot!=r->slot || gen!=r->generation ||
        r->ops->alive(r->ctx,slot,gen)!=1) return -1;
    if (r->phase) return advance_host(r);
    if (r->ops->read(r->ctx,CFG,&cfg) ||
        (cfg&(CLOCK|HOST|ENABLE))!=(CLOCK|ENABLE) ||
        r->ops->read(r->ctx,STATUS,&status)) return -1;
    if (!(status&VBUS)) return r->attached ? -1 : 0;
    if (!r->attached) {
        if (change(r,0,UP)) return -1;
        r->attached=1;
        return 0;
    }
    if (!(cfg&UP) || (status&STATE)!=CONFIGURED) return 0;
    return 1;
}
static int begin(void *ctx,unsigned slot,uint32_t generation)
{
    struct jr_r8 *r=ctx;
    if (!r || !r->ops || !r->ops->bridge) return -1;
    return jr_r8_begin_local(r,slot,generation);
}
static int poll_role(void *ctx,unsigned slot,uint32_t gen,const struct rhb_bridge_v1 **out)
{
    struct jr_r8 *r=ctx;
    if (!out) return -1;
    *out=0;
    int rc=jr_r8_poll_local(r,slot,gen);
    if (rc!=1) return rc;
    *out=r->ops->bridge(r->ctx);
    return *out ? 1 : 0;
}
int jr_r8_restore_local(struct jr_r8 *r,unsigned slot,uint32_t gen)
{
    if (!r || !r->owned) return 0;
    if (slot!=r->slot || gen!=r->generation) return -1;
    if (r->changed && change(r,UP,0)) return -1;
    r->changed=0;
    if (r->ops->finish(r->ctx)) return -1;
    r->owned=r->attached=0;
    r->phase=0;
    return 0;
}
static int restore(void *ctx,unsigned slot,uint32_t gen)
{
    return jr_r8_restore_local(ctx,slot,gen);
}
const struct jr_role_ops jr_r8_roles={begin,poll_role,restore};

