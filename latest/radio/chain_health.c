#include "chain_health.h"
#include "early_usb.h"
#include "pnd_session.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *route_name(int route)
{
    switch (route) {
    case JR_FRONT_WAIT: return "WAIT";
    case JR_FRONT_STOCK: return "STOCK";
    case JR_FRONT_NEGOTIATE: return "NEGOTIATE";
    case JR_FRONT_AUTH: return "AUTH";
    case JR_FRONT_CARPLAY: return "CARPLAY";
    default: return NULL;
    }
}

static const char *auth_state_name(int state)
{
    switch (state) {
    case JR_CHAIN_AUTH_NONE: return "none";
    case JR_CHAIN_AUTH_PENDING: return "pending";
    case JR_CHAIN_AUTH_VERIFIED: return "verified";
    default: return "unknown";
    }
}

static const char *pnd_state_name(int state)
{
    switch (state) {
    case 0: return "IDLE";
    case 1: return "WAITING";
    case 2: return "READY";
    case 3: return "CLOSED";
    case 4: return "PHONE_OUT";
    case 5: return "PND_OUT";
    case 6: return "IRQ_IN";
    case 7: return "PND_ACKED";
    default: return "UNKNOWN";
    }
}

void jr_chain_health_init(struct jr_chain_health *health)
{
    if (health) memset(health,0,sizeof *health);
}

int jr_chain_health_add_error(struct jr_chain_health *health, int code,
                              const char *source, const char *reason)
{
    if (!health || !source || !reason) return -1;
    if (health->error_count<JR_CHAIN_MAX_ERRORS) {
        struct jr_chain_error *row=&health->errors[health->error_count++];
        row->code=code;
        row->source=source;
        row->reason=reason;
        return 0;
    }
    memmove(&health->errors[0],&health->errors[1],
            (JR_CHAIN_MAX_ERRORS-1)*sizeof health->errors[0]);
    struct jr_chain_error *row=&health->errors[JR_CHAIN_MAX_ERRORS-1];
    row->code=code;
    row->source=source;
    row->reason=reason;
    return 0;
}

int jr_chain_health_add_recovery(struct jr_chain_health *health,
                                 const char *target, const char *action,
                                 const char *reason)
{
    if (!health || !target || !action || !reason) return -1;
    struct jr_chain_recovery *row;
    if (health->recovery_count<JR_CHAIN_MAX_RECOVERIES) {
        row=&health->recoveries[health->recovery_count++];
    } else {
        memmove(&health->recoveries[0],&health->recoveries[1],
                (JR_CHAIN_MAX_RECOVERIES-1)*sizeof health->recoveries[0]);
        row=&health->recoveries[JR_CHAIN_MAX_RECOVERIES-1];
    }
    row->event=health->recovery_count;
    row->target=target;
    row->action=action;
    row->reason=reason;
    return 0;
}

int jr_chain_health_collect(struct jr_chain_health *health,
                            const struct jr_manual_usb *front,
                            const struct jr_pnd_session *pnd,
                            int startup_result, const char *startup_stage,
                            const void *heap, size_t heap_size)
{
    if (!health) return -1;
    if (front) {
        health->route=front->route;
        health->key=front->attachment;
        health->route_reason=jr_front_reason_name(front);
        health->returning=front->returning;
        if (front->route==JR_FRONT_CARPLAY) {
            health->auth_state=JR_CHAIN_AUTH_VERIFIED;
            health->authenticated=1;
            health->auth_pending=0;
        } else if (front->route==JR_FRONT_AUTH) {
            health->auth_state=JR_CHAIN_AUTH_PENDING;
            health->authenticated=0;
            health->auth_pending=1;
        } else {
            health->auth_state=JR_CHAIN_AUTH_NONE;
            health->authenticated=0;
            health->auth_pending=0;
        }
        if (front->reason!=JR_FRONT_REASON_NONE)
            (void)jr_chain_health_add_error(health,-front->reason,"front",
                                            jr_front_reason_name(front));
    }
    if (pnd) {
        health->pnd_state=(int)pnd->state;
        health->pnd_generation=pnd->generation;
        health->pnd_epoch=pnd->epoch;
        health->pnd_sequence=pnd->sequence;
        health->pnd_consumed=pnd->consumed;
        health->pnd_tx=pnd->tx;
        health->pnd_pending=pnd->pending;
        health->pnd_irq_packet=pnd->irq_packet;
    }
    health->startup_result=startup_result;
    health->startup_stage=startup_stage ? startup_stage : "none";
    health->heap=heap;
    health->heap_size=heap_size;
    health->heap_aligned=heap && !((uintptr_t)heap & 15u);
    health->heap_ok=health->heap_aligned && heap_size>=4096;
    if (startup_result)
        (void)jr_chain_health_add_error(health,startup_result,"startup",
                                        health->startup_stage);
    if (!health->heap_ok)
        (void)jr_chain_health_add_error(health,-16,"startup","heap-invalid");
    return 0;
}

