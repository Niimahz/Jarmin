#include "../usb/eventlog407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    uint8_t blob[600];
    size_t length;
    int read_fail;
    int write_fail_remaining;
    int write_fail;
    unsigned read_calls, write_calls, time_calls;
    uint32_t now;
};

static struct fake f;
static struct jr_eventlog407 log;
static struct jr_eventlog407_ops ops;

static int fake_read(void *ctx, uint8_t *buffer, size_t cap, size_t *length)
{
    assert(ctx == &f && buffer && length);
    f.read_calls++;
    if (f.read_fail) return 0;
    size_t copy = f.length < cap ? f.length : cap;
    if (copy) memcpy(buffer, f.blob, copy);
    *length = f.length;
    return 1;
}

static int fake_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data);
    f.write_calls++;
    if (f.write_fail || f.write_fail_remaining > 0) {
        if (f.write_fail_remaining > 0) f.write_fail_remaining--;
        return 0;
    }
    if (length > sizeof f.blob) return 0;
    memcpy(f.blob, data, length);
    f.length = length;
    return 1;
}

static uint32_t fake_time(void *ctx)
{
    assert(ctx == &f);
    f.time_calls++;
    return f.now;
}

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&log, 0, sizeof log);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.read = fake_read;
    ops.write = fake_write;
    ops.time_ms = fake_time;
}

static void records(struct jr_eventlog407_record *out, int *count)
{
    *count = jr_eventlog407_snapshot(&log, out, JR_EVENTLOG407_MAX_RECORDS);
    assert(*count >= 0);
}

static void test_init_validation_and_empty(void)
{
    reset_fake();
    assert(jr_eventlog407_init(NULL, &ops) < 0);
    assert(jr_eventlog407_init(&log, NULL) < 0);
    struct jr_eventlog407_ops bad = ops;
    bad.read = NULL;
    assert(jr_eventlog407_init(&log, &bad) < 0);
    bad = ops;
    bad.write = NULL;
    assert(jr_eventlog407_init(&log, &bad) < 0);
    bad = ops;
    bad.max_records = JR_EVENTLOG407_MAX_RECORDS + 1;
    assert(jr_eventlog407_init(&log, &bad) < 0);

    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(log.active && log.max_records == JR_EVENTLOG407_DEFAULT_RECORDS);
    assert(log.count == 0 && log.corrupt == 0 && log.load_errors == 0);
    assert(jr_eventlog407_count(&log) == 0);
    struct jr_eventlog407_record rows[2];
    assert(jr_eventlog407_snapshot(&log, rows, 2) == 0);
    assert(jr_eventlog407_snapshot(NULL, rows, 2) == -1);
    assert(jr_eventlog407_snapshot(&log, NULL, 2) == -1);
    assert(jr_eventlog407_snapshot(&log, NULL, 0) == 0);
    assert(jr_eventlog407_record(&log, 0, 1) == 0);
    assert(jr_eventlog407_record(&log, JR_EVENTLOG407_EVENT_MAX + 1, 1)
           == 0);
    assert(f.write_calls == 0);
    assert(jr_eventlog407_flush(&log) == 1);

    reset_fake();
    f.read_fail = 1;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(log.count == 0 && log.corrupt == 1 && log.load_errors == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(log.count == 1 && f.write_calls == 1);

    reset_fake();
    ops.max_records = 1;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(log.max_records == 1);
}

static void test_record_snapshot_and_time(void)
{
    reset_fake();
    ops.max_records = 8;
    f.now = 1234;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_PND_ERROR, -1) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_STARTUP_ERROR, -16) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    assert(log.count == 6 && log.writes == 6 && !log.dirty);
    assert(jr_eventlog407_count(&log) == 6);
    struct jr_eventlog407_record rows[8];
    int count = 0;
    records(rows, &count);
    assert(count == 6);
    for (int i = 0; i < count; i++) {
        assert(rows[i].sequence == (uint32_t)(i + 1));
        assert(rows[i].timestamp == 1234);
        assert(rows[i].flags == JR_EVENTLOG407_FLAG_TIME);
        assert(rows[i].repeat == 1);
    }
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[0].code == 7);
    assert(rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[1].code == 2);
    assert(rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[2].code == 2);
    assert(rows[3].type == JR_EVENTLOG407_EVENT_PND_ERROR &&
           rows[3].code == -1);
    assert(rows[4].type == JR_EVENTLOG407_EVENT_STARTUP_ERROR &&
           rows[4].code == -16);
    assert(rows[5].type == JR_EVENTLOG407_EVENT_OEM_RETURN &&
           rows[5].code == 0);
    assert(jr_eventlog407_snapshot(&log, rows, 2) == 2);
    assert(rows[0].sequence == 1 && rows[1].sequence == 2);

    reset_fake();
    ops.time_ms = NULL;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_DISCONNECT, 7) == 1);
    records(rows, &count);
    assert(count == 2);
    assert(rows[0].sequence == 1 && rows[0].timestamp == 0 &&
           rows[0].flags == 0);
    assert(rows[1].sequence == 2 && rows[1].timestamp == 0 &&
           rows[1].flags == 0);
}

