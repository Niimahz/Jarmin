#include "r8_board.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static unsigned supported_slots(const struct jr_r8_board_device *d)
{
    return d->hw->slot_mask ? d->hw->slot_mask : 2u;
}

static int route_check(struct jr_r8_board_device *d, unsigned slot,
                       uint32_t generation)
{
    if (d->hw->port0_route_slot)
        return d->hw->port0_route_slot(d->hw->ctx, slot, generation);
    if (!d->hw->port0_route) return -1;
    return d->hw->port0_route(d->hw->ctx, generation);
}

static int acquire(void *ctx, unsigned slot, uint32_t generation)
{
    struct jr_r8_board_device *d = ctx;
    if (!d || !d->hw || !d->hw->read16 || !d->hw->write16 ||
        (!d->hw->port0_route && !d->hw->port0_route_slot) || d->owned ||
        slot > 1 || !(supported_slots(d) & (1u << slot)) || !generation)
        return -1;
    uint16_t cfg = 0;
    if (d->hw->read16(d->hw->ctx, JR_R8_BOARD_REG_CFG, &cfg) != 0)
        return -1;
    if ((cfg & (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST)) !=
        (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST)) return -1;
    if (route_check(d, slot, generation) != 1) return -1;
    d->slot = slot;
    d->generation = generation;
    d->descriptors = NULL;
    d->ep0_handler = NULL;
    d->armed = 0;
    d->ep0_installed = 0;
    d->pulled_up = 0;
    d->owned = 1;
    return 0;
}

static int alive(void *ctx, unsigned slot, uint32_t generation)
{
    struct jr_r8_board_device *d = ctx;
    if (!d || !d->hw || !d->owned ||
        slot != d->slot || generation != d->generation) return 0;
    int route = route_check(d, slot, generation);
    if (route < 0) return -1;
    return route == 1 ? 1 : 0;
}

static int ordered_read(void *ctx, unsigned offset, uint16_t *value)
{
    struct jr_r8_board_device *d = ctx;
    if (!d || !d->hw || !d->hw->read16 || !value || !d->owned) return -1;
    return d->hw->read16(d->hw->ctx, offset, value) == 0 ? 0 : -1;
}

static int ordered_write(void *ctx, unsigned offset, uint16_t value)
{
    struct jr_r8_board_device *d = ctx;
    if (!d || !d->hw || !d->hw->write16 || !d->owned) return -1;
    return d->hw->write16(d->hw->ctx, offset, value) == 0 ? 0 : -1;
}

static int arm_device(struct jr_r8_board_device *d,
                      const struct jr_descriptor_set *set,
                      jr_r8_ep0_handler handler)
{
    if (!d || !d->owned || d->armed || !d->hw) return -1;
    if (set) {
        if (!handler || !set->entries || !set->count || !d->hw->ep0_install)
            return -1;
        if (d->hw->ep0_install(d->hw->ctx, set, handler) != 1) return -1;
        d->descriptors = set;
        d->ep0_handler = handler;
        d->ep0_installed = 1;
    } else if (d->descriptors && !d->ep0_installed) {
        if (!d->ep0_handler || !d->hw->ep0_install) return -1;
        if (d->hw->ep0_install(d->hw->ctx, d->descriptors,
                               d->ep0_handler) != 1) return -1;
        d->ep0_installed = 1;
    }
    if (!d->hw->pull_up || d->hw->pull_up(d->hw->ctx, 1) != 1) return -1;
    d->pulled_up = 1;
    d->armed = 1;
    return 0;
}

static int arm(void *ctx)
{
    return arm_device(ctx, NULL, NULL);
}

int jr_r8_board_arm_ep0(void *ctx, const struct jr_descriptor_set *set,
                        jr_r8_ep0_handler handler)
{
    if (!ctx || !set || !handler) return -1;
    return arm_device(ctx, set, handler);
}

static int finish(void *ctx)
{
    struct jr_r8_board_device *d = ctx;
    if (!d || !d->hw || !d->owned || !d->hw->pull_up ||
        !d->hw->drain || !d->hw->host_restore) return -1;
    if (d->pulled_up) {
        if (d->hw->pull_up(d->hw->ctx, 0) != 1) return -1;
        d->pulled_up = 0;
    }
    d->armed = 0;
    if (d->hw->drain(d->hw->ctx) != 1) return -1;
    if (d->hw->host_restore(d->hw->ctx) != 1) return -1;
    d->owned = 0;
    d->slot = 0;
    d->generation = 0;
    d->descriptors = NULL;
    d->ep0_handler = NULL;
    d->ep0_installed = 0;
    return 0;
}

static const struct rhb_bridge_v1 *bridge(void *ctx)
{
    struct jr_r8_board_device *d = ctx;
    return d ? d->bridge : NULL;
}

int jr_r8_board_init(struct jr_r8_board_device *d,
                     const struct jr_r8_board_hw *hw,
                     const struct rhb_bridge_v1 *bridge_value)
{
    if (!d || !hw || !hw->read16 || !hw->write16 ||
        (!hw->port0_route && !hw->port0_route_slot) ||
        (hw->slot_mask & ~3u) ||
        !hw->ep0_install || !hw->pull_up || !hw->drain ||
        !hw->host_restore || !bridge_value) return -1;
    clear_bytes(d, sizeof *d);
    d->hw = hw;
    d->bridge = bridge_value;
    d->board.acquire = acquire;
    d->board.alive = alive;
    d->board.read = ordered_read;
    d->board.write = ordered_write;
    d->board.arm = arm;
    d->board.finish = finish;
    d->board.bridge = bridge;
    return 0;
}
