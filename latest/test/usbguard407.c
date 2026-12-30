#include "../usb/usbguard407.h"
#include "../usb/r8_board.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    unsigned phone_count;
    int count_result, count_advance, count_calls;
    int read_fail, read_advance, read_give, orig_read_calls;
    int send_fail, send_advance, orig_write_calls;
    int close_result, close_calls, open_result, open_calls;
    int ready_result, ready_calls, keep_calls, restore_calls;
    struct jr_device_stream stream;
    struct jr_device_stream new_stream;
    uint16_t cfg, status;
    int route_ok, route_fail, route_generation;
    int pulled, pull_up_fail, drain_fail, host_restore_fail;
    int ep0_calls, pull_up_calls, drain_calls, host_restore_calls;
    unsigned order[512], order_count;
    struct rhb_bridge_v1 bridge;
    struct jr_r8_board_hw hw;
    struct jr_r8_board_device board;
    struct jr_usbguard407_ops ops;
    struct jr_usbguard407 guard;
};

static struct fake f;

static void mark(unsigned tag)
{
    assert(f.order_count < sizeof f.order / sizeof f.order[0]);
    f.order[f.order_count++] = tag;
}

static uint32_t time_ms(void *ctx)
{
    assert(ctx == &f);
    return f.now;
}

static int count_phones(void *ctx, unsigned *count)
{
    assert(ctx == &f && count);
    f.count_calls++;
    f.now += (uint32_t)f.count_advance;
    if (!f.count_result) return 0;
    *count = f.phone_count;
    return 1;
}

static int orig_receive(void *ctx, uint8_t *buf, size_t n, int timeout,
                        size_t *used)
{
    (void)timeout;
    assert(ctx == &f && buf && used && n > 0);
    f.orig_read_calls++;
    f.now += (uint32_t)f.read_advance;
    if (f.read_fail) return -1;
    size_t got = (size_t)f.read_give;
    if (got > n) got = n;
    for (size_t i = 0; i < got; i++) buf[i] = (uint8_t)(0x40 + i);
    *used = got;
    return 0;
}

static int orig_send(void *ctx, const uint8_t *data, size_t n, size_t *done)
{
    assert(ctx == &f && data && done);
    f.orig_write_calls++;
    f.now += (uint32_t)f.send_advance;
    if (f.send_fail) return 0;
    *done = n;
    return 1;
}

static int session_close(void *ctx)
{
    assert(ctx == &f);
    f.close_calls++;
    mark(2);
    return f.close_result;
}

static int session_open(void *ctx)
{
    assert(ctx == &f);
    f.open_calls++;
    mark(8);
    if (!f.open_result) return 0;
    memset(&f.new_stream, 0, sizeof f.new_stream);
    f.new_stream.ctx = &f;
    f.new_stream.receive = orig_receive;
    f.new_stream.send = orig_send;
    return jr_usbguard407_bind_stream(&f.guard, &f.new_stream);
}

static int session_ready(void *ctx)
{
    assert(ctx == &f);
    f.ready_calls++;
    return f.ready_result;
}

static int oem_keep(void *ctx)
{
    assert(ctx == &f);
    f.keep_calls++;
    mark(1);
    return 1;
}

static int oem_restore(void *ctx)
{
    assert(ctx == &f);
    f.restore_calls++;
    mark(3);
    return 1;
}

static int read16(void *ctx, unsigned offset, uint16_t *value)
{
    struct fake *x = ctx;
    if (!x || !value) return -1;
    if (offset == JR_R8_BOARD_REG_CFG) {
        *value = x->cfg;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        *value = x->status;
        return 0;
    }
    return -1;
}

static int write16(void *ctx, unsigned offset, uint16_t value)
{
    struct fake *x = ctx;
    if (!x) return -1;
    if (offset == JR_R8_BOARD_REG_CFG) {
        x->cfg = value;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        x->status = value;
        return 0;
    }
    return -1;
}

static int port0_route(void *ctx, uint32_t generation)
{
    struct fake *x = ctx;
    if (x->route_fail) return -1;
    return x->route_ok && generation == (uint32_t)x->route_generation;
}