static void test_rotation_and_reboot(void)
{
    reset_fake();
    ops.max_records = 3;
    f.now = 500;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    for (int i = 1; i <= 5; i++)
        assert(jr_eventlog407_record(&log,
            JR_EVENTLOG407_EVENT_PND_ERROR, i) == 1);
    assert(log.count == 3 && log.rotations == 2 && log.writes == 5);
    assert(f.length == JR_EVENTLOG407_HEADER_SIZE +
           3 * JR_EVENTLOG407_RECORD_SIZE);
    struct jr_eventlog407_record rows[4];
    int count = 0;
    records(rows, &count);
    assert(count == 3);
    assert(rows[0].sequence == 3 && rows[0].code == 3);
    assert(rows[1].sequence == 4 && rows[1].code == 4);
    assert(rows[2].sequence == 5 && rows[2].code == 5);

    struct jr_eventlog407 reloaded;
    memset(&reloaded, 0, sizeof reloaded);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 3 && reloaded.corrupt == 0 &&
           reloaded.load_errors == 0 && reloaded.next_sequence == 6);
    struct jr_eventlog407_record loaded[4];
    assert(jr_eventlog407_snapshot(&reloaded, loaded, 4) == 3);
    for (int i = 0; i < 3; i++) {
        assert(loaded[i].sequence == rows[i].sequence &&
               loaded[i].code == rows[i].code &&
               loaded[i].timestamp == 500);
    }
    assert(jr_eventlog407_record(&reloaded,
        JR_EVENTLOG407_EVENT_PND_ERROR, 6) == 1);
    assert(reloaded.rotations == 1);
    assert(jr_eventlog407_snapshot(&reloaded, loaded, 4) == 3);
    assert(loaded[0].sequence == 4 && loaded[2].sequence == 6 &&
           loaded[2].code == 6);
}

static void test_corruption_and_version(void)
{
    /* Checksum damage. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    uint8_t saved[JR_EVENTLOG407_HEADER_SIZE +
                   4 * JR_EVENTLOG407_RECORD_SIZE];
    size_t saved_len = f.length;
    memcpy(saved, f.blob, saved_len);
    f.blob[JR_EVENTLOG407_HEADER_SIZE] ^= 0x40;
    struct jr_eventlog407 bad;
    assert(jr_eventlog407_init(&bad, &ops) == 0);
    assert(bad.count == 0 && bad.corrupt == 1 && bad.load_errors == 1);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&bad, rows, 4) == 0);
    assert(jr_eventlog407_record(&bad,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 9) == 1);
    assert(bad.count == 1);
    assert(jr_eventlog407_snapshot(&bad, rows, 4) == 1);
    assert(rows[0].sequence == 1 && rows[0].code == 9);

    /* Wrong version is treated as empty. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    f.blob[4] = JR_EVENTLOG407_VERSION + 1;
    assert(jr_eventlog407_init(&bad, &ops) == 0);
    assert(bad.count == 0 && bad.corrupt == 1);

    /* Wrong magic, truncated blob and capacity mismatch are rejected. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    uint8_t saved2[JR_EVENTLOG407_HEADER_SIZE +
                    4 * JR_EVENTLOG407_RECORD_SIZE];
    size_t saved2_len = f.length;
    memcpy(saved2, f.blob, saved2_len);
    f.blob[0] = 'X';
    assert(jr_eventlog407_init(&bad, &ops) == 0);
    assert(bad.count == 0 && bad.corrupt == 1);
    memcpy(f.blob, saved2, saved2_len);
    f.length = JR_EVENTLOG407_HEADER_SIZE;
    assert(jr_eventlog407_init(&bad, &ops) == 0);
    assert(bad.count == 0 && bad.corrupt == 1);
    memcpy(f.blob, saved2, saved2_len);
    f.length = saved2_len;
    ops.max_records = 5;
    assert(jr_eventlog407_init(&bad, &ops) == 0);
    assert(bad.count == 0 && bad.corrupt == 1);
}

static void test_write_errors(void)
{
    reset_fake();
    ops.max_records = 3;
    f.now = 42;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    f.write_fail = 1;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 0);
    assert(log.count == 1 && log.write_errors == 1 && log.dirty);
    assert(log.writes == 0 && f.length == 0);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 1);
    assert(rows[0].sequence == 1 && rows[0].code == 7);
    assert(jr_eventlog407_flush(&log) == 0);
    assert(log.write_errors == 2 && log.dirty);
    f.write_fail = 0;
    assert(jr_eventlog407_flush(&log) == 1);
    assert(log.writes == 1 && !log.dirty &&
           f.length == JR_EVENTLOG407_HEADER_SIZE +
                       3 * JR_EVENTLOG407_RECORD_SIZE);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 1 && reloaded.corrupt == 0);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 4) == 1);
    assert(rows[0].code == 7 && rows[0].timestamp == 42);

    /* Write failure while rotating keeps the in-memory new order and the
     * next successful flush persists it. */
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 2) == 1);
    f.write_fail_remaining = 1;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 0);
    assert(log.count == 3 && log.rotations == 1 && log.dirty);
    assert(jr_eventlog407_flush(&log) == 1);
    assert(!log.dirty);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 3);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 4) == 3);
    assert(rows[0].sequence == 2 && rows[2].sequence == 4);
}

