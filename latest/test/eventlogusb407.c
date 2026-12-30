#include "../usb/eventlogusb407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct file_fake {
    uint8_t data[600];
    size_t length;
    int present;
    int open_write_calls, write_calls, close_write_calls;
    int open_read_calls, read_calls, close_read_calls;
    int open_write_fail, write_fail;
    int open_read_fail, read_fail;
    size_t read_pos;
    size_t declared_override;
    int use_declared_override;
    char last_open_path[64];
};

struct store_fake {
    uint8_t blob[600];
    size_t length;
    int read_fail, write_fail;
    unsigned read_calls, write_calls;
};

static struct file_fake f;
static struct store_fake s;
static struct jr_eventlogusb407 usb;
static struct jr_eventlogusb407_ops usb_ops;
static struct jr_eventlog407 log;
static struct jr_eventlog407_ops log_ops;

static int log_read(void *ctx, uint8_t *buffer, size_t cap, size_t *length)
{
    assert(ctx == &s && buffer && length);
    s.read_calls++;
    if (s.read_fail) return 0;
    size_t copy = s.length < cap ? s.length : cap;
    if (copy) memcpy(buffer, s.blob, copy);
    *length = s.length;
    return 1;
}

static int log_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &s && data);
    s.write_calls++;
    if (s.write_fail) return 0;
    if (length > sizeof s.blob) return 0;
    memcpy(s.blob, data, length);
    s.length = length;
    return 1;
}

static int file_open_write(void *ctx, const char *path)
{
    assert(ctx == &f && path);
    f.open_write_calls++;
    snprintf(f.last_open_path, sizeof f.last_open_path, "%s", path);
    if (f.open_write_fail) return 0;
    f.length = 0;
    f.present = 0;
    return 1;
}

static int file_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data);
    f.write_calls++;
    if (f.write_fail) return 0;
    if (length > sizeof f.data) return 0;
    memcpy(f.data, data, length);
    f.length = length;
    f.present = 1;
    return 1;
}

static void file_close_write(void *ctx)
{
    assert(ctx == &f);
    f.close_write_calls++;
}

static int file_open_read(void *ctx, const char *path, size_t *size)
{
    assert(ctx == &f && path && size);
    f.open_read_calls++;
    snprintf(f.last_open_path, sizeof f.last_open_path, "%s", path);
    if (f.open_read_fail || !f.present) return 0;
    f.read_pos = 0;
    *size = f.use_declared_override ? f.declared_override : f.length;
    return 1;
}

static int file_read(void *ctx, uint8_t *buffer, size_t cap, size_t *length)
{
    assert(ctx == &f && buffer && length && cap > 0);
    f.read_calls++;
    if (f.read_fail) return 0;
    if (f.read_pos >= f.length) {
        *length = 0;
        return 1;
    }
    size_t remaining = f.length - f.read_pos;
    size_t take = remaining < cap ? remaining : cap;
    memcpy(buffer, f.data + f.read_pos, take);
    f.read_pos += take;
    *length = take;
    return 1;
}

static void file_close_read(void *ctx)
{
    assert(ctx == &f);
    f.close_read_calls++;
}

static void reset_all(void)
{
    memset(&f, 0, sizeof f);
    memset(&s, 0, sizeof s);
    memset(&usb, 0, sizeof usb);
    memset(&usb_ops, 0, sizeof usb_ops);
    memset(&log, 0, sizeof log);
    memset(&log_ops, 0, sizeof log_ops);
    usb_ops.ctx = &f;
    usb_ops.open_write = file_open_write;
    usb_ops.write = file_write;
    usb_ops.close_write = file_close_write;
    usb_ops.open_read = file_open_read;
    usb_ops.read = file_read;
    usb_ops.close_read = file_close_read;
    log_ops.ctx = &s;
    log_ops.read = log_read;
    log_ops.write = log_write;
    log_ops.max_records = 4;
}

static void setup(void)
{
    reset_all();
    assert(jr_eventlog407_init(&log, &log_ops) == 0);
    assert(jr_eventlogusb407_init(&usb, &usb_ops) == 0);
}