static int ep0_install(void *ctx, const struct jr_descriptor_set *set,
                       jr_r8_ep0_handler handler)
{
    struct fake *x = ctx;
    if (!set || !set->entries || !set->count || !handler) return 0;
    x->ep0_calls++;
    mark(7);
    return 1;
}

static int pull_up(void *ctx, int enable)
{
    struct fake *x = ctx;
    x->pull_up_calls++;
    if (x->pull_up_fail) return 0;
    x->pulled = enable ? 1 : 0;
    mark(enable ? 7 : 4);
    return 1;
}

static int drain(void *ctx)
{
    struct fake *x = ctx;
    x->drain_calls++;
    if (x->drain_fail) return 0;
    mark(5);
    return 1;
}

static int host_restore(void *ctx)
{
    struct fake *x = ctx;
    x->host_restore_calls++;
    if (x->host_restore_fail) return 0;
    x->cfg = JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST;
    x->status = 0;
    mark(6);
    return 1;
}

static void setup_ops(unsigned max_resets)
{
    f.ops.ctx = &f;
    f.ops.time_ms = time_ms;
    f.ops.count_phones = count_phones;
    f.ops.board = &f.board;
    f.ops.slot = 1;
    f.ops.generation = 7;
    f.ops.session_close = session_close;
    f.ops.session_open = session_open;
    f.ops.session_ready = session_ready;
    f.ops.oem_keep = oem_keep;
    f.ops.oem_restore = oem_restore;
    f.ops.stall_ms = 100;
    f.ops.retry_ms = 50;
    f.ops.error_limit = 2;
    f.ops.max_resets = max_resets;
}

static void init_board(void)
{
    f.hw.ctx = &f;
    f.hw.read16 = read16;
    f.hw.write16 = write16;
    f.hw.port0_route = port0_route;
    f.hw.ep0_install = ep0_install;
    f.hw.pull_up = pull_up;
    f.hw.drain = drain;
    f.hw.host_restore = host_restore;
    memset(&f.bridge, 0, sizeof f.bridge);
    assert(jr_r8_board_init(&f.board, &f.hw, &f.bridge) == 0);
    assert(f.board.board.acquire(&f.board, 1, 7) == 0);
    assert(f.board.board.arm(&f.board) == 0);
    assert(f.board.owned && f.board.armed && f.pulled);
}

static void setup(unsigned max_resets)
{
    memset(&f, 0, sizeof f);
    f.now = 1000;
    f.phone_count = 1;
    f.count_result = 1;
    f.read_give = 4;
    f.ready_result = 1;
    f.close_result = 1;
    f.open_result = 1;
    f.route_ok = 1;
    f.route_generation = 7;
    f.cfg = JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST;
    init_board();
    setup_ops(max_resets);
    assert(jr_usbguard407_init(&f.guard, &f.ops) == 0);
}

static void setup_auto(unsigned max_resets, uint32_t restart_ms,
                       unsigned max_restarts)
{
    setup(max_resets);
    f.ops.restart_ms = restart_ms;
    f.ops.max_restarts = max_restarts;
    assert(jr_usbguard407_init(&f.guard, &f.ops) == 0);
}

static void bind_initial(void)
{
    f.stream.ctx = &f;
    f.stream.receive = orig_receive;
    f.stream.send = orig_send;
    assert(jr_usbguard407_bind_stream(&f.guard, &f.stream) == 1);
}

static void drive_to_failed(void)
{
    bind_initial();
    unsigned phones = 0;
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
}

