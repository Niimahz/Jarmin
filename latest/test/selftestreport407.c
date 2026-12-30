#include "../usb/selftestreport407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_SELFTESTREPORT407_PATH_MAX];
    uint8_t blob[JR_SELFTESTREPORT407_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_selftestreport407 report;
static struct jr_selftestreport407_ops ops;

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

static void fill_data(struct jr_selftestreport407_data *data)
{
    memset(data, 0, sizeof *data);
    data->overall = JR_SELFTEST407_FAIL;
    data->error_count = 2;
    data->dashboard_status = JR_SELFTEST407_PASS;
    strcpy(data->dashboard_reason, "slot0 route ok");
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        data->row_status[row] = row == JR_SELFTEST407_ROW_AUTH ?
            JR_SELFTEST407_FAIL : (row == JR_SELFTEST407_ROW_NETWORK ?
            JR_SELFTEST407_UNKNOWN : JR_SELFTEST407_PASS);
        snprintf(data->row_reason[row], JR_SELFTEST407_REASON_MAX,
                 "row-%u", row);
        data->row_checked_ms[row] = 0x1000u + row * 0x10u;
    }
    data->updated_ms = 0x12345678u;
    data->have_time = 1;
}

static void test_path_and_init(void)
{
    char path[JR_SELFTESTREPORT407_PATH_MAX];
    assert(jr_selftestreport407_path("settings.bak", path, sizeof path) ==
           1);
    assert(!strcmp(path, "settings.bak.selftest"));
    assert(jr_selftestreport407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.selftest"));
    assert(jr_selftestreport407_path(NULL, path, sizeof path) == 0);
    assert(jr_selftestreport407_path("", path, sizeof path) == 0);
    assert(jr_selftestreport407_path("settings.bak", NULL, 10) == 0);
    char small[13];
    assert(jr_selftestreport407_path("abc", small, 12) == 0);
    assert(jr_selftestreport407_path("abc", small, 13) == 1);
    assert(!strcmp(small, "abc.selftest"));

    reset_fake();
    assert(jr_selftestreport407_init(NULL, &ops) == -1);
    assert(jr_selftestreport407_init(&report, NULL) == -1);
    struct jr_selftestreport407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_selftestreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_selftestreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_selftestreport407_init(&report, &bad) == -1);
    assert(jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_selftestreport407_result(NULL) ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_selftestreport407_init(&report, &ops) == 0);
    assert(report.active && jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_OK);
    assert(!strcmp(jr_selftestreport407_result_name(
                       JR_SELFTESTREPORT407_OK), "ok"));
    assert(!strcmp(jr_selftestreport407_result_name(
                       JR_SELFTESTREPORT407_ERR_INPUT), "invalid-input"));
    assert(!strcmp(jr_selftestreport407_result_name(
                       JR_SELFTESTREPORT407_ERR_FILE), "usb-file-error"));
    assert(!strcmp(jr_selftestreport407_result_name(99), "unknown"));
}

