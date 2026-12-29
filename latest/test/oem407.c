#include "../usb/oem407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    struct jr_oem407_bluetooth bt;
    int rear;
    int bt_get_result, bt_set_result;
    int rear_get_result, rear_set_result;
    int bt_get_calls, bt_set_calls;
    int rear_get_calls, rear_set_calls, display_calls;
    struct jr_oem407_bluetooth last_set;
    int last_rear_set;
    int audio_route_calls, audio_route_result;
    uint32_t clock_ms;
    int time_calls;
    int order[16];
    unsigned order_count;
};

struct env {
    struct jr_oem407 d;
    struct fake f;
    struct jr_oem407_ops ops;
};

static struct env e;

static void record(struct fake *f, int what)
{
    assert(f->order_count < sizeof f->order / sizeof f->order[0]);
    f->order[f->order_count++] = what;
}

static int bt_get(void *ctx, struct jr_oem407_bluetooth *out)
{
    struct fake *f = ctx;
    f->bt_get_calls++;
    if (!f->bt_get_result) return 0;
    out->enabled = f->bt.enabled;
    out->connected = f->bt.connected;
    out->profile = f->bt.profile;
    return 1;
}

static int bt_set(void *ctx, const struct jr_oem407_bluetooth *state)
{
    struct fake *f = ctx;
    f->bt_set_calls++;
    if (!f->bt_set_result) return 0;
    f->bt.enabled = state->enabled;
    f->bt.connected = state->connected;
    f->bt.profile = state->profile;
    f->last_set.enabled = state->enabled;
    f->last_set.connected = state->connected;
    f->last_set.profile = state->profile;
    record(f, 2);
    return 1;
}

static int rear_get(void *ctx, int *out)
{
    struct fake *f = ctx;
    f->rear_get_calls++;
    if (!f->rear_get_result) return 0;
    *out = f->rear;
    return 1;
}

static int rear_set(void *ctx, int active)
{
    struct fake *f = ctx;
    f->rear_set_calls++;
    if (!f->rear_set_result) return 0;
    f->rear = active ? 1 : 0;
    f->last_rear_set = f->rear;
    record(f, 1);
    return 1;
}

static void display_restore(void *ctx)
{
    struct fake *f = ctx;
    f->display_calls++;
    record(f, 3);
}

static int audio_route_oem(void *ctx)
{
    struct fake *f = ctx;
    f->audio_route_calls++;
    if (!f->audio_route_result) return 0;
    record(f, 4);
    return 1;
}

static uint32_t time_read(void *ctx)
{
    struct fake *f = ctx;
    f->time_calls++;
    return f->clock_ms;
}

static void fill_ops(struct env *v)
{
    memset(v, 0, sizeof *v);
    struct jr_oem407_ops *o = &v->ops;
    o->ctx = &v->f;
    o->bluetooth_get = bt_get;
    o->bluetooth_set = bt_set;
    o->rear_camera_get = rear_get;
    o->rear_camera_set = rear_set;
    o->display_restore = display_restore;
    v->f.bt_get_result = 1;
    v->f.bt_set_result = 1;
    v->f.rear_get_result = 1;
    v->f.rear_set_result = 1;
}

static void setup(struct env *v, int enabled, int connected, unsigned profile,
                  int rear)
{
    fill_ops(v);
    v->f.bt.enabled = enabled;
    v->f.bt.connected = connected;
    v->f.bt.profile = profile;
    v->f.rear = rear;
    assert(jr_oem407_init(&v->d, &v->ops) == 0);
}

static int bt_is(const struct fake *f, int enabled, int connected,
                 unsigned profile)
{
    return f->bt.enabled == enabled && f->bt.connected == connected &&
        f->bt.profile == profile;
}

static void setup_retry(struct env *v, uint32_t interval, unsigned max,
                        int route_result)
{
    fill_ops(v);
    v->ops.audio_route_oem = audio_route_oem;
    v->ops.time_ms = time_read;
    v->ops.retry_interval_ms = interval;
    v->ops.retry_max = max;
    v->f.bt.enabled = 1;
    v->f.bt.connected = 1;
    v->f.bt.profile = 3;
    v->f.rear = 1;
    v->f.clock_ms = 1000;
    v->f.audio_route_result = route_result;
    assert(jr_oem407_init(&v->d, &v->ops) == 0);
}