static void test_init_and_healthy_link(void)
{
    setup(3);
    assert(jr_usbguard407_init(NULL, &f.ops) < 0);
    assert(jr_usbguard407_init(&f.guard, NULL) < 0);
    struct jr_usbguard407_ops bad = f.ops;
    bad.time_ms = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.count_phones = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.board = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.session_close = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.session_open = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.session_ready = NULL;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.slot = 2;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.slot = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) == 0);
    bad = f.ops;
    bad.generation = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.stall_ms = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.retry_ms = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.error_limit = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.error_limit = 33;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.max_resets = 0;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.max_resets = 33;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.restart_ms = 100;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.max_restarts = 2;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.restart_ms = 100;
    bad.max_restarts = 33;
    assert(jr_usbguard407_init(&f.guard, &bad) < 0);
    bad = f.ops;
    bad.restart_ms = 100;
    bad.max_restarts = 2;
    assert(jr_usbguard407_init(&f.guard, &bad) == 0);

    setup(3);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_IDLE);
    assert(!jr_usbguard407_healthy(&f.guard));
    bind_initial();
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(jr_usbguard407_healthy(&f.guard));
    assert(jr_usbguard407_update(&f.guard) == 1);

    unsigned phones = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 1 && phones == 1);
    uint8_t buf[8];
    size_t used = 0;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == 0 &&
           used == 4 && buf[0] == 0x40 && buf[3] == 0x43);
    size_t done = 0;
    const uint8_t data[4] = {1, 2, 3, 4};
    assert(f.stream.send(f.stream.ctx, data, 4, &done) == 1 && done == 4);

    /* One count error is tolerated; success resets the streak. */
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.guard.errors == 1 && f.guard.consecutive_errors == 1);
    f.count_result = 1;
    assert(jr_usbguard407_count(&f.guard, &phones) == 1);
    assert(f.guard.consecutive_errors == 0);
    assert(f.close_calls == 0 && f.keep_calls == 0 &&
           f.restore_calls == 0 && f.guard.resets == 0);
}

static void test_stall_and_successful_reset(void)
{
    setup(2);
    bind_initial();
    uint8_t buf[8];
    size_t used = 0;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == 0);
    int reads = f.orig_read_calls;

    /* A read callback exceeding the stall budget fences the link. */
    f.read_advance = 101;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.stalls == 1 && f.guard.faults == 1);
    f.read_advance = 0;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(f.orig_read_calls == reads + 1);

    int pulls = f.pull_up_calls;
    int drains = f.drain_calls;
    int restores = f.host_restore_calls;
    f.order_count = 0;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.keep_calls == 1 && f.close_calls == 1 &&
           f.restore_calls == 1);
    assert(f.order[0] == 1 && f.order[1] == 2 && f.order[2] == 3);
    assert(f.pull_up_calls == pulls + 2 && f.pulled &&
           f.drain_calls == drains + 1 &&
           f.host_restore_calls == restores + 1);
    assert(f.guard.board_resets == 1 && f.guard.resets == 1 &&
           f.guard.sessions_closed == 1 && f.guard.sessions_opened == 0);
    assert(f.board.owned && f.board.armed && f.pulled);

    /* Not ready yet: stays waiting without opening the session. */
    f.ready_result = 0;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.open_calls == 0 && f.guard.sessions_opened == 0);
    f.ready_result = 1;
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.open_calls == 1 && f.guard.sessions_opened == 1);
    assert(f.order[f.order_count - 1] == 8);

    /* New stream works; the old stream stays fenced and consumes no data. */
    reads = f.orig_read_calls;
    assert(f.new_stream.receive(f.new_stream.ctx, buf, sizeof buf, 25,
                                &used) == 0 && used == 4);
    assert(f.orig_read_calls == reads + 1);
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(f.orig_read_calls == reads + 1);

    size_t done = 0;
    const uint8_t data[2] = {9, 8};
    f.send_advance = 101;
    assert(f.new_stream.send(f.new_stream.ctx, data, 2, &done) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.stalls == 2);
}

static void test_count_and_write_stalls(void)
{
    setup(2);
    bind_initial();
    unsigned phones = 0;
    f.count_advance = 101;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.stalls == 1 && f.count_calls == 1);

    setup(2);
    bind_initial();
    size_t done = 0;
    const uint8_t data[2] = {1, 2};
    f.send_advance = 101;
    assert(f.stream.send(f.stream.ctx, data, 2, &done) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.stalls == 1 && f.guard.writes == 1);
}

static void test_repeated_errors_bounded_retries(void)
{
    setup(2);
    bind_initial();
    unsigned phones = 0;
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.errors == 2 && f.guard.faults == 1);

    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 1 && f.guard.board_resets == 1);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_RETRY_WAIT);
    assert(f.guard.open_failures == 1 && f.open_calls == 1);
    int closes = f.close_calls;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.close_calls == closes);

    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 2 && f.guard.board_resets == 2);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.open_failures == 2);

    closes = f.close_calls;
    unsigned resets = f.guard.board_resets;
    int opens = f.open_calls;
    for (unsigned i = 0; i < 20; i++) {
        f.now += 1000;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.close_calls == closes && f.guard.board_resets == resets &&
           f.open_calls == opens);
    assert(f.board.owned && f.board.armed);
}

