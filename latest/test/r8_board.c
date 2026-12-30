#include "../usb/r8_board.h"
#include "../usb/ep0_descriptor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint16_t cfg, status;
    int read_fail, write_fail, write_calls;
    int route_ok, route_fail;
    uint32_t route_generation;
    int pulled;
    int ep0_fail, ep0_calls;
    const struct jr_descriptor_set *installed_set;
    jr_r8_ep0_handler installed_handler;
    int pull_up_fail, pull_up_calls;
    int drain_fail, drain_calls;
    int restore_fail, restore_calls;
    unsigned order[16];
    unsigned order_count;
};

static void order(struct fake *f, unsigned tag)
{
    assert(f->order_count < sizeof f->order / sizeof f->order[0]);
    f->order[f->order_count++] = tag;
}

static int read16(void *ctx, unsigned offset, uint16_t *value)
{
    struct fake *f = ctx;
    if (f->read_fail || !value) return -1;
    if (offset == JR_R8_BOARD_REG_CFG) {
        *value = f->cfg;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        *value = f->status;
        return 0;
    }
    return -1;
}

static int write16(void *ctx, unsigned offset, uint16_t value)
{
    struct fake *f = ctx;
    f->write_calls++;
    if (f->write_fail) return -1;
    if (offset == JR_R8_BOARD_REG_CFG) {
        if ((f->cfg ^ value) & JR_R8_BOARD_CFG_HOST)
            assert(!(f->cfg & 0x30));
        if (value & 0x10) assert(f->pulled && (f->status & 0x80));
        f->cfg = value;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        f->status = value;
        return 0;
    }
    return -1;
}

static int port0_route(void *ctx, uint32_t generation)
{
    struct fake *f = ctx;
    if (f->route_fail) return -1;
    return f->route_ok && generation == f->route_generation;
}

static int ep0_install(void *ctx, const struct jr_descriptor_set *set,
                       jr_r8_ep0_handler handler)
{
    struct fake *f = ctx;
    if (!set || !set->entries || !set->count || !handler || f->ep0_fail)
        return 0;
    f->ep0_calls++;
    f->installed_set = set;
    f->installed_handler = handler;
    order(f, 1);
    return 1;
}

static int pull_up(void *ctx, int enable)
{
    struct fake *f = ctx;
    f->pull_up_calls++;
    if (f->pull_up_fail) return 0;
    f->pulled = enable ? 1 : 0;
    order(f, enable ? 2 : 3);
    return 1;
}

static int drain(void *ctx)
{
    struct fake *f = ctx;
    f->drain_calls++;
    if (f->drain_fail) return 0;
    order(f, 4);
    return 1;
}

static int host_restore(void *ctx)
{
    struct fake *f = ctx;
    f->restore_calls++;
    if (f->restore_fail) return 0;
    f->cfg = 0x461;
    f->status = 0;
    order(f, 5);
    return 1;
}

static void init_hw(struct jr_r8_board_hw *hw, struct fake *f)
{
    memset(hw, 0, sizeof *hw);
    hw->ctx = f;
    hw->read16 = read16;
    hw->write16 = write16;
    hw->port0_route = port0_route;
    hw->ep0_install = ep0_install;
    hw->pull_up = pull_up;
    hw->drain = drain;
    hw->host_restore = host_restore;
}

static void init_fake(struct fake *f)
{
    memset(f, 0, sizeof *f);
    f->cfg = 0x461;
    f->route_ok = 1;
    f->route_generation = 7;
}

static int unused_ep0(const struct jr_descriptor_set *set,
                      const uint8_t *setup, unsigned max_packet,
                      struct jr_descriptor_reply *reply)
{
    (void)set;
    (void)setup;
    (void)max_packet;
    (void)reply;
    return -1;
}