static void test_init(void)
{
    struct env v;
    fill_ops(&v);
    assert(jr_oem407_init(NULL, &v.ops) < 0);
    assert(jr_oem407_init(&v.d, NULL) < 0);
    struct jr_oem407_ops bad = v.ops;
    bad.bluetooth_get = NULL;
    assert(jr_oem407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.bluetooth_set = NULL;
    assert(jr_oem407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.rear_camera_get = NULL;
    assert(jr_oem407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.rear_camera_set = NULL;
    assert(jr_oem407_init(&v.d, &bad) < 0);
    bad = v.ops;
    bad.display_restore = NULL;
    assert(jr_oem407_init(&v.d, &bad) < 0);

    v.f.bt.enabled = 1;
    v.f.bt.connected = 1;
    v.f.bt.profile = 3;
    v.f.rear = 1;
    v.f.bt_get_result = 0;
    assert(jr_oem407_init(&v.d, &v.ops) < 0);
    v.f.bt_get_result = 1;
    v.f.rear_get_result = 0;
    assert(jr_oem407_init(&v.d, &v.ops) < 0);
    v.f.rear_get_result = 1;
    v.f.bt_get_calls = 0;
    v.f.rear_get_calls = 0;
    assert(jr_oem407_init(&v.d, &v.ops) == 0);
    assert(v.d.active && v.d.ops == &v.ops && v.d.stage == JR_OEM407_OEM);
    assert(v.d.initial.enabled == 1 && v.d.initial.connected == 1 &&
           v.d.initial.profile == 3);
    assert(v.d.current.enabled == 1 && v.d.current.connected == 1 &&
           v.d.current.profile == 3);
    assert(v.d.rear_initial == 1);
    assert(v.d.entries == 0 && v.d.guards == 0 && v.d.restores == 0 &&
           v.d.errors == 0);
    assert(v.f.bt_get_calls == 1 && v.f.rear_get_calls == 1);
    assert(v.f.bt_set_calls == 0 && v.f.rear_set_calls == 0 &&
           v.f.display_calls == 0);
    assert(jr_oem407_stage(&v.d) == JR_OEM407_OEM);
    assert(jr_oem407_stage(NULL) == -1);
}

static void test_carplay_guard(void)
{
    setup(&e, 1, 1, 3, 1);
    int gets = e.f.bt_get_calls;
    assert(jr_oem407_guard(&e.d) == 0);
    assert(e.f.bt_get_calls == gets);
    assert(jr_oem407_carplay(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_CARPLAY && e.d.entries == 1 &&
           e.d.guards == 0);
    assert(e.f.bt_get_calls == gets + 1);
    assert(e.f.rear_set_calls == 0 && e.f.display_calls == 0);

    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    assert(jr_oem407_guard(&e.d) == 1);
    assert(e.f.bt_set_calls == 1 && bt_is(&e.f, 1, 1, 3));
    assert(e.f.last_set.enabled == 1 && e.f.last_set.profile == 3);
    assert(e.d.guards == 1 && e.d.current.enabled == 1 &&
           e.d.current.profile == 3);

    e.f.bt.enabled = 1;
    e.f.bt.connected = 0;
    e.f.bt.profile = 2;
    assert(jr_oem407_guard(&e.d) == 1);
    assert(e.f.bt_set_calls == 2 && e.d.guards == 2);
    assert(bt_is(&e.f, 1, 1, 3));

    assert(jr_oem407_guard(&e.d) == 1);
    assert(e.f.bt_set_calls == 2 && e.d.guards == 2);

    e.f.bt_get_result = 0;
    assert(jr_oem407_guard(&e.d) == 0);
    assert(e.d.errors == 1 && e.d.stage == JR_OEM407_CARPLAY);
    e.f.bt_get_result = 1;
    assert(jr_oem407_guard(&e.d) == 1);

    assert(jr_oem407_carplay(&e.d) == 1);
    assert(e.d.entries == 1);
    assert(jr_oem407_carplay(NULL) == 0);
    assert(jr_oem407_guard(NULL) == 0);
}

static void test_disconnect_fallback(void)
{
    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    assert(jr_oem407_disconnected(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_FALLBACK);
    assert(bt_is(&e.f, 1, 1, 3));
    assert(e.f.bt_set_calls == 1 && e.d.guards == 1);
    assert(e.f.rear_set_calls == 0 && e.f.display_calls == 0);

    e.f.bt.enabled = 1;
    e.f.bt.connected = 0;
    e.f.bt.profile = 2;
    assert(jr_oem407_disconnected(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_FALLBACK && e.f.bt_set_calls == 2 &&
           e.d.guards == 2 && bt_is(&e.f, 1, 1, 3));
    assert(e.f.display_calls == 0 && e.f.rear_set_calls == 0);

    e.f.bt.enabled = 0;
    e.f.bt.connected = 1;
    e.f.bt.profile = 0;
    assert(jr_oem407_guard(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_FALLBACK && e.f.bt_set_calls == 3 &&
           e.d.guards == 3 && bt_is(&e.f, 1, 1, 3));
    assert(e.f.display_calls == 0 && e.f.rear_set_calls == 0);

    assert(jr_oem407_carplay(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_CARPLAY && e.d.entries == 2);
    assert(jr_oem407_disconnected(NULL) == 0);

    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_disconnected(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_OEM && e.f.bt_set_calls == 0);
}

static void test_return_oem(void)
{
    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    e.f.order_count = 0;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1);
    assert(bt_is(&e.f, 1, 1, 3) && e.f.rear == 1);
    assert(e.f.rear_set_calls == 1 && e.f.bt_set_calls == 1 &&
           e.f.display_calls == 1);
    assert(e.f.order_count == 3 && e.f.order[0] == 1 &&
           e.f.order[1] == 2 && e.f.order[2] == 3);
    assert(e.d.current.enabled == 1 && e.d.current.connected == 1 &&
           e.d.current.profile == 3);
    int rear_sets = e.f.rear_set_calls;
    int bt_sets = e.f.bt_set_calls;
    int displays = e.f.display_calls;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.f.rear_set_calls == rear_sets && e.f.bt_set_calls == bt_sets &&
           e.f.display_calls == displays);
    assert(jr_oem407_return_oem(NULL) == 0);

    setup(&e, 1, 0, 2, 0);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 1;
    e.f.bt.profile = 5;
    e.f.rear = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(bt_is(&e.f, 1, 0, 2));
    assert(e.f.rear == 0 && e.f.last_rear_set == 0);
    assert(e.d.rear_initial == 0 && e.d.restores == 1);

    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    assert(jr_oem407_disconnected(&e.d) == 1);
    e.f.rear = 0;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.f.rear == 1 &&
           bt_is(&e.f, 1, 1, 3) && e.f.display_calls == 1);
}

static void test_return_failures(void)
{
    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.rear = 0;
    e.f.rear_set_result = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_FALLBACK && e.d.errors == 1 &&
           e.d.restores == 0);
    assert(e.f.display_calls == 1 && e.f.bt_set_calls == 1);
    assert(e.f.rear == 0);
    e.f.rear_set_result = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1 &&
           e.d.errors == 1 && e.f.rear == 1 && e.f.display_calls == 2);

    setup(&e, 1, 1, 3, 1);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.bt_set_result = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.errors == 1 && e.d.stage == JR_OEM407_FALLBACK &&
           e.d.restores == 0);
    assert(e.f.bt.enabled == 0 && e.f.rear == 1 &&
           e.f.display_calls == 1);
    e.f.bt_set_result = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1 &&
           bt_is(&e.f, 1, 1, 3) && e.f.display_calls == 2);
}

static void test_audio_route_handoff(void)
{
    setup(&e, 1, 1, 3, 1);
    e.ops.audio_route_oem = audio_route_oem;
    e.f.audio_route_result = 1;
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    e.f.order_count = 0;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.f.audio_route_calls == 1 && e.d.audio_routes == 1 &&
           e.d.audio_route_errors == 0);
    assert(e.f.order_count == 4 && e.f.order[0] == 1 &&
           e.f.order[1] == 4 && e.f.order[2] == 2 &&
           e.f.order[3] == 3);
    assert(bt_is(&e.f, 1, 1, 3) && e.f.rear == 1 &&
           e.f.display_calls == 1 && e.d.stage == JR_OEM407_OEM);
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.f.audio_route_calls == 1 && e.f.bt_set_calls == 1 &&
           e.f.rear_set_calls == 1 && e.f.display_calls == 1);

    setup(&e, 1, 1, 3, 1);
    e.ops.audio_route_oem = audio_route_oem;
    e.f.audio_route_result = 0;
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_FALLBACK && e.d.errors == 1 &&
           e.d.audio_route_errors == 1 && e.d.audio_routes == 0);
    assert(e.f.audio_route_calls == 1);
    assert(e.f.rear == 1 && bt_is(&e.f, 1, 1, 3) &&
           e.f.display_calls == 1);
    e.f.audio_route_result = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1 &&
           e.d.audio_routes == 1 && e.d.audio_route_errors == 1);
    assert(e.f.audio_route_calls == 2 && e.f.display_calls == 2);
    assert(jr_oem407_return_oem(&e.d) == 0 &&
           e.f.audio_route_calls == 2);

    setup(&e, 1, 1, 3, 1);
    e.ops.audio_route_oem = audio_route_oem;
    e.f.audio_route_result = 1;
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.bt_set_result = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_FALLBACK && e.d.errors == 1 &&
           e.d.audio_routes == 1 && e.d.audio_route_errors == 0);
    assert(e.f.audio_route_calls == 1 && e.f.rear == 1 &&
           e.f.display_calls == 1);
    e.f.bt_set_result = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1 &&
           bt_is(&e.f, 1, 1, 3) && e.f.display_calls == 2);
    assert(e.f.audio_route_calls == 2 && e.d.audio_routes == 2);
}

