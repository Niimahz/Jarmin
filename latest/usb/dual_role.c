#include "dual_role.h"

static int restore(struct jr_dual_role *s,const struct jr_role_ops *ops,void *ctx)
{
    s->stage=JR_RESTORING;
    if (ops->restore(ctx,s->slot,s->generation)) return JR_RESTORE_PENDING;
    s->stage=JR_FREE;
    return JR_IDLE;
}

int jr_dual_tick(struct jr_dual_role *s,const uint8_t *packet,size_t length,
                 uint32_t now,uint32_t timeout,const struct jr_role_ops *ops,
                 void *ctx,struct jr_run_result *result)
{
    if (!s || !ops || !ops->begin || !ops->poll || !ops->restore || !result ||
        !timeout || timeout>INT32_MAX || jarmin_radio_decode(&s->event,packet,length))
        return JR_BAD_EVENT;

    for (;;) {
        if (s->stage==JR_RESTORING && restore(s,ops,ctx)) return JR_RESTORE_PENDING;
        if (s->stage==JR_FREE) {
            unsigned slot=2;
            /* Prefer the dashboard socket (0); keep the faceplate (1) as the
             * fallback so both physical ports remain supported. */
            for (unsigned candidate=0; candidate<2; ++candidate) {
                if (s->event.generation[candidate] &&
                    s->tried[candidate]!=s->event.generation[candidate]) {
                    slot=candidate;
                    break;
                }
            }
            if (slot>1) return JR_IDLE;
            s->slot=slot;
            s->generation=s->event.generation[slot];
            s->tried[slot]=s->generation;
            s->started=now;
            s->stage=JR_SWITCHING;
            if (ops->begin(ctx,slot,s->generation)) {
                s->stage=JR_RESTORING;
                continue;
            }
        }
        if (s->event.generation[s->slot]!=s->generation || now-s->started>=timeout) {
            s->stage=JR_RESTORING;
            continue;
        }
        const struct rhb_bridge_v1 *bridge=0;
        int ready=ops->poll(ctx,s->slot,s->generation,&bridge);
        if (!ready) return JR_WAITING;
        s->stage=JR_RESTORING;
        if (ready!=1 || !bridge || !rhb_bridge_valid(bridge)) continue;
        result->slot=s->slot;
        result->generation=s->generation;
        result->engine_status=rhb_bridge_run(bridge);
        restore(s,ops,ctx);
        return JR_ENGINE_RETURNED;
    }
}