int main(void)
{
    struct fake f;
    init_fake(&f);
    struct jr_r8_board_hw hw;
    init_hw(&hw, &f);
    struct rhb_bridge_v1 bridge;
    memset(&bridge, 0, sizeof bridge);
    struct jr_r8_board_device dev;
    memset(&dev, 0, sizeof dev);
    assert(jr_r8_board_init(NULL, &hw, &bridge) < 0);
    assert(jr_r8_board_init(&dev, NULL, &bridge) < 0);
    assert(jr_r8_board_init(&dev, &hw, NULL) < 0);
    struct jr_r8_board_hw bad = hw;
    bad.read16 = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.write16 = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.port0_route = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.ep0_install = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.pull_up = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.drain = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    bad = hw;
    bad.host_restore = NULL;
    assert(jr_r8_board_init(&dev, &bad, &bridge) < 0);
    assert(jr_r8_board_init(&dev, &hw, &bridge) == 0);
    assert(dev.board.acquire && dev.board.alive && dev.board.read &&
           dev.board.write && dev.board.arm && dev.board.finish &&
           dev.board.bridge);
    assert(dev.board.bridge(&dev) == &bridge);
    assert(dev.board.bridge(NULL) == NULL);
    assert(dev.board.alive(&dev, 1, 7) == 0);
    uint16_t v = 0;
    assert(dev.board.read(&dev, 0, &v) < 0);
    assert(dev.board.write(&dev, 0, 0x440) < 0);

    assert(dev.board.acquire(&dev, 0, 7) < 0 && !dev.owned);
    assert(dev.board.acquire(&dev, 1, 0) < 0 && !dev.owned);
    f.route_ok = 0;
    assert(dev.board.acquire(&dev, 1, 7) < 0 && !dev.owned);
    f.route_ok = 1;
    f.cfg = 0x061;
    assert(dev.board.acquire(&dev, 1, 7) < 0 && !dev.owned);
    f.cfg = 0x461;
    f.read_fail = 1;
    assert(dev.board.acquire(&dev, 1, 7) < 0 && !dev.owned);
    f.read_fail = 0;
    f.route_fail = 1;
    assert(dev.board.acquire(&dev, 1, 7) < 0 && !dev.owned);
    f.route_fail = 0;
    assert(dev.board.acquire(&dev, 1, 7) == 0 && dev.owned &&
           dev.slot == 1 && dev.generation == 7);
    assert(dev.board.acquire(&dev, 1, 8) < 0 && dev.generation == 7);

    assert(dev.board.read(&dev, 0, &v) == 0 && v == 0x461);
    assert(dev.board.read(&dev, 0x40, &v) == 0 && v == 0);
    assert(dev.board.read(&dev, 0, NULL) < 0);
    assert(dev.board.read(&dev, 0x20, &v) < 0);
    f.read_fail = 1;
    assert(dev.board.read(&dev, 0, &v) < 0);
    f.read_fail = 0;
    assert(dev.board.write(&dev, 0, 0x440) == 0 && f.cfg == 0x440);
    f.write_fail = 1;
    assert(dev.board.write(&dev, 0, 0x400) < 0 && f.cfg == 0x440);
    f.write_fail = 0;

    assert(dev.board.alive(&dev, 1, 7) == 1);
    assert(dev.board.alive(&dev, 1, 8) == 0);
    assert(dev.board.alive(&dev, 0, 7) == 0);
    f.route_ok = 0;
    assert(dev.board.alive(&dev, 1, 7) == 0);
    f.route_ok = 1;
    f.route_fail = 1;
    assert(dev.board.alive(&dev, 1, 7) == -1);
    f.route_fail = 0;

    f.order_count = 0;
    assert(dev.board.arm(&dev) == 0);
    assert(dev.armed && dev.pulled_up && f.pulled &&
           f.pull_up_calls == 1 && f.order_count == 1 && f.order[0] == 2);
    assert(dev.board.arm(&dev) < 0);
    struct jr_descriptor entry;
    memset(&entry, 0, sizeof entry);
    struct jr_descriptor_set set = {&entry, 1};
    assert(jr_r8_board_arm_ep0(&dev, &set, unused_ep0) < 0);
    f.drain_fail = 1;
    assert(dev.board.finish(&dev) < 0);
    assert(dev.owned && !dev.armed && !dev.pulled_up &&
           f.pull_up_calls == 2 && f.drain_calls == 1 &&
           f.restore_calls == 0);
    f.drain_fail = 0;
    f.restore_fail = 1;
    assert(dev.board.finish(&dev) < 0);
    assert(dev.owned && f.drain_calls == 2 && f.restore_calls == 1);
    f.restore_fail = 0;
    assert(dev.board.finish(&dev) == 0);
    assert(!dev.owned && dev.slot == 0 && dev.generation == 0 &&
           !dev.descriptors && !dev.ep0_handler);
    assert(f.cfg == 0x461 && f.restore_calls == 2);
    unsigned before = f.order_count;
    assert(f.order[0] == 2 && f.order[1] == 3);
    assert(f.order[before - 2] == 4 && f.order[before - 1] == 5);
    assert(dev.board.finish(&dev) < 0);

    f.route_generation = 9;
    assert(dev.board.acquire(&dev, 1, 9) == 0);
    f.ep0_fail = 1;
    assert(jr_r8_board_arm_ep0(&dev, &set, unused_ep0) < 0);
    assert(!dev.armed && f.ep0_calls == 0 && f.pull_up_calls == 2);
    f.ep0_fail = 0;
    assert(jr_r8_board_arm_ep0(&dev, NULL, unused_ep0) < 0);
    assert(jr_r8_board_arm_ep0(&dev, &set, NULL) < 0);
    struct jr_descriptor_set empty = {NULL, 1};
    assert(jr_r8_board_arm_ep0(&dev, &empty, unused_ep0) < 0);
    before = f.order_count;
    assert(jr_r8_board_arm_ep0(&dev, &set, unused_ep0) == 0);
    assert(dev.armed && dev.pulled_up && f.ep0_calls == 1 &&
           f.installed_set == &set && f.installed_handler == unused_ep0);
    assert(f.order[before] == 1 && f.order[before + 1] == 2);
    assert(dev.board.finish(&dev) == 0);

    /* Existing r8_role state machine over this production board layer. */
    struct fake g;
    init_fake(&g);
    g.route_generation = 7;
    struct jr_r8_board_hw hw2;
    init_hw(&hw2, &g);
    struct rhb_bridge_v1 bridge2;
    memset(&bridge2, 0, sizeof bridge2);
    struct jr_r8_board_device dev2;
    assert(jr_r8_board_init(&dev2, &hw2, &bridge2) == 0);
    struct jr_r8 r = {
        .ops = &dev2.board, .ctx = &dev2, .descriptors = &set,
        .arm_ep0 = jr_r8_board_arm_ep0
    };
    const struct rhb_bridge_v1 *out = NULL;
    assert(jr_r8_roles.begin(&r, 1, 7) == 0);
    assert(g.cfg == 0x401 && g.pulled && dev2.armed &&
           g.installed_handler == jr_ep0_descriptor);
    assert(jr_r8_roles.poll(&r, 1, 7, &out) == 0 && !out);
    g.status = 0x80;
    assert(jr_r8_roles.poll(&r, 1, 7, &out) == 0 && g.cfg == 0x411);
    g.status = 0xa0;
    assert(jr_r8_roles.poll(&r, 1, 7, &out) == 0);
    g.status = 0xb0;
    assert(jr_r8_roles.poll(&r, 1, 7, &out) == 1 && out == &bridge2);
    g.route_ok = 0;
    assert(jr_r8_roles.poll(&r, 1, 7, &out) < 0 && !out);
    g.route_ok = 1;
    assert(jr_r8_roles.restore(&r, 1, 7) == 0);
    assert(!r.owned && !dev2.owned && g.cfg == 0x461 && !g.pulled);
    assert(g.drain_calls == 1 && g.restore_calls == 1);

    /* Read-only dashboard probe: route/ready/error states, no writes or
     * ownership changes. */
    struct jr_r8_board_probe probe;
    assert(jr_r8_board_probe_readonly(NULL, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_UNAVAILABLE &&
           !strcmp(probe.reason, "dashboard unavailable"));
    assert(jr_r8_board_probe_readonly(&dev, 0, 7, NULL) < 0);

    struct jr_r8_board_hw hw3 = hw;
    hw3.slot_mask = 3;
    struct jr_r8_board_device probe_dev;
    assert(jr_r8_board_init(&probe_dev, &hw3, &bridge) == 0);
    f.write_fail = 0;
    f.route_ok = 1;
    f.route_fail = 0;
    f.route_generation = 7;
    f.cfg = 0x461;
    unsigned writes = f.write_calls;
    unsigned pull_before = f.pull_up_calls;
    unsigned drain_before = f.drain_calls;
    unsigned restore_before = f.restore_calls;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_OK && probe.route == 1 &&
           probe.connected == 1 && probe.ready == 1 && probe.owned == 0 &&
           probe.have_cfg == 1 && probe.cfg == 0x461 &&
           !strcmp(probe.reason, "slot0 route ok"));
    assert(!probe_dev.owned && f.cfg == 0x461 &&
           f.pull_up_calls == pull_before && f.drain_calls == drain_before &&
           f.restore_calls == restore_before && f.write_calls == writes);

    f.route_fail = 1;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_ROUTE_ERROR &&
           probe.route == -1 && !probe.connected && !probe.ready &&
           !strcmp(probe.reason, "route error"));
    f.route_fail = 0;
    f.route_ok = 0;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_ROUTE_PENDING &&
           probe.route == 0 && !probe.connected &&
           !strcmp(probe.reason, "route pending"));
    f.route_ok = 1;
    f.cfg = 0x061;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_NOT_READY &&
           probe.connected && !probe.ready &&
           !strcmp(probe.reason, "port not ready"));
    f.cfg = 0x461;
    f.read_fail = 1;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_IO_ERROR &&
           !strcmp(probe.reason, "r8 io error"));
    f.read_fail = 0;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 0, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_UNAVAILABLE &&
           !strcmp(probe.reason, "no generation"));
    struct jr_r8_board_hw no_route = hw3;
    no_route.port0_route = NULL;
    probe_dev.hw = &no_route;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_UNAVAILABLE &&
           !strcmp(probe.reason, "r8 callback missing"));
    probe_dev.hw = &hw3;
    hw3.slot_mask = 2;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_UNAVAILABLE &&
           !strcmp(probe.reason, "slot unavailable"));
    hw3.slot_mask = 3;
    f.route_generation = 7;
    assert(probe_dev.board.acquire(&probe_dev, 0, 7) == 0);
    unsigned pull_owned = f.pull_up_calls;
    unsigned drain_owned = f.drain_calls;
    unsigned restore_owned = f.restore_calls;
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_OK && probe.owned == 1);
    assert(jr_r8_board_probe_readonly(&probe_dev, 0, 8, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_STALE_GENERATION &&
           probe.owned == 1 && !strcmp(probe.reason, "generation mismatch"));
    assert(probe_dev.owned && probe_dev.slot == 0 &&
           probe_dev.generation == 7 && f.pull_up_calls == pull_owned &&
           f.drain_calls == drain_owned && f.restore_calls == restore_owned);
    assert(jr_r8_board_probe_readonly(&probe_dev, 1, 7, &probe) == 0);
    assert(probe.state == JR_R8_BOARD_PROBE_ROUTE_PENDING &&
           !strcmp(probe.reason, "route on other slot"));
    assert(probe_dev.board.finish(&probe_dev) == 0);

    puts("PASS r8_board: PORT0 acquire/alive, ordered 16-bit access, "
         "EP0/pull-up arm, drain/host restore and bridge lookup");
    return 0;
}