static void test_dedup(void)
{
    reset_fake();
    ops.max_records = 8;
    ops.dedup_ms = 100;
    f.now = 1000;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(f.write_calls == 1 && log.count == 1);
    f.now = 1050;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(log.count == 1 && log.suppressed == 1 && log.dirty);
    assert(f.write_calls == 1);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 1);
    assert(rows[0].repeat == 2 && rows[0].timestamp == 1000);
    assert(jr_eventlog407_flush(&log) == 1);
    assert(f.write_calls == 2);
    f.now = 1200;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(log.count == 2 && f.write_calls == 3);
    f.now = 1210;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(log.count == 3);
    f.now = 1220;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(log.count == 3 && log.suppressed == 2);
    f.now = 1300;
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 3) == 1);
    assert(log.count == 4);

    /* Without a clock consecutive identical events coalesce and persist on
     * flush; distinct events still append. */
    reset_fake();
    ops.max_records = 4;
    ops.time_ms = NULL;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    for (int i = 0; i < 5; i++)
        assert(jr_eventlog407_record(&log,
            JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(log.count == 1 && log.suppressed == 4 && log.writes == 1);
    assert(jr_eventlog407_flush(&log) == 1);
    assert(log.writes == 2);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 1);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 4) == 1);
    assert(rows[0].repeat == 5 && rows[0].timestamp == 0 &&
           rows[0].flags == 0);
    assert(jr_eventlog407_record(&reloaded,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 2) == 1);
    assert(reloaded.count == 2);
}

