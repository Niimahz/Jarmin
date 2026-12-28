#include "chain_recover.h"
#include "front_bind.h"
#include "pnd_session.h"
#include <string.h>

static int route_problem(const struct jr_chain_health *health)
{
    if (health->returning!=JR_NORMAL) return 1;
    return health->route!=JR_FRONT_STOCK &&
        health->route!=JR_FRONT_NEGOTIATE &&
        health->route!=JR_FRONT_AUTH &&
        health->route!=JR_FRONT_CARPLAY;
}

static int auth_problem(const struct jr_chain_health *health)
{
    if (health->route==JR_FRONT_CARPLAY)
        return health->auth_state!=JR_CHAIN_AUTH_VERIFIED ||
            !health->authenticated || health->auth_pending;
    if (health->route==JR_FRONT_AUTH)
        return health->auth_state!=JR_CHAIN_AUTH_PENDING ||
            health->authenticated || !health->auth_pending;
    return health->auth_state!=JR_CHAIN_AUTH_NONE ||
        health->authenticated || health->auth_pending;
}

static int pnd_problem(int state)
{
    return state==1 || state==3 || state==6 || state<0 || state>7;
}

int jr_chain_recover(struct jr_chain_health *health,
                     struct jr_manual_usb *front, struct jr_lease *lease,
                     struct jr_pnd_session *pnd,
                     jr_oem_step drain, jr_oem_step resume, void *ctx)
{
    if (!health) return -1;
    int route_bad=route_problem(health);
    int auth_bad=auth_problem(health);
    const char *front_cause=route_bad ? "route-unhealthy" :
        (auth_bad ? "auth-unhealthy" : NULL);
    int pnd_bad=pnd_problem(health->pnd_state);
    if (!front_cause && !pnd_bad) return 0;

    if (front_cause) {
        if (front) {
            if (front->route!=JR_FRONT_STOCK || front->returning) {
                int rc=jr_manual_return_stock(front,front->attachment,
                                              drain,resume,ctx);
                if (rc!=JR_FRONT_STOCK) {
                    (void)jr_chain_health_add_recovery(
                        health,"front","return-oem-pending",front_cause);
                    return -1;
                }
                (void)jr_chain_health_add_recovery(
                    health,"front","return-oem",front_cause);
            }
            if (jr_front_recover(front,lease)<0) return -1;
        }
        (void)jr_chain_health_add_recovery(
            health,"front","reset-front",front_cause);
    }
    if (pnd_bad) {
        if (!pnd) {
            (void)jr_chain_health_add_recovery(
                health,"pnd","clear-session-pending","pnd-unhealthy");
            return -1;
        }
        jr_pnd_stop(pnd);
        memset(pnd,0,sizeof *pnd);
        (void)jr_chain_health_add_recovery(
            health,"pnd","clear-session","pnd-unhealthy");
    }
    (void)jr_chain_health_collect(health,front,pnd,health->startup_result,
                                  health->startup_stage,health->heap,
                                  health->heap_size);
    if (front && (route_problem(health)||auth_problem(health))) return -1;
    if (pnd && pnd_problem(health->pnd_state)) return -1;
    return 0;
}