static void test_reset_failure_is_bounded(void)
{
    setup(1);
    bind_initial();
    uint8_t data[1] = {1};
    size_t done = 0;
    f.send_fail = 1;
    assert(f.stream.send(f.stream.ctx, data, 1, &done) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);

    f.drain_fail = 1;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.reset_failures == 1 && f.guard.board_failures == 1 &&
           f.guard.board_resets == 0 && f.guard.recovery_attempts == 1);
    int drains = f.drain_calls;
    f.now += 1000;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.drain_calls == drains);
}

static void test_clean_detach_and_reconnect(void)
{
    setup(3);
    f.now = 1000;
    bind_initial();
    assert(f.ready_result == 1);
    unsigned gen1 = jr_usbguard407_generation(&f.guard);
    int reads = f.orig_read_calls;
    uint8_t buf[8];
    size_t used = 0;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == 0);
    assert(f.orig_read_calls == reads + 1);

    f.ready_result = 0;
    f.now = 2000;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    assert(f.guard.detaches == 1 && f.guard.reconnects == 0);
    assert(f.keep_calls == 1 && f.close_calls == 1 &&
           f.restore_calls == 1 && f.guard.sessions_closed == 1);
    assert(f.guard.board_resets == 0 && f.pull_up_calls == 1 &&
           f.drain_calls == 0 && f.host_restore_calls == 0);
    reads = f.orig_read_calls;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(f.orig_read_calls == reads);
    assert(f.open_calls == 0);

    f.now = 2050;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    assert(f.open_calls == 0);

    f.ready_result = 1;
    f.now = 2100;
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.open_calls == 1 && f.guard.reconnects == 1 &&
           f.guard.sessions_opened == 1);
    assert(jr_usbguard407_generation(&f.guard) > gen1);
    assert(f.guard.board_resets == 0 && f.pull_up_calls == 1);
    reads = f.orig_read_calls;
    assert(f.new_stream.receive(f.new_stream.ctx, buf, sizeof buf, 25,
                                &used) == 0 && used == 4);
    assert(f.orig_read_calls == reads + 1);
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(f.orig_read_calls == reads + 1);

    unsigned gen2 = jr_usbguard407_generation(&f.guard);
    f.ready_result = 0;
    f.now = 2200;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    assert(f.close_calls == 2 && f.guard.detaches == 2);
    f.ready_result = 1;
    f.now = 2300;
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(f.open_calls == 2 && f.guard.reconnects == 2);
    assert(jr_usbguard407_generation(&f.guard) > gen2);
    assert(f.guard.board_resets == 0 && f.pull_up_calls == 1);
}

static void test_long_disconnect_bounded(void)
{
    setup(2);
    f.now = 5000;
    bind_initial();
    f.ready_result = 0;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    assert(f.guard.detaches == 1 && f.close_calls == 1);
    f.now = 5099;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    f.now = 5100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.detach_failures == 1 && f.open_calls == 0);
    int closes = f.close_calls;
    for (unsigned i = 0; i < 20; i++) {
        f.now += 1000;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.close_calls == closes && f.open_calls == 0 &&
           f.guard.detaches == 1);
}

static void test_reconnect_open_failure_bounded(void)
{
    setup(2);
    f.now = 6000;
    bind_initial();
    f.ready_result = 0;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    f.ready_result = 1;
    f.open_result = 0;
    f.now = 6010;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.open_calls == 1 && f.guard.open_failures == 1 &&
           f.guard.detach_attempts == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_DETACHED);
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.open_calls == 1);
    f.now = 6060;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.open_calls == 2 && f.guard.open_failures == 2 &&
           f.guard.detach_attempts == 2);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.detach_failures == 1);
    f.now += 1000;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(f.open_calls == 2);
}

