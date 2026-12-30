#ifndef JR_RECEIVER407_H
#define JR_RECEIVER407_H
#include "assembly407.h"
#include "provider407.h"

/* Production composition root for the Garmin 4.07 receiver. It binds the boot
 * provider interface once and hands it to assembly407, so the provider boot
 * path and every production module prepared by assembly407 are reachable from
 * one entry point instead of two disconnected cold-start implementations.
 * Board-specific hardware callbacks remain in ops supplied by the platform
 * provider; missing optional hardware is not invented here. */
struct jr_receiver407 {
    struct jr_provider407 provider;
    struct jr_assembly407 assembly;
    struct jr_assembly407_ops assembly_ops;
    int started;
};

int jr_receiver407_start(struct jr_receiver407 *,
                         const struct jr_provider407_boot_input *,
                         const struct jr_assembly407_ops *,
                         struct jr_front_client *,
                         const struct jr_front_config *,
                         struct jr_boot407_status *);
int jr_receiver407_shutdown(struct jr_receiver407 *);
int jr_receiver407_started(const struct jr_receiver407 *);
#endif
