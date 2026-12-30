#include "receiver407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

int jr_receiver407_start(struct jr_receiver407 *r,
                         const struct jr_provider407_boot_input *input,
                         const struct jr_assembly407_ops *ops,
                         struct jr_front_client *client,
                         const struct jr_front_config *front,
                         struct jr_boot407_status *status)
{
    if (!r || !input || !ops || !client || !front) {
        if (status) {
            status->result = JR_ASSEMBLY407_ERR_INPUT;
            status->stage = JR_BOOT407_STAGE_NONE;
            status->stage_name = "receiver-input";
        }
        return JR_ASSEMBLY407_ERR_INPUT;
    }
    clear_bytes(r, sizeof *r);
    int target = jr_assembly407_target_check(&r->assembly, &ops->target);
    if (target != 0) {
        if (status) {
            status->result = target;
            status->stage = JR_BOOT407_STAGE_NONE;
            status->stage_name = jr_target407_stage_name();
        }
        return target;
    }
    int prepared = jr_provider407_prepare(&r->provider, input, status);
    if (prepared != 0) return prepared;
    const struct jr_boot407_interface *boot =
        jr_provider407_interface(&r->provider);
    if (!boot) {
        jr_provider407_shutdown(&r->provider);
        if (status) {
            status->result = JR_PROVIDER407_ERR_STATE;
            status->stage = JR_BOOT407_STAGE_NONE;
            status->stage_name = "provider-state";
        }
        return JR_PROVIDER407_ERR_STATE;
    }
    r->assembly_ops = *ops;
    r->assembly_ops.boot = *boot;
    r->assembly_ops.boot.bridge = NULL;
    int result = jr_assembly407_cold_start(&r->assembly, &r->assembly_ops,
                                           client, front, status);
    if (result != 0) {
        jr_provider407_shutdown(&r->provider);
        return result;
    }
    r->started = 1;
    return 0;
}

int jr_receiver407_shutdown(struct jr_receiver407 *r)
{
    if (!r) return -1;
    if (!r->started) {
        jr_provider407_shutdown(&r->provider);
        return 0;
    }
    (void)jr_assembly407_shutdown(&r->assembly);
    r->started = 0;
    jr_provider407_shutdown(&r->provider);
    return 0;
}

int jr_receiver407_started(const struct jr_receiver407 *r)
{
    return r && r->started && jr_assembly407_booted(&r->assembly) ? 1 : 0;
}