static int append(char *out, size_t cap, size_t *used, const char *fmt, ...)
{
    if (*used>=cap) return -1;
    va_list ap;
    va_start(ap,fmt);
    int n=vsnprintf(out+*used,cap-*used,fmt,ap);
    va_end(ap);
    if (n<0 || (size_t)n>=cap-*used) return -1;
    *used+=(size_t)n;
    return 0;
}

int jr_chain_health_json(const struct jr_chain_health *health, char *out,
                         size_t cap)
{
    if (!health || !out || !cap) return -1;
    const char *route=route_name(health->route);
    if (!route) return -1;
    const char *route_reason=health->route_reason ? health->route_reason : "none";
    size_t used=0;
    if (append(out,cap,&used,
               "{\"front\":{\"route\":\"%s\",\"key\":%u,"
               "\"route_reason\":\"%s\",\"returning\":%d,"
               "\"authentication\":{\"state\":\"%s\",\"authenticated\":%s,"
               "\"pending\":%s}},"
               "\"pnd\":{\"state\":\"%s\",\"state_code\":%d,"
               "\"generation\":%u,\"epoch\":%u,\"sequence\":%u,"
               "\"consumed\":%u,\"tx\":%u,\"pending\":%u,"
               "\"irq_packet\":%u},"
               "\"startup\":{\"result\":%d,\"stage\":\"%s\"},"
               "\"heap\":{\"address\":\"0x%lx\",\"size\":%lu,"
               "\"aligned\":%s,\"ok\":%s},"
               "\"last_errors\":[",
               route,(unsigned)health->key,route_reason,health->returning,
               auth_state_name(health->auth_state),
               health->authenticated ? "true" : "false",
               health->auth_pending ? "true" : "false",
               pnd_state_name(health->pnd_state),health->pnd_state,
               (unsigned)health->pnd_generation,(unsigned)health->pnd_epoch,
               (unsigned)health->pnd_sequence,(unsigned)health->pnd_consumed,
               (unsigned)health->pnd_tx,(unsigned)health->pnd_pending,
               (unsigned)health->pnd_irq_packet,
               health->startup_result,health->startup_stage,
               (unsigned long)(uintptr_t)health->heap,
               (unsigned long)health->heap_size,
               health->heap_aligned ? "true" : "false",
               health->heap_ok ? "true" : "false")<0) return -1;
    for (unsigned i=0;i<health->error_count;i++) {
        const struct jr_chain_error *err=&health->errors[i];
        if (append(out,cap,&used,
                   "%s{\"source\":\"%s\",\"code\":%d,\"reason\":\"%s\"}",
                   i ? "," : "",err->source ? err->source : "unknown",
                   err->code,err->reason ? err->reason : "unknown")<0)
            return -1;
    }
    if (append(out,cap,&used,"],\"recovery_actions\":[")<0) return -1;
    for (unsigned i=0;i<health->recovery_count;i++) {
        const struct jr_chain_recovery *rec=&health->recoveries[i];
        if (append(out,cap,&used,
                   "%s{\"event\":%u,\"target\":\"%s\",\"action\":\"%s\","
                   "\"reason\":\"%s\"}",
                   i ? "," : "",rec->event,
                   rec->target ? rec->target : "unknown",
                   rec->action ? rec->action : "unknown",
                   rec->reason ? rec->reason : "unknown")<0)
            return -1;
    }
    if (append(out,cap,&used,"]}")<0) return -1;
    return (int)used;
}