static void test_export_package(void)
{
    reset_fake();
    assert(jr_selftestreport407_init(&report, &ops) == 0);
    struct jr_selftestreport407_data data;
    fill_data(&data);
    assert(jr_selftestreport407_export(&report, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.selftest"));
    assert(f.length == JR_SELFTESTREPORT407_PACKAGE_SIZE);
    assert(f.blob[0] == 'J' && f.blob[1] == 'S' && f.blob[2] == 'T' &&
           f.blob[3] == '1');
    assert(f.blob[4] == JR_SELFTESTREPORT407_VERSION);
    assert(f.blob[5] == JR_SELFTEST407_ROWS);
    assert(f.blob[6] == JR_SELFTEST407_REASON_MAX);
    assert(f.blob[7] == 1);
    assert(get_u32(f.blob + 8) == 0x12345678u);
    uint32_t expected_crc = 0xffffffffu;
    expected_crc = crc32_bytes(expected_crc, f.blob, 12);
    expected_crc = crc32_bytes(expected_crc, f.blob +
                               JR_SELFTESTREPORT407_HEADER_SIZE,
                               JR_SELFTESTREPORT407_PACKAGE_SIZE -
                               JR_SELFTESTREPORT407_HEADER_SIZE);
    assert(get_u32(f.blob + 12) == (expected_crc ^ 0xffffffffu));
    const uint8_t *body = f.blob + JR_SELFTESTREPORT407_HEADER_SIZE;
    assert(body[0] == JR_SELFTEST407_FAIL);
    assert(get_u32(body + 1) == 2u);
    assert(body[5] == JR_SELFTEST407_PASS);
    assert(!strcmp((const char *)(body + 6), "slot0 route ok"));
    const uint8_t *rows = body + JR_SELFTESTREPORT407_BODY_FIXED_SIZE;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        const uint8_t *entry = rows + row * JR_SELFTESTREPORT407_ROW_SIZE;
        assert(entry[0] == data.row_status[row]);
        assert(get_u32(entry + 1) == data.row_checked_ms[row]);
        assert(!strcmp((const char *)(entry + 5), data.row_reason[row]));
    }
    assert(report.exports == 1 && report.errors == 0 &&
           jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_OK);

    /* Long reason strings are truncated to the fixed field length. */
    memset(&data, 0, sizeof data);
    data.overall = JR_SELFTEST407_PASS;
    data.dashboard_status = JR_SELFTEST407_UNKNOWN;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        data.row_status[row] = JR_SELFTEST407_PASS;
        memset(data.row_reason[row], 'x', sizeof data.row_reason[row]);
    }
    memset(data.dashboard_reason, 'y', sizeof data.dashboard_reason);
    data.have_time = 0;
    data.updated_ms = 0xa5a5a5a5u;
    assert(jr_selftestreport407_export(&report, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_OK);
    assert(f.blob[7] == 0);
    assert(get_u32(f.blob + 8) == 0xa5a5a5a5u);
    body = f.blob + JR_SELFTESTREPORT407_HEADER_SIZE;
    assert(body[6 + JR_SELFTEST407_REASON_MAX - 1] == 0);
    for (unsigned i = 6; i < 6 + JR_SELFTEST407_REASON_MAX - 1; i++)
        assert(body[i] == 'y');
    rows = body + JR_SELFTESTREPORT407_BODY_FIXED_SIZE;
    const uint8_t *entry = rows + 5;
    assert(entry[5 + JR_SELFTEST407_REASON_MAX - 1] == 0);
    for (unsigned i = 5; i < 5 + JR_SELFTEST407_REASON_MAX - 1; i++)
        assert(entry[i] == 'x');
    assert(report.exports == 2 && report.errors == 0);
}

static void test_invalid_and_file_errors(void)
{
    reset_fake();
    assert(jr_selftestreport407_init(&report, &ops) == 0);
    struct jr_selftestreport407_data data;
    fill_data(&data);
    assert(jr_selftestreport407_export(NULL, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_selftestreport407_export(&report, NULL,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_selftestreport407_export(&report, &data, NULL) ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_selftestreport407_export(&report, &data, "") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    struct jr_selftestreport407_data bad = data;
    bad.overall = 9;
    assert(jr_selftestreport407_export(&report, &bad,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    bad = data;
    bad.dashboard_status = -1;
    assert(jr_selftestreport407_export(&report, &bad,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    bad = data;
    bad.row_status[JR_SELFTEST407_ROW_AUTH] = 3;
    assert(jr_selftestreport407_export(&report, &bad,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(f.open_calls == 0 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 6 && report.exports == 0 &&
           jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_selftestreport407_export(&report, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_FILE);
    assert(f.open_calls == 1 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 7 && report.exports == 0 &&
           jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_selftestreport407_export(&report, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 && f.close_calls == 1);
    assert(report.errors == 8 && report.exports == 0 &&
           jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_selftestreport407_export(&report, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_OK);
    assert(report.exports == 1 && report.errors == 8 &&
           jr_selftestreport407_result(&report) ==
           JR_SELFTESTREPORT407_OK);
    assert(jr_selftestreport407_export(NULL, &data,
                                       "settings.bak.selftest") ==
           JR_SELFTESTREPORT407_ERR_INPUT);
}

int main(void)
{
    test_path_and_init();
    test_export_package();
    test_invalid_and_file_errors();
    puts("PASS selftestreport407: versioned CRC32 self-test report path, "
         "package fields, USB file failures and result counters");
    return 0;
}