static void test_package_export_import(void)
{
    reset_fake();
    ops.max_records = 4;
    f.now = 100;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK, 0) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_LOG_EXPORT_OK, 0) == 1);
    uint8_t package[JR_EVENTLOG407_PACKAGE_MAX_SIZE];
    size_t length = 0;
    assert(jr_eventlog407_export(&log, package, sizeof package, &length) ==
           JR_EVENTLOG407_PACKAGE_OK);
    assert(length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
                    2 * JR_EVENTLOG407_RECORD_SIZE);
    assert(package[0] == 'J' && package[1] == 'E' &&
           package[2] == 'X' && package[3] == '1');
    assert(package[4] == JR_EVENTLOG407_PACKAGE_VERSION);
    assert(package[5] == JR_EVENTLOG407_RECORD_SIZE);
    assert(package[6] == 2 && package[7] == 0);

    uint8_t small[4];
    size_t small_len = 77;
    assert(jr_eventlog407_export(&log, small, sizeof small, &small_len) ==
           JR_EVENTLOG407_PACKAGE_ERR_SIZE);
    assert(small_len == 0);
    assert(jr_eventlog407_export(NULL, package, sizeof package, &length) ==
           JR_EVENTLOG407_PACKAGE_ERR_INPUT);
    assert(jr_eventlog407_export(&log, NULL, sizeof package, &length) ==
           JR_EVENTLOG407_PACKAGE_ERR_INPUT);
    assert(jr_eventlog407_export(&log, package, sizeof package, NULL) ==
           JR_EVENTLOG407_PACKAGE_ERR_INPUT);

    reset_fake();
    ops.max_records = 4;
    struct jr_eventlog407 other;
    assert(jr_eventlog407_init(&other, &ops) == 0);
    assert(jr_eventlog407_import(NULL, package, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_INPUT);
    assert(jr_eventlog407_import(&other, NULL, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_INPUT);
    assert(jr_eventlog407_import(&other, package, length) ==
           JR_EVENTLOG407_PACKAGE_OK);
    assert(other.count == 2 && other.next_sequence == 3);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&other, rows, 4) == 2);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[0].sequence == 1 && rows[0].timestamp == 100);
    assert(rows[1].type == JR_EVENTLOG407_EVENT_LOG_EXPORT_OK &&
           rows[1].sequence == 2 && rows[1].timestamp == 100);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 2 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 3);
    assert(jr_eventlog407_record(&other,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 9) == 1);
    assert(jr_eventlog407_snapshot(&other, rows, 4) == 3);
    assert(rows[2].sequence == 3 && rows[2].code == 9);

    uint8_t bad[JR_EVENTLOG407_PACKAGE_MAX_SIZE];
    memcpy(bad, package, length);
    bad[JR_EVENTLOG407_PACKAGE_HEADER_SIZE] ^= 0x20;
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&other, &ops) == 0);
    assert(jr_eventlog407_record(&other,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_import(&other, bad, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_CHECKSUM);
    assert(other.count == 1 && jr_eventlog407_snapshot(&other, rows, 4) == 1);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[0].code == 7);

    memcpy(bad, package, length);
    bad[0] = 'K';
    assert(jr_eventlog407_import(&other, bad, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_MAGIC);
    memcpy(bad, package, length);
    bad[4] = JR_EVENTLOG407_PACKAGE_VERSION + 1;
    assert(jr_eventlog407_import(&other, bad, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_VERSION);
    memcpy(bad, package, length);
    bad[5] = 8;
    assert(jr_eventlog407_import(&other, bad, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_SIZE);
    assert(jr_eventlog407_import(&other, package, length - 1) ==
           JR_EVENTLOG407_PACKAGE_ERR_SIZE);
    assert(jr_eventlog407_import(&other, package,
        JR_EVENTLOG407_PACKAGE_HEADER_SIZE - 1) ==
           JR_EVENTLOG407_PACKAGE_ERR_SIZE);
    assert(other.count == 1);

    reset_fake();
    ops.max_records = 1;
    struct jr_eventlog407 tiny;
    assert(jr_eventlog407_init(&tiny, &ops) == 0);
    assert(jr_eventlog407_import(&tiny, package, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_RANGE);
    assert(tiny.count == 0);

    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&other, &ops) == 0);
    assert(jr_eventlog407_record(&other,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    f.write_fail = 1;
    assert(jr_eventlog407_import(&other, package, length) ==
           JR_EVENTLOG407_PACKAGE_ERR_STORAGE);
    assert(other.count == 1 && other.write_errors == 1);
    f.write_fail = 0;
    assert(jr_eventlog407_import(&other, package, length) ==
           JR_EVENTLOG407_PACKAGE_OK);
    assert(other.count == 2);
}

static void test_clear(void)
{
    reset_fake();
    ops.max_records = 4;
    f.now = 100;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(log.count == 2);
    assert(jr_eventlog407_clear(NULL) == 0);
    assert(jr_eventlog407_clear(&log) == 1);
    assert(log.count == 0 && log.next_sequence == 1 && !log.dirty);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 0);
    assert(f.length == JR_EVENTLOG407_HEADER_SIZE +
                       4 * JR_EVENTLOG407_RECORD_SIZE);
    assert(f.blob[8] == 0 && f.blob[9] == 0);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 0 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 1);
    assert(jr_eventlog407_record(&reloaded,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 4) == 1);
    assert(rows[0].sequence == 1 && rows[0].code == 1);

    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    f.write_fail = 1;
    assert(jr_eventlog407_clear(&log) == 0);
    assert(log.count == 1 && log.write_errors == 1);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 1);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_OEM_RETURN);
    f.write_fail = 0;
    assert(jr_eventlog407_clear(&log) == 1);
    assert(log.count == 0);

    reset_fake();
    ops.max_records = 4;
    f.read_fail = 1;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(log.corrupt == 1 && log.load_errors == 1);
    f.read_fail = 0;
    assert(jr_eventlog407_clear(&log) == 1);
    assert(log.corrupt == 0 && log.load_errors == 0);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 0 && reloaded.corrupt == 0);
}

