#include "../usb/displaytestreport407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_DISPLAYTESTREPORT407_PATH_MAX];
    uint8_t blob[JR_DISPLAYTESTREPORT407_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_displaytestreport407 report;
static struct jr_displaytestreport407_ops ops;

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

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void fill_data(struct jr_displaytestreport407_data *data)
{
    memset(data, 0, sizeof *data);
    data->color = 3;
    data->have_touch = 1;
    data->last_x = 320;
    data->last_y = 240;
    data->touches = 7;
    data->timed_out = 1;
    data->timeout_ready = 1;
    data->timeout_ms = 5000;
    data->elapsed_ms = 5200;
    data->updated_ms = 0x12345678u;
    data->have_time = 1;
}

static void test_path_and_init(void)
{
    char path[JR_DISPLAYTESTREPORT407_PATH_MAX];
    assert(jr_displaytestreport407_path("settings.bak", path,
                                        sizeof path) == 1);
    assert(!strcmp(path, "settings.bak.displaytest"));
    assert(jr_displaytestreport407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.displaytest"));
    assert(jr_displaytestreport407_path(NULL, path, sizeof path) == 0);
    assert(jr_displaytestreport407_path("", path, sizeof path) == 0);
    assert(jr_displaytestreport407_path("settings.bak", NULL, 10) == 0);
    char small[16];
    assert(jr_displaytestreport407_path("abc", small, 15) == 0);
    assert(jr_displaytestreport407_path("abc", small, 16) == 1);
    assert(!strcmp(small, "abc.displaytest"));

    reset_fake();
    assert(jr_displaytestreport407_init(NULL, &ops) == -1);
    assert(jr_displaytestreport407_init(&report, NULL) == -1);
    struct jr_displaytestreport407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_displaytestreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_displaytestreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_displaytestreport407_init(&report, &bad) == -1);
    assert(jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_displaytestreport407_result(NULL) ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_displaytestreport407_init(&report, &ops) == 0);
    assert(report.active && jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_OK);
    assert(!strcmp(jr_displaytestreport407_result_name(
                       JR_DISPLAYTESTREPORT407_OK), "ok"));
    assert(!strcmp(jr_displaytestreport407_result_name(
                       JR_DISPLAYTESTREPORT407_ERR_INPUT),
                   "invalid-input"));
    assert(!strcmp(jr_displaytestreport407_result_name(
                       JR_DISPLAYTESTREPORT407_ERR_FILE),
                   "usb-file-error"));
    assert(!strcmp(jr_displaytestreport407_result_name(99), "unknown"));
}

static void test_export_package(void)
{
    reset_fake();
    assert(jr_displaytestreport407_init(&report, &ops) == 0);
    struct jr_displaytestreport407_data data;
    fill_data(&data);
    assert(jr_displaytestreport407_export(&report, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.displaytest"));
    assert(f.length == JR_DISPLAYTESTREPORT407_PACKAGE_SIZE);
    assert(f.blob[0] == 'J' && f.blob[1] == 'D' && f.blob[2] == 'T' &&
           f.blob[3] == '1');
    assert(f.blob[4] == JR_DISPLAYTESTREPORT407_VERSION);
    assert(f.blob[5] == JR_DISPLAYTESTSCREEN407_COLORS);
    assert(f.blob[6] == JR_DISPLAYTESTREPORT407_BODY_SIZE);
    assert(f.blob[7] == 1);
    assert(get_u32(f.blob + 8) == 0x12345678u);
    uint32_t expected_crc = 0xffffffffu;
    expected_crc = crc32_bytes(expected_crc, f.blob, 12);
    expected_crc = crc32_bytes(expected_crc, f.blob +
                               JR_DISPLAYTESTREPORT407_HEADER_SIZE,
                               JR_DISPLAYTESTREPORT407_BODY_SIZE);
    assert(get_u32(f.blob + 12) == (expected_crc ^ 0xffffffffu));
    const uint8_t *body = f.blob + JR_DISPLAYTESTREPORT407_HEADER_SIZE;
    assert(body[0] == 3 && body[1] == 1 && body[2] == 1 && body[3] == 1);
    assert(get_u16(body + 4) == 320);
    assert(get_u16(body + 6) == 240);
    assert(get_u32(body + 8) == 7u);
    assert(get_u32(body + 12) == 5000u);
    assert(get_u32(body + 16) == 5200u);
    assert(report.exports == 1 && report.errors == 0 &&
           jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_OK);

    /* No touch, no platform clock and no timeout readiness are recorded. */
    memset(&data, 0, sizeof data);
    data.color = 0;
    data.have_touch = 0;
    data.last_x = 0;
    data.last_y = 0;
    data.touches = 0;
    data.timed_out = 0;
    data.timeout_ready = 0;
    data.timeout_ms = 0;
    data.elapsed_ms = 0;
    data.have_time = 0;
    data.updated_ms = 0xa5a5a5a5u;
    assert(jr_displaytestreport407_export(&report, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_OK);
    assert(f.blob[7] == 0);
    assert(get_u32(f.blob + 8) == 0xa5a5a5a5u);
    body = f.blob + JR_DISPLAYTESTREPORT407_HEADER_SIZE;
    assert(body[0] == 0 && body[1] == 0 && body[2] == 0 &&
           body[3] == 0);
    assert(get_u16(body + 4) == 0 && get_u16(body + 6) == 0);
    assert(get_u32(body + 8) == 0 && get_u32(body + 12) == 0 &&
           get_u32(body + 16) == 0);
    assert(report.exports == 2 && report.errors == 0);
}

static void test_invalid_and_file_errors(void)
{
    reset_fake();
    assert(jr_displaytestreport407_init(&report, &ops) == 0);
    struct jr_displaytestreport407_data data;
    fill_data(&data);
    assert(jr_displaytestreport407_export(NULL, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_displaytestreport407_export(&report, NULL,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_displaytestreport407_export(&report, &data, NULL) ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_displaytestreport407_export(&report, &data, "") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    struct jr_displaytestreport407_data bad = data;
    bad.color = -1;
    assert(jr_displaytestreport407_export(&report, &bad,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    bad = data;
    bad.color = JR_DISPLAYTESTSCREEN407_COLORS;
    assert(jr_displaytestreport407_export(&report, &bad,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(f.open_calls == 0 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 6 && report.exports == 0 &&
           jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_displaytestreport407_export(&report, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_FILE);
    assert(f.open_calls == 1 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 7 && report.exports == 0 &&
           jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_displaytestreport407_export(&report, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 && f.close_calls == 1);
    assert(report.errors == 8 && report.exports == 0 &&
           jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_displaytestreport407_export(&report, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_OK);
    assert(report.exports == 1 && report.errors == 8 &&
           jr_displaytestreport407_result(&report) ==
           JR_DISPLAYTESTREPORT407_OK);
    assert(jr_displaytestreport407_export(NULL, &data,
                                          "settings.bak.displaytest") ==
           JR_DISPLAYTESTREPORT407_ERR_INPUT);
}

int main(void)
{
    test_path_and_init();
    test_export_package();
    test_invalid_and_file_errors();
    puts("PASS displaytestreport407: versioned CRC32 display/touch report "
         "path, package fields, USB file failures and result counters");
    return 0;
}