static void test_init_and_path(void)
{
    reset_all();
    assert(jr_eventlogusb407_init(NULL, &usb_ops) < 0);
    assert(jr_eventlogusb407_init(&usb, NULL) < 0);
    struct jr_eventlogusb407_ops bad = usb_ops;
    bad.open_write = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    bad = usb_ops;
    bad.write = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    bad = usb_ops;
    bad.close_write = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    bad = usb_ops;
    bad.open_read = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    bad = usb_ops;
    bad.read = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    bad = usb_ops;
    bad.close_read = NULL;
    assert(jr_eventlogusb407_init(&usb, &bad) < 0);
    assert(jr_eventlogusb407_init(&usb, &usb_ops) == 0);
    assert(jr_eventlogusb407_result(&usb) == JR_EVENTLOGUSB407_OK);
    assert(!strcmp(jr_eventlogusb407_result_name(JR_EVENTLOGUSB407_OK),
                   "ok"));
    assert(!strcmp(jr_eventlogusb407_result_name(
                       JR_EVENTLOGUSB407_ERR_FILE), "usb-file-error"));
    assert(!strcmp(jr_eventlogusb407_result_name(
                       JR_EVENTLOGUSB407_ERR_CHECKSUM),
                   "eventlog-checksum-mismatch"));
    assert(!strcmp(jr_eventlogusb407_result_name(99), "unknown"));

    char path[JR_EVENTLOGUSB407_PATH_MAX];
    assert(jr_eventlogusb407_path("settings.bak", path, sizeof path) == 1);
    assert(!strcmp(path, "settings.bak.log"));
    assert(jr_eventlogusb407_path(NULL, path, sizeof path) == 0);
    assert(jr_eventlogusb407_path("", path, sizeof path) == 0);
    assert(jr_eventlogusb407_path("settings.bak", path, 5) == 0);
    assert(jr_eventlogusb407_path("settings.bak", path, 6) == 0);
    assert(jr_eventlogusb407_path("a", path, 6) == 1);
    assert(!strcmp(path, "a.log"));
    assert(jr_eventlogusb407_path("settings.bak", NULL, 32) == 0);
}

static void test_export_file(void)
{
    setup();
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlogusb407_export(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_OK);
    assert(usb.exports == 1 && usb.errors == 0);
    assert(jr_eventlogusb407_result(&usb) == JR_EVENTLOGUSB407_OK);
    assert(f.open_write_calls == 1 && f.write_calls == 1 &&
           f.close_write_calls == 1);
    assert(!strcmp(f.last_open_path, "settings.bak.log"));
    assert(f.present &&
           f.length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
                       2 * JR_EVENTLOG407_RECORD_SIZE);
    assert(f.data[0] == 'J' && f.data[1] == 'E' &&
           f.data[2] == 'X' && f.data[3] == '1');

    size_t saved_length = f.length;
    uint8_t saved[600];
    memcpy(saved, f.data, saved_length);
    f.open_write_fail = 1;
    assert(jr_eventlogusb407_export(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_FILE);
    assert(usb.errors == 1 &&
           jr_eventlogusb407_result(&usb) == JR_EVENTLOGUSB407_ERR_FILE);
    assert(!strcmp(jr_eventlogusb407_result_name(
                       jr_eventlogusb407_result(&usb)), "usb-file-error"));
    assert(f.open_write_calls == 2 && f.present &&
           f.length == saved_length &&
           !memcmp(f.data, saved, saved_length));

    f.open_write_fail = 0;
    f.write_fail = 1;
    assert(jr_eventlogusb407_export(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_FILE);
    assert(f.close_write_calls == 2 && usb.errors == 2);

    f.write_fail = 0;
    assert(jr_eventlogusb407_export(&usb, NULL, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_INPUT);
    assert(jr_eventlogusb407_export(&usb, &log, "") ==
           JR_EVENTLOGUSB407_ERR_INPUT);
    assert(jr_eventlogusb407_export(NULL, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_INPUT);
    assert(usb.errors == 4);

    f.present = 1;
    f.length = saved_length;
    memcpy(f.data, saved, saved_length);
}

static void test_restore_valid_and_corrupt(void)
{
    setup();
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_eventlogusb407_export(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_OK);
    uint8_t package[600];
    size_t package_length = f.length;
    memcpy(package, f.data, package_length);

    reset_all();
    assert(jr_eventlog407_init(&log, &log_ops) == 0);
    assert(jr_eventlogusb407_init(&usb, &usb_ops) == 0);
    f.present = 1;
    f.length = package_length;
    memcpy(f.data, package, package_length);
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_OK);
    assert(usb.restores == 1 && usb.errors == 0);
    assert(!strcmp(f.last_open_path, "settings.bak.log"));
    assert(f.open_read_calls == 1 && f.read_calls >= 1 &&
           f.close_read_calls == 1);
    assert(log.count == 2 && log.next_sequence == 3);
    struct jr_eventlog407_record rows[4];
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 2);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[0].code == 7 && rows[0].sequence == 1);
    assert(rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[1].code == 2 && rows[1].sequence == 2);
    struct jr_eventlog407 reloaded;
    assert(jr_eventlog407_init(&reloaded, &log_ops) == 0);
    assert(reloaded.count == 2 && reloaded.corrupt == 0 &&
           reloaded.next_sequence == 3);

    /* Corrupt checksum leaves the live log unchanged. */
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    unsigned old_writes = s.write_calls;
    f.data[package_length - 1] ^= 0x40;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_CHECKSUM);
    assert(s.write_calls == old_writes);
    assert(log.count == 3 && jr_eventlog407_snapshot(&log, rows, 4) == 3);
    assert(rows[2].type == JR_EVENTLOG407_EVENT_OEM_RETURN);
    assert(strcmp(jr_eventlogusb407_result_name(
                      jr_eventlogusb407_result(&usb)),
                  "eventlog-checksum-mismatch") == 0);

    memcpy(f.data, package, package_length);
    f.data[0] = 'X';
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_MAGIC);
    memcpy(f.data, package, package_length);
    f.data[4] = JR_EVENTLOG407_PACKAGE_VERSION + 1;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_VERSION);
    memcpy(f.data, package, package_length);
    f.length = package_length - 1;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_SIZE);
    assert(log.count == 3);

    /* Incompatible record count for a smaller destination log. */
    reset_all();
    log_ops.max_records = 1;
    assert(jr_eventlog407_init(&log, &log_ops) == 0);
    assert(jr_eventlogusb407_init(&usb, &usb_ops) == 0);
    f.present = 1;
    f.length = package_length;
    memcpy(f.data, package, package_length);
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_RANGE);
    assert(log.count == 0 && s.length == 0);
}

