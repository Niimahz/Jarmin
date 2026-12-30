#include "../usb/idle407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    int recover_result;
    unsigned recover_calls;
};

static struct fake f;
static struct jr_idle407 d;
static struct jr_idle407_ops ops;

static uint32_t fake_time(void *ctx)
{
    assert(ctx == &f);
    f.time_calls++;
    return f.now;
}

static int fake_recover(void *ctx)
{
    assert(ctx == &f);
    f.recover_calls++;
    return f.recover_result ? 1 : 0;
}

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&d, 0, sizeof d);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.time_ms = fake_time;
    ops.recover = fake_recover;
    ops.timeout_ms = 1000;
    ops.retry_ms = 200;
    ops.recovery_limit = 3;
    f.recover_result = 1;
}

static void test_init_validation_and_disabled(void)
{
    reset_fake();
    assert(jr_idle407_init(NULL, &ops) < 0);
    assert(jr_idle407_init(&d, NULL) < 0);
    struct jr_idle407_ops bad = ops;
    bad.recover = NULL;
    assert(jr_idle407_init(&d, &bad) < 0);
    bad = ops;
    bad.timeout_ms = 0;
    assert(jr_idle407_init(&d, &bad) < 0);
    bad = ops;
    bad.recovery_limit = 0;
    assert(jr_idle407_init(&d, &bad) < 0);
    bad = ops;
    bad.recovery_limit = 33;
    assert(jr_idle407_init(&d, &bad) < 0);

    assert(jr_idle407_init(&d, &ops) == 0);
    assert(d.active && d.enabled && d.state == JR_IDLE407_STOPPED);
    assert(!jr_idle407_watching(&d));
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 0);

    reset_fake();
    ops.time_ms = NULL;
    ops.recover = NULL;
    ops.timeout_ms = 1000;
    ops.recovery_limit = 3;
    assert(jr_idle407_init(&d, &ops) == 0);
    assert(d.active && !d.enabled && d.state == JR_IDLE407_DISABLED);
    assert(jr_idle407_start(&d) == 0);
    assert(jr_idle407_activity(&d) == 0);
    assert(jr_idle407_update(&d) == 0);
    f.now = 100000;
    assert(jr_idle407_update(&d) == 0);
    assert(jr_idle407_state(&d) == JR_IDLE407_DISABLED);
    assert(!jr_idle407_watching(&d));
    assert(f.recover_calls == 0);
    assert(jr_idle407_stop(&d) == 1);
    assert(jr_idle407_state(&d) == JR_IDLE407_DISABLED);
    assert(jr_idle407_start(NULL) == -1);
    assert(jr_idle407_activity(NULL) == -1);
    assert(jr_idle407_stop(NULL) == -1);
    assert(jr_idle407_update(NULL) == -1);
    assert(jr_idle407_state(NULL) == JR_IDLE407_DISABLED);
    assert(!jr_idle407_watching(NULL));
}

static void test_timeout_success_and_activity(void)
{
    reset_fake();
    f.now = 100;
    assert(jr_idle407_init(&d, &ops) == 0);
    assert(jr_idle407_start(&d) == 1);
    assert(jr_idle407_watching(&d));
    assert(d.last_activity_ms == 100);
    f.now = 1099;
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 0);
    assert(jr_idle407_activity(&d) == 1);
    assert(d.last_activity_ms == 1099 && d.activity_events == 1);
    f.now = 2098;
    assert(jr_idle407_update(&d) == 0);
    f.now = 2099;
    assert(jr_idle407_update(&d) == 1);
    assert(f.recover_calls == 1);
    assert(d.timeouts == 1 && d.recoveries == 1 && d.failures == 0);
    assert(d.state == JR_IDLE407_STOPPED && d.attempts == 0);
    assert(!jr_idle407_watching(&d));
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 1);
}

static void test_bounded_retries_and_reset(void)
{
    reset_fake();
    f.recover_result = 0;
    f.now = 0;
    assert(jr_idle407_init(&d, &ops) == 0);
    assert(jr_idle407_start(&d) == 1);
    f.now = 1000;
    assert(jr_idle407_update(&d) == -1);
    assert(f.recover_calls == 1 && d.failures == 1 && d.attempts == 1);
    assert(d.state == JR_IDLE407_RETRY_WAIT);
    assert(d.retry_due_ms == 1200);
    assert(jr_idle407_watching(&d));
    f.now = 1199;
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 1);
    f.recover_result = 1;
    f.now = 1200;
    assert(jr_idle407_update(&d) == 1);
    assert(f.recover_calls == 2 && d.recoveries == 1);
    assert(d.state == JR_IDLE407_STOPPED && d.attempts == 0);

    /* Exhaust the configured limit without looping. */
    reset_fake();
    ops.recovery_limit = 2;
    f.recover_result = 0;
    f.now = 0;
    assert(jr_idle407_init(&d, &ops) == 0);
    assert(jr_idle407_start(&d) == 1);
    f.now = 1000;
    assert(jr_idle407_update(&d) == -1);
    assert(d.attempts == 1 && d.state == JR_IDLE407_RETRY_WAIT);
    f.now = 1200;
    assert(jr_idle407_update(&d) == -1);
    assert(d.attempts == 2 && d.failures == 2 && d.exhausted == 1);
    assert(d.state == JR_IDLE407_FAILED);
    assert(!jr_idle407_watching(&d));
    f.now = 5000;
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 2);

    /* A valid activity event refreshes the timer and counter. */
    assert(jr_idle407_activity(&d) == 1);
    assert(d.state == JR_IDLE407_WATCHING && d.attempts == 0);
    assert(d.last_activity_ms == 5000);
    f.now = 5999;
    f.recover_result = 1;
    assert(jr_idle407_update(&d) == 0);
    f.now = 6000;
    assert(jr_idle407_update(&d) == 1);
    assert(d.recoveries == 1 && f.recover_calls == 3);
    assert(d.state == JR_IDLE407_STOPPED);

    /* Manual return/error stop clears active, retry and failure state. */
    reset_fake();
    f.recover_result = 0;
    f.now = 0;
    assert(jr_idle407_init(&d, &ops) == 0);
    assert(jr_idle407_start(&d) == 1);
    f.now = 1000;
    assert(jr_idle407_update(&d) == -1);
    assert(d.state == JR_IDLE407_RETRY_WAIT && d.attempts == 1);
    assert(jr_idle407_stop(&d) == 1);
    assert(d.state == JR_IDLE407_STOPPED && d.attempts == 0 &&
           d.retry_due_ms == 0);
    f.now = 2000;
    assert(jr_idle407_update(&d) == 0);
    assert(f.recover_calls == 1);
    assert(jr_idle407_activity(&d) == 0);
    assert(jr_idle407_start(&d) == 1);
    assert(jr_idle407_watching(&d));
}

int main(void)
{
    test_init_validation_and_disabled();
    test_timeout_success_and_activity();
    test_bounded_retries_and_reset();
    puts("PASS idle407: timeout, activity refresh, bounded retries, "
         "manual/error clear and disabled mode");
    return 0;
}
