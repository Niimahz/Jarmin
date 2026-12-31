#include "../usb/usbmonitorreport407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_USBMONITORREPORT407_PATH_MAX];
    uint8_t blob[JR_USBMONITORREPORT407_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_usbmonitorreport407 report;
static struct jr_usbmonitorreport407_ops ops;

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

static void fill_data(struct jr_usbmonitorreport407_data *data)
{
    memset(data, 0, sizeof *data);
    data->monitor_enabled = 1;
    data->log_available = 1;
    data->log_corrupt = 0;
    data->checked_ms = 0x11223344u;
    data->have_time = 1;
    struct jr_usbmonitorscreen407_port *p0 = &data->ports[0];
    p0->state = 3;
    p0->have_sample = 1;
    p0->last_ms = 2000;
    p0->probes = 4;
    p0->transitions = 2;
    p0->errors = 1;
    struct jr_usbmonitorscreen407_port *p1 = &data->ports[1];
    p1->state = 1;
    p1->have_sample = 1;
    p1->last_ms = 1000;
    p1->probes = 3;
    p1->transitions = 1;
    p1->errors = 0;
    data->event_count = 2;
    data->events[0].port = 0;
    data->events[0].state = 3;
    data->events[0].timestamp = 2000;
    data->events[0].have_time = 1;
    data->events[0].repeat = 1;
    data->events[1].port = 1;
    data->events[1].state = 1;
    data->events[1].timestamp = 1000;
    data->events[1].have_time = 1;
    data->events[1].repeat = 2;
}

static void test_path_and_init(void)
{
    char path[JR_USBMONITORREPORT407_PATH_MAX];
    assert(jr_usbmonitorreport407_path("settings.bak", path, sizeof path) ==
           1);
    assert(!strcmp(path, "settings.bak.usbmonitor"));
    assert(jr_usbmonitorreport407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.usbmonitor"));
    assert(jr_usbmonitorreport407_path(NULL, path, sizeof path) == 0);
    assert(jr_usbmonitorreport407_path("", path, sizeof path) == 0);
    assert(jr_usbmonitorreport407_path("settings.bak", NULL, 10) == 0);
    char small[16];
    assert(jr_usbmonitorreport407_path("abc", small, 14) == 0);
    assert(jr_usbmonitorreport407_path("abc", small, 15) == 1);
    assert(!strcmp(small, "abc.usbmonitor"));

    reset_fake();
    assert(jr_usbmonitorreport407_init(NULL, &ops) == -1);
    assert(jr_usbmonitorreport407_init(&report, NULL) == -1);
    struct jr_usbmonitorreport407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_usbmonitorreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_usbmonitorreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_usbmonitorreport407_init(&report, &bad) == -1);
    assert(jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_usbmonitorreport407_result(NULL) ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_usbmonitorreport407_init(&report, &ops) == 0);
    assert(report.active && jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_OK);
    assert(!strcmp(jr_usbmonitorreport407_result_name(
                       JR_USBMONITORREPORT407_OK), "ok"));
    assert(!strcmp(jr_usbmonitorreport407_result_name(
                       JR_USBMONITORREPORT407_ERR_INPUT), "invalid-input"));
    assert(!strcmp(jr_usbmonitorreport407_result_name(
                       JR_USBMONITORREPORT407_ERR_FILE), "usb-file-error"));
    assert(!strcmp(jr_usbmonitorreport407_result_name(99), "unknown"));
}

static void test_export_package(void)
{
    reset_fake();
    assert(jr_usbmonitorreport407_init(&report, &ops) == 0);
    struct jr_usbmonitorreport407_data data;
    fill_data(&data);
    assert(jr_usbmonitorreport407_export(&report, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.usbmonitor"));
    assert(f.length == JR_USBMONITORREPORT407_PACKAGE_SIZE);
    assert(f.blob[0] == 'J' && f.blob[1] == 'U' && f.blob[2] == 'M' &&
           f.blob[3] == '1');
    assert(f.blob[4] == JR_USBMONITORREPORT407_VERSION);
    assert(f.blob[5] == JR_USBMONITORSCREEN407_PORTS);
    assert(f.blob[6] == JR_USBMONITORSCREEN407_MAX_EVENTS);
    assert(f.blob[7] == 0x0B);
    assert(get_u32(f.blob + 8) == 0x11223344u);
    uint32_t expected_crc = 0xffffffffu;
    expected_crc = crc32_bytes(expected_crc, f.blob, 12);
    expected_crc = crc32_bytes(expected_crc,
                               f.blob + JR_USBMONITORREPORT407_HEADER_SIZE,
                               JR_USBMONITORREPORT407_PACKAGE_SIZE -
                               JR_USBMONITORREPORT407_HEADER_SIZE);
    assert(get_u32(f.blob + 12) == (expected_crc ^ 0xffffffffu));
    const uint8_t *body = f.blob + JR_USBMONITORREPORT407_HEADER_SIZE;
    assert(get_u32(body) == 2u);
    const uint8_t *p0 = body + JR_USBMONITORREPORT407_EVENT_COUNT_SIZE;
    assert(p0[0] == 0 && p0[1] == 1 && p0[2] == 3);
    assert(get_u32(p0 + 4) == 2000u && get_u32(p0 + 8) == 4u &&
           get_u32(p0 + 12) == 2u && get_u32(p0 + 16) == 1u);
    const uint8_t *p1 = p0 + JR_USBMONITORREPORT407_PORT_SIZE;
    assert(p1[0] == 1 && p1[1] == 1 && p1[2] == 1);
    assert(get_u32(p1 + 4) == 1000u && get_u32(p1 + 8) == 3u &&
           get_u32(p1 + 12) == 1u && get_u32(p1 + 16) == 0u);
    const uint8_t *ev =
        p1 + JR_USBMONITORREPORT407_PORT_SIZE;
    assert(ev[0] == 0 && ev[1] == 3 && ev[2] == 1);
    assert(get_u32(ev + 4) == 2000u && get_u32(ev + 8) == 1u);
    ev += JR_USBMONITORREPORT407_EVENT_SIZE;
    assert(ev[0] == 1 && ev[1] == 1 && ev[2] == 1);
    assert(get_u32(ev + 4) == 1000u && get_u32(ev + 8) == 2u);
    assert(report.exports == 1 && report.errors == 0 &&
           jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_OK);

    /* Flags without time/corrupt log and no events. */
    memset(&data, 0, sizeof data);
    data->monitor_enabled = 1;
    data->log_corrupt = 1;
    assert(jr_usbmonitorreport407_export(&report, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_OK);
    assert(f.blob[7] == 0x05);
    body = f.blob + JR_USBMONITORREPORT407_HEADER_SIZE;
    assert(get_u32(body) == 0u);
    assert(report.exports == 2 && report.errors == 0);
}

static void test_invalid_and_file_errors(void)
{
    reset_fake();
    assert(jr_usbmonitorreport407_init(&report, &ops) == 0);
    struct jr_usbmonitorreport407_data data;
    fill_data(&data);
    assert(jr_usbmonitorreport407_export(NULL, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_usbmonitorreport407_export(&report, NULL,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_usbmonitorreport407_export(&report, &data, NULL) ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_usbmonitorreport407_export(&report, &data, "") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    struct jr_usbmonitorreport407_data bad = data;
    bad.ports[0].state = 8;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    bad = data;
    bad.ports[1].state = -1;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    bad = data;
    bad.event_count = JR_USBMONITORSCREEN407_MAX_EVENTS + 1;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    bad = data;
    bad.events[0].port = 2;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    bad = data;
    bad.events[1].state = 9;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    bad = data;
    bad.events[1].repeat = 0;
    assert(jr_usbmonitorreport407_export(&report, &bad,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
    assert(f.open_calls == 0 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 10 && report.exports == 0 &&
           jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_usbmonitorreport407_export(&report, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_FILE);
    assert(f.open_calls == 1 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 11 && report.exports == 0 &&
           jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_usbmonitorreport407_export(&report, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 && f.close_calls == 1);
    assert(report.errors == 12 && report.exports == 0 &&
           jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_usbmonitorreport407_export(&report, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_OK);
    assert(report.exports == 1 && report.errors == 12 &&
           jr_usbmonitorreport407_result(&report) ==
           JR_USBMONITORREPORT407_OK);
    assert(jr_usbmonitorreport407_export(NULL, &data,
                                         "settings.bak.usbmonitor") ==
           JR_USBMONITORREPORT407_ERR_INPUT);
}

int main(void)
{
    test_path_and_init();
    test_export_package();
    test_invalid_and_file_errors();
    puts("PASS usbmonitorreport407: versioned CRC32 USB monitor report path, "
         "port rows and transition events, USB file failures and result "
         "counters");
    return 0;
}