static void test_clear_ports(void)
{
    reset_fake();
    ops.max_records = 8;
    f.now = 100;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(log.count == 5);
    assert(jr_eventlog407_clear_ports(NULL) == 0);
    assert(jr_eventlog407_clear_ports(&log) == 1);
    assert(log.count == 3 && !log.dirty && log.corrupt == 0);
    struct jr_eventlog407_record rows[8];
    assert(jr_eventlog407_snapshot(&log, rows, 8) == 3);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[0].sequence == 1 &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[1].sequence == 3 &&
           rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[2].sequence == 5);

    /* Persisted blob reloads with only the non-port records. */
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 3 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 6);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 8) == 3);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT);
    assert(jr_eventlog407_record(&reloaded,
        JR_EVENTLOG407_EVENT_PND_ERROR, -5) == 1);
    assert(reloaded.count == 4 && reloaded.next_sequence == 7);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 8) == 4);
    assert(rows[3].sequence == 6 &&
           rows[3].type == JR_EVENTLOG407_EVENT_PND_ERROR);

    /* Log with only port events becomes empty with reset sequence. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_PENDING) == 1);
    assert(jr_eventlog407_clear_ports(&log) == 1);
    assert(log.count == 0 && log.next_sequence == 1 && !log.dirty);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 0);
    assert(f.blob[8] == 0 && f.blob[9] == 0);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 0 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 1);

    /* Write failure preserves the current log and reports the error. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    f.write_fail = 1;
    assert(jr_eventlog407_clear_ports(&log) == 0);
    assert(log.count == 2 && log.write_errors == 1);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 2);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[1].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT);
    f.write_fail = 0;
    assert(jr_eventlog407_clear_ports(&log) == 1);
    assert(log.count == 1);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 1);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT);

    /* Corrupt recovery clears the corruption state when persisting. */
    reset_fake();
    ops.max_records = 4;
    f.read_fail = 1;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(log.corrupt == 1 && log.load_errors == 1);
    f.read_fail = 0;
    assert(jr_eventlog407_clear_ports(&log) == 1);
    assert(log.corrupt == 0 && log.load_errors == 0 && log.count == 0);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 0 && reloaded.corrupt == 0);
}