static void test_audio_retry(void)
{
    struct env v;
    fill_ops(&v);
    v.ops.time_ms = time_read;
    v.ops.retry_interval_ms = 0;
    v.ops.retry_max = 3;
    assert(jr_oem407_init(&v.d, &v.ops) < 0);
    v.ops.retry_interval_ms = 100;
    v.ops.retry_max = 0;
    assert(jr_oem407_init(&v.d, &v.ops) < 0);
    v.ops.retry_max = 33;
    assert(jr_oem407_init(&v.d, &v.ops) < 0);
    v.ops.retry_max = 3;
    assert(jr_oem407_init(&v.d, &v.ops) == 0);

    /* Transient route failure: timed retry restores audio and Bluetooth
     * without redoing the display/rear-camera restore from the first try. */
    setup_retry(&e, 100, 3, 0);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_FALLBACK);
    assert(e.f.audio_route_calls == 1 && e.d.audio_route_errors == 1 &&
           e.d.audio_routes == 0);
    assert(e.f.rear == 1 && e.f.rear_set_calls == 1 &&
           e.f.display_calls == 1 && bt_is(&e.f, 1, 1, 3));
    assert(e.d.audio_retry_pending && !e.d.audio_retry_exhausted &&
           e.d.audio_retry_due_ms == 1100 &&
           e.d.audio_retry_attempts == 0);
    assert(jr_oem407_audio_retry_update(&e.d) == 0);
    assert(e.f.audio_route_calls == 1 && e.d.audio_retries == 0);
    e.f.clock_ms = 1099;
    assert(jr_oem407_audio_retry_update(&e.d) == 0);
    assert(e.f.audio_route_calls == 1 && e.d.audio_retries == 0);
    e.f.audio_route_result = 1;
    e.f.clock_ms = 1100;
    assert(jr_oem407_audio_retry_update(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1);
    assert(e.f.audio_route_calls == 2 && e.d.audio_routes == 1 &&
           e.d.audio_route_errors == 1);
    assert(e.f.bt_set_calls == 2 && bt_is(&e.f, 1, 1, 3));
    assert(e.f.rear_set_calls == 1 && e.f.display_calls == 1);
    assert(!e.d.audio_retry_pending && !e.d.audio_retry_exhausted &&
           e.d.audio_retry_due_ms == 0 && e.d.audio_retry_attempts == 0);
    assert(e.d.audio_retries == 1 && e.d.audio_retry_failures == 0 &&
           e.d.audio_retry_successes == 1);
    e.f.clock_ms = 5000;
    assert(jr_oem407_audio_retry_update(&e.d) == 1);
    assert(e.f.audio_route_calls == 2 && e.f.bt_set_calls == 2 &&
           e.f.rear_set_calls == 1 && e.f.display_calls == 1);

    /* Persistent failure: attempts are bounded, then fallback latches. */
    setup_retry(&e, 100, 3, 0);
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.audio_retry_pending && e.d.audio_retry_due_ms == 1100);
    for (unsigned i = 0; i < 3; i++) {
        e.f.clock_ms = 1100 + i * 100;
        assert(jr_oem407_audio_retry_update(&e.d) == 0);
        assert(e.d.stage == JR_OEM407_FALLBACK);
        assert(e.f.audio_route_calls == 2 + (int)i);
        assert(e.f.rear_set_calls == 1 && e.f.display_calls == 1);
        assert(e.d.audio_retry_attempts == i + 1 &&
               e.d.audio_retries == i + 1 &&
               e.d.audio_retry_failures == i + 1);
    }
    assert(e.d.audio_retry_exhausted && !e.d.audio_retry_pending &&
           e.d.audio_retry_due_ms == 0 && e.d.audio_retry_attempts == 3);
    assert(e.d.audio_route_errors == 4 && e.d.audio_routes == 0);
    int routes = e.f.audio_route_calls;
    int bt_sets = e.f.bt_set_calls;
    e.f.clock_ms = 10000;
    assert(jr_oem407_audio_retry_update(&e.d) == 0);
    assert(e.d.stage == JR_OEM407_FALLBACK &&
           e.f.audio_route_calls == routes &&
           e.f.bt_set_calls == bt_sets &&
           e.f.rear_set_calls == 1 && e.f.display_calls == 1);

    /* A manual return after exhaustion succeeds and clears retry state. */
    e.f.audio_route_result = 1;
    assert(jr_oem407_return_oem(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 1);
    assert(e.f.audio_route_calls == routes + 1 &&
           e.d.audio_routes == 1 && e.f.display_calls == 2 &&
           e.f.rear_set_calls == 2);
    assert(!e.d.audio_retry_pending && !e.d.audio_retry_exhausted &&
           e.d.audio_retry_attempts == 0 && e.d.audio_retry_due_ms == 0);

    /* A fresh session repeats the bounded retry cycle from the start. */
    assert(jr_oem407_carplay(&e.d) == 1);
    e.f.bt.enabled = 0;
    e.f.bt.connected = 0;
    e.f.bt.profile = 0;
    e.f.rear = 0;
    e.f.clock_ms = 20000;
    e.f.audio_route_result = 0;
    int cycle_routes = e.f.audio_route_calls;
    assert(jr_oem407_return_oem(&e.d) == 0);
    assert(e.d.audio_retry_pending && !e.d.audio_retry_exhausted &&
           e.d.audio_retry_attempts == 0 &&
           e.d.audio_retry_due_ms == 20100);
    e.f.clock_ms = 20100;
    assert(jr_oem407_audio_retry_update(&e.d) == 0);
    assert(e.d.audio_retry_attempts == 1 && e.d.audio_retry_pending &&
           e.d.audio_retry_due_ms == 20200);
    e.f.audio_route_result = 1;
    e.f.clock_ms = 20200;
    assert(jr_oem407_audio_retry_update(&e.d) == 1);
    assert(e.d.stage == JR_OEM407_OEM && e.d.restores == 2);
    assert(e.f.audio_route_calls == cycle_routes + 3);
    assert(e.d.audio_retries == 5 && e.d.audio_retry_failures == 4 &&
           e.d.audio_retry_successes == 1);
    assert(!e.d.audio_retry_pending && !e.d.audio_retry_exhausted &&
           e.d.audio_retry_attempts == 0);
    assert(jr_oem407_audio_retry_update(NULL) == -1);
}

int main(void)
{
    test_init();
    test_carplay_guard();
    test_disconnect_fallback();
    test_return_oem();
    test_return_failures();
    test_audio_route_handoff();
    test_audio_retry();
    puts("PASS oem407: factory Bluetooth guarded through CarPlay/disconnect, "
         "OEM restore with rear camera and display");
    return 0;
}