static void test_restore_file_errors(void)
{
    setup();
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_eventlogusb407_export(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_OK);
    uint8_t package[600];
    size_t package_length = f.length;
    memcpy(package, f.data, package_length);

    reset_all();
    assert(jr_eventlog407_init(&log, &log_ops) == 0);
    assert(jr_eventlogusb407_init(&usb, &usb_ops) == 0);
    assert(jr_eventlog407_record(&log,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    struct jr_eventlog407_record rows[4];
    unsigned old_writes = s.write_calls;

    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_FILE);
    assert(f.open_read_calls == 1 && f.close_read_calls == 0);
    assert(usb.errors == 1 && log.count == 1 && s.write_calls == old_writes);

    f.present = 1;
    f.length = package_length;
    memcpy(f.data, package, package_length);
    f.open_read_fail = 1;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_FILE);
    assert(log.count == 1);

    f.open_read_fail = 0;
    f.declared_override = JR_EVENTLOG407_PACKAGE_MAX_SIZE + 1;
    f.use_declared_override = 1;
    int closes = f.close_read_calls;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_SIZE);
    assert(f.close_read_calls == closes + 1 && log.count == 1);

    f.use_declared_override = 0;
    f.read_fail = 1;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_FILE);
    assert(f.close_read_calls >= closes + 2 && log.count == 1);
    assert(jr_eventlog407_snapshot(&log, rows, 4) == 1);
    assert(rows[0].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[0].code == 1);

    f.read_fail = 0;
    f.length = 0;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_SIZE);
    assert(log.count == 1);

    assert(jr_eventlogusb407_restore(&usb, NULL, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_INPUT);
    assert(jr_eventlogusb407_restore(&usb, &log, "") ==
           JR_EVENTLOGUSB407_ERR_INPUT);
    assert(jr_eventlogusb407_restore(NULL, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_INPUT);

    /* Event-log storage write failure during import preserves the log. */
    f.length = package_length;
    memcpy(f.data, package, package_length);
    s.write_fail = 1;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_ERR_STORAGE);
    assert(log.count == 1 && log.write_errors == 1);
    s.write_fail = 0;
    assert(jr_eventlogusb407_restore(&usb, &log, "settings.bak.log") ==
           JR_EVENTLOGUSB407_OK);
    assert(log.count == 1 && log.corrupt == 0);
}

int main(void)
{
    test_init_and_path();
    test_export_file();
    test_restore_valid_and_corrupt();
    test_restore_file_errors();
    puts("PASS eventlogusb407: package export/restore, validation, "
         "corruption and USB file errors");
    return 0;
}
