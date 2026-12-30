#include "../usb/autobackup407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint32_t now;
    int time_calls;
    uint8_t blob[JR_SETTINGS407_BLOB_SIZE];
    size_t length;
    int snapshot_fail;
    int write_fail;
    int write_calls;
    uint8_t written[JR_SETTINGS407_BLOB_SIZE];
    size_t written_length;
};

static struct fake f;
static struct jr_autobackup407 d;
static struct jr_autobackup407_ops ops;

static uint32_t fake_time(void *ctx)
{
    assert(ctx == &f);
    f.time_calls++;
    return f.now;
}

static int fake_snapshot(void *ctx, uint8_t *blob, size_t cap)
{
    assert(ctx == &f && blob && cap >= JR_SETTINGS407_BLOB_SIZE);
    if (f.snapshot_fail) return 0;
    memcpy(blob, f.blob, f.length);
    return (int)f.length;
}

static int fake_write(void *ctx, const uint8_t *blob, size_t length)
{
    assert(ctx == &f && blob && length <= sizeof f.written);
    f.write_calls++;
    if (f.write_fail) return 0;
    memcpy(f.written, blob, length);
    f.written_length = length;
    return 1;
}

static void set_blob(uint8_t value)
{
    memset(f.blob, value, sizeof f.blob);
    f.length = 4;
}

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&d, 0, sizeof d);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.time_ms = fake_time;
    ops.snapshot = fake_snapshot;
    ops.write = fake_write;
    ops.delay_ms = 500;
    set_blob(1);
}

static void test_init_and_invalid(void)
{
    reset_fake();
    assert(jr_autobackup407_init(NULL, &ops) < 0);
    assert(jr_autobackup407_init(&d, NULL) < 0);
    struct jr_autobackup407_ops bad = ops;
    bad.snapshot = NULL;
    assert(jr_autobackup407_init(&d, &bad) < 0);
    bad = ops;
    bad.write = NULL;
    assert(jr_autobackup407_init(&d, &bad) < 0);
    bad = ops;
    bad.delay_ms = 0;
    assert(jr_autobackup407_init(&d, &bad) < 0);
    assert(jr_autobackup407_notify(NULL) == -1);
    assert(jr_autobackup407_update(NULL) == -1);
    assert(jr_autobackup407_mark(NULL) == -1);
    assert(!jr_autobackup407_pending(NULL));
    assert(!jr_autobackup407_enabled(NULL));

    assert(jr_autobackup407_init(&d, &ops) == 0);
    assert(jr_autobackup407_enabled(&d));
    assert(!jr_autobackup407_pending(&d));
    assert(jr_autobackup407_update(&d) == 0);
    assert(f.time_calls == 0 && f.write_calls == 0);
}

static void test_coalesce_and_duplicate(void)
{
    reset_fake();
    f.now = 100;
    assert(jr_autobackup407_init(&d, &ops) == 0);
    set_blob(2);
    assert(jr_autobackup407_notify(&d) == 1);
    assert(jr_autobackup407_pending(&d));
    assert(d.due_ms == 600 && d.changes == 1 && d.scheduled == 1);
    f.now = 200;
    set_blob(3);
    assert(jr_autobackup407_notify(&d) == 1);
    assert(d.due_ms == 700 && d.changes == 2 && d.scheduled == 1);
    f.now = 699;
    assert(jr_autobackup407_update(&d) == 0);
    assert(f.time_calls >= 2 && f.write_calls == 0);
    f.now = 700;
    assert(jr_autobackup407_update(&d) == 1);
    assert(f.write_calls == 1 && f.written_length == 4 &&
           f.written[0] == 3);
    assert(!jr_autobackup407_pending(&d) && d.writes == 1 &&
           d.errors == 0);
    assert(jr_autobackup407_update(&d) == 0);
    assert(f.write_calls == 1);

    /* Same exported content does not schedule or repeat a backup. */
    assert(jr_autobackup407_notify(&d) == 0);
    assert(!jr_autobackup407_pending(&d) && d.skipped == 1);
    f.now = 2000;
    assert(jr_autobackup407_update(&d) == 0 && f.write_calls == 1);

    /* Change and revert before the deadline matches the last backup. */
    set_blob(4);
    assert(jr_autobackup407_notify(&d) == 1);
    assert(jr_autobackup407_pending(&d));
    set_blob(3);
    assert(jr_autobackup407_notify(&d) == 0);
    assert(!jr_autobackup407_pending(&d) && d.skipped == 2);
    f.now = 3000;
    assert(jr_autobackup407_update(&d) == 0 && f.write_calls == 1);
}

static void test_write_failure_and_mark(void)
{
    reset_fake();
    f.now = 50;
    assert(jr_autobackup407_init(&d, &ops) == 0);
    set_blob(5);
    assert(jr_autobackup407_notify(&d) == 1);
    f.now = 550;
    f.write_fail = 1;
    assert(jr_autobackup407_update(&d) == -1);
    assert(f.write_calls == 1 && d.errors == 1 && d.writes == 0);
    assert(!jr_autobackup407_pending(&d));
    f.now = 1000;
    assert(jr_autobackup407_update(&d) == 0 && f.write_calls == 1);

    f.write_fail = 0;
    assert(jr_autobackup407_notify(&d) == 1);
    f.now = 1500;
    assert(jr_autobackup407_update(&d) == 1);
    assert(f.write_calls == 2 && d.writes == 1 && f.written[0] == 5);

    /* Mark after a restore/manual backup clears pending and suppresses
     * duplicates for identical content. */
    set_blob(6);
    assert(jr_autobackup407_notify(&d) == 1);
    assert(jr_autobackup407_mark(&d) == 1);
    assert(!jr_autobackup407_pending(&d));
    assert(jr_autobackup407_notify(&d) == 0);
    f.now = 4000;
    assert(jr_autobackup407_update(&d) == 0 && f.write_calls == 2);

    f.snapshot_fail = 1;
    assert(jr_autobackup407_notify(&d) == -1);
    assert(d.errors == 2);
    assert(jr_autobackup407_mark(&d) == -1);
    assert(d.errors == 3);
}

static void test_without_clock_flushes_on_update(void)
{
    reset_fake();
    ops.time_ms = NULL;
    assert(jr_autobackup407_init(&d, &ops) == 0);
    set_blob(7);
    assert(jr_autobackup407_notify(&d) == 1);
    assert(jr_autobackup407_pending(&d) && d.due_ms == 0);
    assert(jr_autobackup407_update(&d) == 1);
    assert(f.write_calls == 1 && f.written[0] == 7 && f.time_calls == 0);
    assert(jr_autobackup407_notify(&d) == 0);
    assert(jr_autobackup407_update(&d) == 0 && f.write_calls == 1);
}

int main(void)
{
    test_init_and_invalid();
    test_coalesce_and_duplicate();
    test_write_failure_and_mark();
    test_without_clock_flushes_on_update();
    puts("PASS autobackup407: delayed coalesced backup with duplicate "
         "suppression and failure tolerance");
    return 0;
}
