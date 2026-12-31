#include "../usb/usbtransitionreport407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    uint8_t blob[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_usbtransitionreport407 report;
static struct jr_usbtransitionreport407_ops ops;

static int open_write_cb(void *ctx, const char *path)
{
    assert(ctx == &f && path && path[0]);
    f.open_calls++;
    snprintf(f.path, sizeof f.path, "%s", path);
    f.wrote = 0;
    f.length = 0;
    if (f.open_fail) return 0;
    return 1;
}

static int write_cb(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data);
    f.write_calls++;
    if (f.write_fail) return 0;
    assert(length <= sizeof f.blob);
    memcpy(f.blob, data, length);
    f.length = length;
    f.wrote = 1;
    return 1;
}

static void close_write_cb(void *ctx)
{
    assert(ctx == &f);
    f.close_calls++;
}

static void reset_fake(void)
{
    memset(&f, 0, sizeof f);
    memset(&report, 0, sizeof report);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.open_write = open_write_cb;
    ops.write = write_cb;
    ops.close_write = close_write_cb;
}

static uint32_t crc32_bytes(uint32_t crc, const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++) {
            uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return crc;
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
    p[2] = (uint8_t)((v >> 16) & 0xff);
    p[3] = (uint8_t)(v >> 24);
}

static void fix_crc(uint8_t *blob)
{
    uint32_t crc = 0xffffffffu;
    crc = crc32_bytes(crc, blob, 12);
    crc = crc32_bytes(
        crc, blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE,
        JR_USBTRANSITIONREPORT407_PACKAGE_SIZE -
            JR_USBTRANSITIONREPORT407_HEADER_SIZE);
    put_u32(blob + 12, crc ^ 0xffffffffu);
}

static void fill_data(struct jr_usbtransitionreport407_data *data)
{
    memset(data, 0, sizeof *data);
    data->filter = JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD;
    data->checked_ms = 0x11223344u;
    data->have_time = 1;
    data->event_count = 2;
    data->events[0].sequence = 5;
    data->events[0].timestamp = 2000;
    data->events[0].have_time = 1;
    data->events[0].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    data->events[0].code = JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR;
    data->events[0].repeat = 2;
    data->events[1].sequence = 8;
    data->events[1].timestamp = 5000;
    data->events[1].have_time = 1;
    data->events[1].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    data->events[1].code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    data->events[1].repeat = 1;
}

static void test_path_and_init(void)
{
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    assert(jr_usbtransitionreport407_path("settings.bak", path,
                                          sizeof path) == 1);
    assert(!strcmp(path, "settings.bak.usbtransitions"));
    assert(jr_usbtransitionreport407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.usbtransitions"));
    assert(jr_usbtransitionreport407_path(NULL, path, sizeof path) == 0);
    assert(jr_usbtransitionreport407_path("", path, sizeof path) == 0);
    assert(jr_usbtransitionreport407_path("settings.bak", NULL, 10) == 0);
    char small[24];
    assert(jr_usbtransitionreport407_path("abc", small, 18) == 0);
    assert(jr_usbtransitionreport407_path("abc", small, 19) == 1);
    assert(!strcmp(small, "abc.usbtransitions"));

    reset_fake();
    assert(jr_usbtransitionreport407_init(NULL, &ops) == -1);
    assert(jr_usbtransitionreport407_init(&report, NULL) == -1);
    struct jr_usbtransitionreport407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_usbtransitionreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_usbtransitionreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_usbtransitionreport407_init(&report, &bad) == -1);
    assert(jr_usbtransitionreport407_result(&report) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_result(NULL) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_init(&report, &ops) == 0);
    assert(report.active && jr_usbtransitionreport407_result(&report) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_OK), "ok"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_INPUT),
                   "invalid-input"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_FILE),
                   "usb-file-error"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(99),
                   "unknown"));
}