static void test_replace_ports(void)
{
    reset_fake();
    ops.max_records = 8;
    f.now = 100;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(log.count == 5);
    struct jr_eventlog407_record restored[3];
    memset(restored, 0, sizeof restored);
    restored[0].sequence = 2;
    restored[0].timestamp = 222;
    restored[0].code = JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR;
    restored[0].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    restored[0].flags = JR_EVENTLOG407_FLAG_TIME;
    restored[0].repeat = 2;
    restored[1].sequence = 4;
    restored[1].timestamp = 444;
    restored[1].code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    restored[1].type = JR_EVENTLOG407_EVENT_FRONT_PORT;
    restored[1].flags = JR_EVENTLOG407_FLAG_TIME;
    restored[1].repeat = 1;
    restored[2].sequence = 6;
    restored[2].timestamp = 666;
    restored[2].code = JR_EVENTLOG407_DASHBOARD_IO_ERROR;
    restored[2].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    restored[2].flags = JR_EVENTLOG407_FLAG_TIME;
    restored[2].repeat = 1;
    assert(jr_eventlog407_replace_ports(NULL, restored, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_INPUT);
    assert(jr_eventlog407_replace_ports(&log, NULL, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_INPUT);
    assert(jr_eventlog407_replace_ports(
               &log, restored, JR_EVENTLOG407_MAX_RECORDS + 1) ==
           JR_EVENTLOG407_REPLACE_ERR_RANGE);
    struct jr_eventlog407_record bad = restored[0];
    bad.type = JR_EVENTLOG407_EVENT_IPHONE_CONNECT;
    assert(jr_eventlog407_replace_ports(&log, &bad, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_RANGE);
    bad = restored[0];
    bad.repeat = 0;
    assert(jr_eventlog407_replace_ports(&log, &bad, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_RANGE);
    bad = restored[0];
    bad.sequence = 0;
    assert(jr_eventlog407_replace_ports(&log, &bad, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_RANGE);
    bad = restored[0];
    bad.flags = 0x02;
    assert(jr_eventlog407_replace_ports(&log, &bad, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_RANGE);
    assert(log.count == 5);

    assert(jr_eventlog407_replace_ports(&log, restored, 3) ==
           JR_EVENTLOG407_REPLACE_OK);
    assert(log.count == 6 && !log.dirty && log.corrupt == 0);
    struct jr_eventlog407_record rows[8];
    assert(jr_eventlog407_snapshot(&log, rows, 8) == 6);
    assert(rows[0].sequence == 1 &&
           rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[1].sequence == 2 &&
           rows[1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[1].code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR);
    assert(rows[1].timestamp == 222 && rows[1].repeat == 2 &&
           rows[2].sequence == 3 &&
           rows[2].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[3].sequence == 4 &&
           rows[3].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[3].timestamp == 444 &&
           rows[4].sequence == 5 &&
           rows[4].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[5].sequence == 6 &&
           rows[5].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[5].code == JR_EVENTLOG407_DASHBOARD_IO_ERROR &&
           rows[5].timestamp == 666);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 6 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 7);
    assert(jr_eventlog407_snapshot(&reloaded, rows, 8) == 6);
    assert(rows[1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[1].repeat == 2 &&
           rows[3].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[5].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT);
    assert(jr_eventlog407_record(&reloaded,
        JR_EVENTLOG407_EVENT_PND_ERROR, -5) == 1);
    assert(reloaded.count == 7 && reloaded.next_sequence == 8);

    /* Storage failure preserves the current log and reports the error. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    struct jr_eventlog407_record one;
    memset(&one, 0, sizeof one);
    one.sequence = 5;
    one.code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    one.type = JR_EVENTLOG407_EVENT_FRONT_PORT;
    one.repeat = 1;
    f.write_fail = 1;
    assert(jr_eventlog407_replace_ports(&log, &one, 1) ==
           JR_EVENTLOG407_REPLACE_ERR_STORAGE);
    assert(log.count == 2 && log.write_errors == 1);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 2);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT);
    f.write_fail = 0;
    assert(jr_eventlog407_replace_ports(&log, &one, 1) ==
           JR_EVENTLOG407_REPLACE_OK);
    assert(log.count == 2);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 2);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[1].sequence == 5 && rows[1].timestamp == 0);

    /* Overflow keeps the newest records within max_records. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_PND_ERROR, -5) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    struct jr_eventlog407_record two[2];
    memset(two, 0, sizeof two);
    two[0].sequence = 5;
    two[0].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    two[0].code = JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR;
    two[0].repeat = 1;
    two[1].sequence = 6;
    two[1].type = JR_EVENTLOG407_EVENT_FRONT_PORT;
    two[1].code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    two[1].repeat = 1;
    assert(jr_eventlog407_replace_ports(&log, two, 2) ==
           JR_EVENTLOG407_REPLACE_OK);
    assert(log.count == 4);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 4);
    assert(rows[0].sequence == 2 && rows[1].sequence == 3 &&
           rows[2].sequence == 5 && rows[3].sequence == 6);

    /* Empty replacement removes all port events and persists. */
    reset_fake();
    ops.max_records = 4;
    assert(jr_eventlog407_init(&log, &ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_eventlog407_replace_ports(&log, restored, 0) ==
           JR_EVENTLOG407_REPLACE_OK);
    assert(log.count == 0 && log.next_sequence == 1);
    assert(jr_eventlog407_init(&reloaded, &ops) == 0);
    assert(reloaded.count == 0 && reloaded.corrupt == 0);
}

int main(void)
{
    test_init_validation_and_empty();
    test_record_snapshot_and_time();
    test_rotation_and_reboot();
    test_corruption_and_version();
    test_write_errors();
    test_dedup();
    test_package_export_import();
    test_clear();
    test_clear_ports();
    test_replace_ports();
    puts("PASS eventlog407: rotation, CRC/version recovery, reboot reload, "
         "write errors, dedup, snapshots, package export/import, clear, "
         "port-event clear and port replacement");
    return 0;
}