static void test_restart_from_failed(void)
{
    setup(2);
    bind_initial();
    unsigned gen0 = jr_usbguard407_generation(&f.guard);
    unsigned phones = 0;
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.recovery_attempts == 2 && f.guard.open_failures == 2);

    assert(jr_usbguard407_restart(NULL) == 0);
    assert(jr_usbguard407_restart(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(jr_usbguard407_restart(&f.guard) == 0);
    assert(f.guard.errors == 0 && f.guard.faults == 0 &&
           f.guard.stalls == 0 && f.guard.resets == 0 &&
           f.guard.reset_failures == 0 && f.guard.board_resets == 0 &&
           f.guard.board_failures == 0 && f.guard.sessions_closed == 0 &&
           f.guard.sessions_opened == 0 && f.guard.open_failures == 0 &&
           f.guard.detaches == 0 && f.guard.reconnects == 0 &&
           f.guard.detach_failures == 0 && f.guard.detach_attempts == 0 &&
           f.guard.recovery_attempts == 0 &&
           f.guard.consecutive_errors == 0 && f.guard.stabilizing == 0 &&
           f.guard.have_progress == 0 && f.guard.links_opened == 0 &&
           f.guard.link_faults == 0 && f.guard.reads == 0 &&
           f.guard.writes == 0 && f.guard.counts == 0 &&
           f.guard.oem_keeps == 0 && f.guard.oem_restores == 0);
    assert(jr_usbguard407_generation(&f.guard) == gen0);

    f.open_result = 1;
    f.ready_result = 1;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 1 && f.guard.board_resets == 1 &&
           f.guard.resets == 1 && f.guard.sessions_closed == 1 &&
           f.guard.oem_keeps == 1 && f.guard.oem_restores == 1);
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.guard.sessions_opened == 1 && f.guard.open_failures == 0 &&
           f.guard.links_opened == 1);
    unsigned gen1 = jr_usbguard407_generation(&f.guard);
    assert(gen1 > gen0);

    uint8_t buf[8];
    size_t used = 0;
    int reads = f.orig_read_calls;
    assert(f.stream.receive(f.stream.ctx, buf, sizeof buf, 25, &used) == -1);
    assert(f.orig_read_calls == reads && f.guard.reads == 0);
    assert(f.new_stream.receive(f.new_stream.ctx, buf, sizeof buf, 25,
                                &used) == 0 && used == 4);
    assert(f.orig_read_calls == reads + 1 && f.guard.reads == 1);
}

static void test_restart_failures_remain_bounded(void)
{
    setup(2);
    bind_initial();
    unsigned phones = 0;
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(jr_usbguard407_restart(&f.guard) == 1);
    assert(f.guard.errors == 0 && f.guard.board_resets == 0 &&
           f.guard.open_failures == 0 && f.guard.recovery_attempts == 0);

    /* Phone still absent after restart: retries stay bounded in FAILED. */
    f.open_result = 1;
    f.ready_result = 0;
    f.now = 5000;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 1 && f.guard.board_resets == 1);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_RETRY_WAIT);
    assert(f.guard.recovery_attempts == 1);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 2 && f.guard.board_resets == 2);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.open_failures == 0 && f.guard.sessions_opened == 0);
    unsigned resets = f.guard.board_resets;
    int opens = f.open_calls;
    for (unsigned i = 0; i < 10; i++) {
        f.now += 1000;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.board_resets == resets && f.open_calls == opens &&
           f.guard.sessions_opened == 0);

    /* Reconnect session-open failure after restart is bounded as well. */
    setup(2);
    bind_initial();
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(jr_usbguard407_restart(&f.guard) == 1);
    f.open_result = 0;
    f.ready_result = 1;
    f.now = 7000;
    int opens_before = f.open_calls;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_RETRY_WAIT);
    assert(f.open_calls == opens_before + 1 &&
           f.guard.open_failures == 1 && f.guard.sessions_opened == 0);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 2 && f.guard.board_resets == 2);
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.open_calls == opens_before + 2 &&
           f.guard.open_failures == 2 && f.guard.sessions_opened == 0);
    opens = f.open_calls;
    resets = f.guard.board_resets;
    int closes = f.close_calls;
    for (unsigned i = 0; i < 10; i++) {
        f.now += 1000;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.open_calls == opens && f.guard.board_resets == resets &&
           f.close_calls == closes);
}