static void test_export_package(void)
{
    reset_fake();
    assert(jr_usbtransitionreport407_init(&report, &ops) == 0);
    struct jr_usbtransitionreport407_data data;
    fill_data(&data);
    assert(jr_usbtransitionreport407_export(&report, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.usbtransitions"));
    assert(f.length == JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    assert(f.blob[0] == 'J' && f.blob[1] == 'U' && f.blob[2] == 'T' &&
           f.blob[3] == '1');
    assert(f.blob[4] == JR_USBTRANSITIONREPORT407_VERSION);
    assert(f.blob[5] == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD);
    assert(f.blob[6] == JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
    assert(f.blob[7] == 0x01);
    assert(get_u32(f.blob + 8) == 0x11223344u);
    uint32_t expected_crc = 0xffffffffu;
    expected_crc = crc32_bytes(expected_crc, f.blob, 12);
    expected_crc = crc32_bytes(
        expected_crc,
        f.blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE,
        JR_USBTRANSITIONREPORT407_PACKAGE_SIZE -
            JR_USBTRANSITIONREPORT407_HEADER_SIZE);
    assert(get_u32(f.blob + 12) == (expected_crc ^ 0xffffffffu));
    const uint8_t *body =
        f.blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    assert(get_u32(body) == 2u);
    const uint8_t *e0 =
        body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    assert(get_u32(e0) == 5u && get_u32(e0 + 4) == 2000u &&
           e0[8] == 1 &&
           e0[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)get_u32(e0 + 10) ==
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
           get_u32(e0 + 14) == 2u);
    const uint8_t *e1 = e0 + JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    assert(get_u32(e1) == 8u && get_u32(e1 + 4) == 5000u &&
           e1[8] == 1 &&
           e1[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)get_u32(e1 + 10) == JR_EVENTLOG407_DASHBOARD_HEALTHY &&
           get_u32(e1 + 14) == 1u);
    assert(report.exports == 1 && report.errors == 0 &&
           jr_usbtransitionreport407_result(&report) ==
               JR_USBTRANSITIONREPORT407_OK);

    /* Empty ALL report without time. */
    memset(&data, 0, sizeof data);
    data.filter = JR_USBTRANSITIONSCREEN407_FILTER_ALL;
    assert(jr_usbtransitionreport407_export(&report, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(f.blob[5] == JR_USBTRANSITIONSCREEN407_FILTER_ALL &&
           f.blob[7] == 0);
    assert(get_u32(f.blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE) == 0u);
    assert(report.exports == 2 && report.errors == 0);
}

static void test_invalid_and_file_errors(void)
{
    reset_fake();
    assert(jr_usbtransitionreport407_init(&report, &ops) == 0);
    struct jr_usbtransitionreport407_data data;
    fill_data(&data);
    assert(jr_usbtransitionreport407_export(NULL, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_export(&report, NULL,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_export(&report, &data, NULL) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_export(&report, &data, "") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    struct jr_usbtransitionreport407_data bad = data;
    bad.filter = JR_USBTRANSITIONSCREEN407_FILTER_COUNT;
    assert(jr_usbtransitionreport407_export(&report, &bad,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    bad = data;
    bad.filter = -1;
    assert(jr_usbtransitionreport407_export(&report, &bad,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    bad = data;
    bad.event_count = JR_USBTRANSITIONSCREEN407_MAX_RECORDS + 1;
    assert(jr_usbtransitionreport407_export(&report, &bad,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    bad = data;
    bad.events[0].type = JR_EVENTLOG407_EVENT_IPHONE_CONNECT;
    assert(jr_usbtransitionreport407_export(&report, &bad,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    bad = data;
    bad.events[1].repeat = 0;
    assert(jr_usbtransitionreport407_export(&report, &bad,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(f.open_calls == 0 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 8 && report.exports == 0 &&
           jr_usbtransitionreport407_result(&report) ==
               JR_USBTRANSITIONREPORT407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_usbtransitionreport407_export(&report, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(f.open_calls == 1 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 9 && report.exports == 0 &&
           jr_usbtransitionreport407_result(&report) ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_usbtransitionreport407_export(&report, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 && f.close_calls == 1);
    assert(report.errors == 10 && report.exports == 0 &&
           jr_usbtransitionreport407_result(&report) ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_usbtransitionreport407_export(&report, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(report.exports == 1 && report.errors == 10 &&
           jr_usbtransitionreport407_result(&report) ==
               JR_USBTRANSITIONREPORT407_OK);
    assert(jr_usbtransitionreport407_export(NULL, &data,
                                            "settings.bak.usbtransitions") ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
}

static void test_decode_package(void)
{
    reset_fake();
    assert(jr_usbtransitionreport407_init(&report, &ops) == 0);
    struct jr_usbtransitionreport407_data data;
    fill_data(&data);
    uint8_t blob[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t length = 0;
    assert(jr_usbtransitionreport407_encode(&data, blob, sizeof blob,
                                            &length) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(length == JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    struct jr_usbtransitionreport407_data out;
    assert(jr_usbtransitionreport407_decode(blob, length, &out) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(out.filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           out.checked_ms == 0x11223344u && out.have_time &&
           out.event_count == 2);
    assert(out.events[0].sequence == 5 &&
           out.events[0].timestamp == 2000 && out.events[0].have_time &&
           out.events[0].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           out.events[0].code ==
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
           out.events[0].repeat == 2);
    assert(out.events[1].sequence == 8 &&
           out.events[1].timestamp == 5000 && out.events[1].have_time &&
           out.events[1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           out.events[1].code == JR_EVENTLOG407_DASHBOARD_HEALTHY &&
           out.events[1].repeat == 1);
    assert(jr_usbtransitionreport407_decode(NULL, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_decode(blob, length, NULL) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_usbtransitionreport407_decode(blob, length - 1, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_SIZE);
    assert(jr_usbtransitionreport407_decode(blob, length + 1, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_SIZE);

    uint8_t bad[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    memcpy(bad, blob, length);
    bad[0] = 'K';
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_MAGIC);
    memcpy(bad, blob, length);
    bad[4] = JR_USBTRANSITIONREPORT407_VERSION + 1;
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_VERSION);
    memcpy(bad, blob, length);
    bad[6] = JR_USBTRANSITIONSCREEN407_MAX_RECORDS - 1;
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_SIZE);
    memcpy(bad, blob, length);
    bad[length - 1] ^= 0x20;
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_CHECKSUM);
    memcpy(bad, blob, length);
    bad[12] ^= 0x01;
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_CHECKSUM);

    const size_t body = JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    const size_t e0 =
        body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    memcpy(bad, blob, length);
    bad[5] = JR_USBTRANSITIONSCREEN407_FILTER_COUNT;
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    bad[7] = 0x02;
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    put_u32(bad + body,
            JR_USBTRANSITIONSCREEN407_MAX_RECORDS + 1);
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    bad[e0 + 9] = JR_EVENTLOG407_EVENT_IPHONE_CONNECT;
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    put_u32(bad + e0 + 14, 0);
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    put_u32(bad + e0 + 14, 0x10000u);
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    put_u32(bad + e0, 0);
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);
    memcpy(bad, blob, length);
    bad[e0 + 8] = 2;
    fix_crc(bad);
    assert(jr_usbtransitionreport407_decode(bad, length, &out) ==
           JR_USBTRANSITIONREPORT407_ERR_RANGE);

    /* No-time records reset timestamps to zero when decoded. */
    memset(&data, 0, sizeof data);
    data.filter = JR_USBTRANSITIONSCREEN407_FILTER_ALL;
    data.event_count = 1;
    data.events[0].sequence = 3;
    data.events[0].timestamp = 777;
    data.events[0].have_time = 0;
    data.events[0].type = JR_EVENTLOG407_EVENT_FRONT_PORT;
    data.events[0].code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    data.events[0].repeat = 1;
    assert(jr_usbtransitionreport407_encode(&data, blob, sizeof blob,
                                            &length) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(jr_usbtransitionreport407_decode(blob, length, &out) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(out.have_time == 0 && out.event_count == 1 &&
           out.events[0].have_time == 0 &&
           out.events[0].timestamp == 0 &&
           out.events[0].type == JR_EVENTLOG407_EVENT_FRONT_PORT);

    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_SIZE),
                   "transition-size-error"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_MAGIC),
                   "transition-magic-mismatch"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_VERSION),
                   "transition-version-mismatch"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_CHECKSUM),
                   "transition-checksum-mismatch"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_RANGE),
                   "transition-out-of-range"));
    assert(!strcmp(jr_usbtransitionreport407_result_name(
                       JR_USBTRANSITIONREPORT407_ERR_STORAGE),
                   "transition-storage-error"));
}

int main(void)
{
    test_path_and_init();
    test_export_package();
    test_invalid_and_file_errors();
    test_decode_package();
    puts("PASS usbtransitionreport407: versioned CRC32 USB transition "
         "history report path, filtered event fields, package decode and "
         "validation, USB file failures and result counters");
    return 0;
}
