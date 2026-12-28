#ifndef JR_CHAIN_RECOVER_H
#define JR_CHAIN_RECOVER_H
#include "chain_health.h"
#include "early_usb.h"

struct jr_lease;
struct jr_pnd_session;

/* Inspect a chain-health snapshot, return an unhealthy front/auth path to
 * OEM, reset stale front/lease state and clear an unhealthy PND session.
 * Recovery actions are appended to the health report. Returns 0 when the
 * chain is stable after the call, -1 when an action is pending or invalid. */
int jr_chain_recover(struct jr_chain_health *, struct jr_manual_usb *,
                     struct jr_lease *, struct jr_pnd_session *,
                     jr_oem_step drain, jr_oem_step resume, void *ctx);
#endif