static void test_auto_restart_success(void)
{
    setup_auto(2, 200, 2);
    drive_to_failed();
    assert(f.guard.auto_restart_armed && !f.guard.auto_restart_exhausted &&
           f.guard.auto_restart_cycles == 0 &&
           f.guard.auto_restart_at_ms == f.now + 200);
    f.now += 199;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.auto_restarts == 0 && f.guard.auto_restart_cycles == 0);

    f.now += 1;
    f.open_result = 1;
    f.ready_result = 1;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.auto_restart_cycles == 1 &&
           f.guard.auto_restarts == 1 &&
           !f.guard.auto_restart_armed &&
           !f.guard.auto_restart_exhausted &&
           f.guard.auto_restart_at_ms == 0);
    assert(f.guard.errors == 0 && f.guard.board_resets == 0 &&
           f.guard.sessions_opened == 0);
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(f.guard.recovery_attempts == 1 && f.guard.board_resets == 1);
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.guard.sessions_opened == 1 &&
           f.guard.auto_restart_cycles == 0 &&
           !f.guard.auto_restart_armed &&
           !f.guard.auto_restart_exhausted &&
           f.guard.auto_restart_at_ms == 0);
    f.now += 200;
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
}

static void test_auto_restart_bounded_and_manual_reset(void)
{
    setup_auto(2, 200, 2);
    drive_to_failed();
    f.ready_result = 0;
    f.open_result = 1;
    for (unsigned i = 0; i < 60; i++) {
        f.now += 50;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.auto_restart_exhausted &&
           !f.guard.auto_restart_armed &&
           f.guard.auto_restart_at_ms == 0 &&
           f.guard.auto_restart_cycles == 2 &&
           f.guard.auto_restarts == 2);
    unsigned resets = f.guard.board_resets;
    int opens = f.open_calls;
    int closes = f.close_calls;
    for (unsigned i = 0; i < 20; i++) {
        f.now += 1000;
        assert(jr_usbguard407_update(&f.guard) == 0);
    }
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.auto_restart_cycles == 2 &&
           f.guard.auto_restarts == 2 &&
           f.guard.board_resets == resets &&
           f.open_calls == opens && f.close_calls == closes);

    /* Manual restart clears the exhausted schedule and cycle counter, then a
     * healthy reconnection refreshes the budget for the next failure period. */
    assert(jr_usbguard407_restart(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(!f.guard.auto_restart_armed &&
           !f.guard.auto_restart_exhausted &&
           f.guard.auto_restart_cycles == 0 &&
           f.guard.auto_restart_at_ms == 0 &&
           f.guard.auto_restarts == 0);
    f.ready_result = 1;
    f.open_result = 1;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(!f.guard.stabilizing && f.guard.recovery_attempts == 0);

    unsigned phones = 0;
    f.count_result = 0;
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_count(&f.guard, &phones) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.open_result = 0;
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 50;
    assert(jr_usbguard407_update(&f.guard) == 0);
    f.now += 100;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAILED);
    assert(f.guard.auto_restart_armed &&
           !f.guard.auto_restart_exhausted &&
           f.guard.auto_restart_cycles == 0 &&
           f.guard.auto_restart_at_ms == f.now + 200);
    f.now += 200;
    f.open_result = 1;
    f.ready_result = 1;
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_FAULT);
    assert(f.guard.auto_restart_cycles == 1 &&
           f.guard.auto_restarts == 1);
    assert(jr_usbguard407_update(&f.guard) == 0);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_WAIT_READY);
    assert(jr_usbguard407_update(&f.guard) == 1);
    assert(jr_usbguard407_state(&f.guard) == JR_USBGUARD407_HEALTHY);
    assert(f.guard.auto_restart_cycles == 0 &&
           !f.guard.auto_restart_armed);
}

int main(void)
{
    test_init_and_healthy_link();
    test_stall_and_successful_reset();
    test_count_and_write_stalls();
    test_repeated_errors_bounded_retries();
    test_reset_failure_is_bounded();
    test_clean_detach_and_reconnect();
    test_long_disconnect_bounded();
    test_reconnect_open_failure_bounded();
    test_restart_from_failed();
    test_restart_failures_remain_bounded();
    test_auto_restart_success();
    test_auto_restart_bounded_and_manual_reset();
    puts("PASS usbguard407: timed callback stalls, repeated phone errors, "
         "R8 port/pull-up reset, fenced stale streams and bounded retries");
    return 0;
}
