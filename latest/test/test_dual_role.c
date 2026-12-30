#include "dual_role.h"
#include <assert.h>
#include <stdio.h>

static struct rhb_bridge_v1 bridge;
struct fixture {
    struct jr_dual_role state;
    struct jarmin_radio_source radio;
    uint32_t keys[2];
    int ready[2], reject[2], busy, locked, invalid;
    unsigned attempts[2], released[2];
    struct jr_run_result result;
};
static unsigned runs;
int rhb_bridge_valid(const struct rhb_bridge_v1 *b) { return b==&bridge; }
int rhb_bridge_run(const struct rhb_bridge_v1 *b)
{
    assert(b==&bridge);
    ++runs;
    return 7;
}
static int begin(void *ctx,unsigned p,uint32_t gen)
{
    struct fixture *f=ctx;
    assert(!f->locked && gen==f->radio.state.generation[p]);
    f->locked=(int)p+1;
    ++f->attempts[p];
    return f->reject[p];
}
static int poll(void *ctx,unsigned p,uint32_t gen,const struct rhb_bridge_v1 **b)
{
    struct fixture *f=ctx;
    assert(f->locked==(int)p+1 && gen==f->radio.state.generation[p]);
    *b=f->invalid ? NULL : &bridge;
    return f->ready[p];
}
static int release(void *ctx,unsigned p,uint32_t gen)
{
    struct fixture *f=ctx;
    assert(f->locked==(int)p+1 && gen);
    if (f->busy) return -1;
    f->locked=0;
    ++f->released[p];
    return 0;
}
static const struct jr_role_ops ops={begin,poll,release};
static int tick(struct fixture *f,uint32_t now)
{
    uint8_t event[JARMIN_RADIO_EVENT_SIZE];
    assert(jarmin_radio_snapshot(&f->radio,f->keys,event)==0);
    return jr_dual_tick(&f->state,event,sizeof(event),now,10,&ops,f,&f->result);
}
int main(void)
{
    for (unsigned p=1; p<2; ++p) {
        struct fixture f={0};
        assert(tick(&f,0)==JR_IDLE);
        f.keys[p]=123;
        f.ready[p]=1;
        assert(tick(&f,1)==JR_ENGINE_RETURNED && f.result.slot==p);
        assert(f.result.engine_status==7 && !f.locked);
        assert(tick(&f,2)==JR_IDLE && f.attempts[p]==1);
        f.keys[p]=0;
        assert(tick(&f,3)==JR_IDLE);
        f.keys[p]=124;
        assert(tick(&f,4)==JR_ENGINE_RETURNED && f.attempts[p]==2);
    }
    struct fixture dash={.keys={20,0},.ready={1,0}};
    assert(tick(&dash,0)==JR_ENGINE_RETURNED && dash.result.slot==0 &&
           dash.attempts[0]==1 && dash.released[0]==1);
    struct fixture both={.keys={20,30},.ready={0,1}};
    assert(tick(&both,UINT32_MAX-3)==JR_WAITING && both.attempts[0]==1 &&
           !both.attempts[1]);
    both.busy=1;
    assert(tick(&both,6)==JR_RESTORE_PENDING);
    both.busy=0;
    assert(tick(&both,7)==JR_ENGINE_RETURNED && both.result.slot==1 &&
           both.attempts[1]==1 && both.released[0]==1 &&
           both.released[1]==1);
    assert(tick(&both,8)==JR_IDLE);
    puts("PASS: dashboard priority, faceplate fallback, reconnect, duplicate "
         "event, timeout and cleanup");
}

