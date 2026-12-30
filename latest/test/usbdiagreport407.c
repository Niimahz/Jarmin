#include "../usb/usbdiagreport407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_USBDIAGREPORT407_PATH_MAX];
    uint8_t blob[JR_USBDIAGREPORT407_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_usbdiagreport407 report;
static struct jr_usbdiagreport407_ops ops;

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

static void fill_data(struct jr_usbdiagreport407_data *data)
{
    memset(data, 0, sizeof *data);
    struct jr_usbdiag407_port *p0 = &data->ports[0];
    p0->available = 1;
    p0->level = JR_USBDIAG407_OK;
    p0->route = JR_USBDIAG407_ROUTE_OK;
    p0->ready = 1;
    p0->have_cfg = 1;
    p0->cfg = 0x0440;
    p0->slot = 0;
    p0->generation = 0x12345678u;
    p0->guard_enabled = 1;
    p0->guard_state = JR_USBGUARD407_HEALTHY;
    p0->guard_errors = 2;
    p0->guard_resets = 1;
    p0->guard_faults = 3;
    strcpy(p0->guard_name, "HEALTHY");
    strcpy(p0->last_error, "none");
    struct jr_usbdiag407_port *p1 = &data->ports[1];
    p1->available = 0;
    p1->level = JR_USBDIAG407_UNKNOWN;
    p1->route = JR_USBDIAG407_ROUTE_UNKNOWN;
    p1->ready = 0;
    p1->have_cfg = 0;
    p1->cfg = 0;
    p1->slot = 1;
    p1->generation = 0;
    p1->guard_enabled = 0;
    p1->guard_state = -1;
    p1->guard_errors = 0;
    p1->guard_resets = 0;
    p1->guard_faults = 0;
    strcpy(p1->guard_name, "UNAVAILABLE");
    strcpy(p1->last_error, "front unavailable");
    data->checked_ms = 0x11223344u;
    data->have_time = 1;
}

static void test_path_and_init(void)
{
    char path[JR_USBDIAGREPORT407_PATH_MAX];
    assert(jr_usbdiagreport407_path("settings.bak", path, sizeof path) == 1);
    assert(!strcmp(path, "settings.bak.usbdiag"));
    assert(jr_usbdiagreport407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.usbdiag"));
    assert(jr_usbdiagreport407_path(NULL, path, sizeof path) == 0);
    assert(jr_usbdiagreport407_path("", path, sizeof path) == 0);
    assert(jr_usbdiagreport407_path("settings.bak", NULL, 10) == 0);
    char small[12];
    assert(jr_usbdiagreport407_path("abc", small, 11) == 0);
    assert(jr_usbdiagreport407_path("abc", small, 12) == 1);
    assert(!strcmp(small, "abc.usbdiag"));

    reset_fake();
    assert(jr_usbdiagreport407_init(NULL, &ops) == -1);
    assert(jr_usbdiagreport407_init(&report, NULL) == -1);
    struct jr_usbdiagreport407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_usbdiagreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_usbdiagreport407_init(&report, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_usbdiagreport407_init(&report, &bad) == -1);
    assert(jr_usbdiagreport407_result(&report) ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_usbdiagreport407_result(NULL) ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_usbdiagreport407_init(&report, &ops) == 0);
    assert(report.active && jr_usbdiagreport407_result(&report) ==
           JR_USBDIAGREPORT407_OK);
    assert(!strcmp(jr_usbdiagreport407_result_name(JR_USBDIAGREPORT407_OK),
                   "ok"));
    assert(!strcmp(jr_usbdiagreport407_result_name(
                       JR_USBDIAGREPORT407_ERR_INPUT), "invalid-input"));
    assert(!strcmp(jr_usbdiagreport407_result_name(
                       JR_USBDIAGREPORT407_ERR_FILE), "usb-file-error"));
    assert(!strcmp(jr_usbdiagreport407_result_name(99), "unknown"));
}

static void test_export_package(void)
{
    reset_fake();
    assert(jr_usbdiagreport407_init(&report, &ops) == 0);
    struct jr_usbdiagreport407_data data;
    fill_data(&data);
    assert(jr_usbdiagreport407_export(&report, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.usbdiag"));
    assert(f.length == JR_USBDIAGREPORT407_PACKAGE_SIZE);
    assert(f.blob[0] == 'J' && f.blob[1] == 'U' && f.blob[2] == 'D' &&
           f.blob[3] == '1');
    assert(f.blob[4] == JR_USBDIAGREPORT407_VERSION);
    assert(f.blob[5] == JR_USBDIAGSCREEN407_PORTS);
    assert(f.blob[6] == JR_USBDIAGSCREEN407_NAME_MAX);
    assert(f.blob[7] == 1);
    assert(get_u32(f.blob + 8) == 0x11223344u);
    uint32_t expected_crc = 0xffffffffu;
    expected_crc = crc32_bytes(expected_crc, f.blob, 12);
    expected_crc = crc32_bytes(expected_crc,
                               f.blob + JR_USBDIAGREPORT407_HEADER_SIZE,
                               JR_USBDIAGREPORT407_PACKAGE_SIZE -
                               JR_USBDIAGREPORT407_HEADER_SIZE);
    assert(get_u32(f.blob + 12) == (expected_crc ^ 0xffffffffu));
    const uint8_t *body = f.blob + JR_USBDIAGREPORT407_HEADER_SIZE;
    const uint8_t *e0 = body;
    assert(e0[0] == 0 && e0[1] == 1 && e0[2] == JR_USBDIAG407_OK &&
           e0[3] == JR_USBDIAG407_ROUTE_OK && e0[4] == 1 && e0[5] == 1 &&
           e0[6] == 1 && e0[7] == JR_USBGUARD407_HEALTHY);
    assert(get_u16(e0 + 8) == 0x0440);
    assert(get_u32(e0 + 10) == 0x12345678u);
    assert(get_u32(e0 + 14) == 2 && get_u32(e0 + 18) == 1 &&
           get_u32(e0 + 22) == 3);
    assert(!strcmp((const char *)(e0 + 26), "HEALTHY"));
    assert(!strcmp((const char *)(e0 + 26 + JR_USBDIAGSCREEN407_NAME_MAX),
                   "none"));
    const uint8_t *e1 = body + JR_USBDIAGREPORT407_PORT_SIZE;
    assert(e1[0] == 1 && e1[1] == 0 &&
           e1[2] == JR_USBDIAG407_UNKNOWN &&
           e1[3] == JR_USBDIAG407_ROUTE_UNKNOWN && e1[4] == 0 &&
           e1[5] == 0 && e1[6] == 0 &&
           (int8_t)e1[7] == -1);
    assert(get_u16(e1 + 8) == 0 && get_u32(e1 + 10) == 0 &&
           get_u32(e1 + 14) == 0);
    assert(!strcmp((const char *)(e1 + 26), "UNAVAILABLE"));
    assert(!strcmp((const char *)(e1 + 26 + JR_USBDIAGSCREEN407_NAME_MAX),
                   "front unavailable"));
    assert(report.exports == 1 && report.errors == 0 &&
           jr_usbdiagreport407_result(&report) == JR_USBDIAGREPORT407_OK);

    /* Long strings are truncated to the fixed fields. */
    memset(&data, 0, sizeof data);
    data.checked_ms = 0xa5a5a5a5u;
    data.have_time = 0;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        struct jr_usbdiag407_port *p = &data.ports[slot];
        p->slot = slot;
        memset(p->guard_name, 'g', sizeof p->guard_name);
        memset(p->last_error, 'e', sizeof p->last_error);
    }
    assert(jr_usbdiagreport407_export(&report, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_OK);
    assert(f.blob[7] == 0);
    assert(get_u32(f.blob + 8) == 0xa5a5a5a5u);
    body = f.blob + JR_USBDIAGREPORT407_HEADER_SIZE;
    const uint8_t *entry = body + 26;
    assert(entry[JR_USBDIAGSCREEN407_NAME_MAX - 1] == 0);
    for (unsigned i = 0; i < JR_USBDIAGSCREEN407_NAME_MAX - 1; i++)
        assert(entry[i] == 'g');
    const uint8_t *err = body + 26 + JR_USBDIAGSCREEN407_NAME_MAX;
    assert(err[JR_USBDIAGSCREEN407_TEXT_MAX - 1] == 0);
    for (unsigned i = 0; i < JR_USBDIAGSCREEN407_TEXT_MAX - 1; i++)
        assert(err[i] == 'e');
    assert(report.exports == 2 && report.errors == 0);
}

static void test_invalid_and_file_errors(void)
{
    reset_fake();
    assert(jr_usbdiagreport407_init(&report, &ops) == 0);
    struct jr_usbdiagreport407_data data;
    fill_data(&data);
    assert(jr_usbdiagreport407_export(NULL, &data, "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_usbdiagreport407_export(&report, NULL,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_usbdiagreport407_export(&report, &data, NULL) ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_usbdiagreport407_export(&report, &data, "") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    struct jr_usbdiagreport407_data bad = data;
    bad.ports[0].level = 9;
    assert(jr_usbdiagreport407_export(&report, &bad,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    bad = data;
    bad.ports[1].route = 5;
    assert(jr_usbdiagreport407_export(&report, &bad,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    bad = data;
    bad.ports[0].guard_state = -2;
    assert(jr_usbdiagreport407_export(&report, &bad,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    bad = data;
    bad.ports[0].guard_state = JR_USBGUARD407_DETACHED + 1;
    assert(jr_usbdiagreport407_export(&report, &bad,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    bad = data;
    bad.ports[0].slot = 2;
    assert(jr_usbdiagreport407_export(&report, &bad,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
    assert(f.open_calls == 0 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 8 && report.exports == 0 &&
           jr_usbdiagreport407_result(&report) ==
           JR_USBDIAGREPORT407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_usbdiagreport407_export(&report, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_FILE);
    assert(f.open_calls == 1 && f.write_calls == 0 && f.close_calls == 0);
    assert(report.errors == 9 && report.exports == 0 &&
           jr_usbdiagreport407_result(&report) ==
           JR_USBDIAGREPORT407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_usbdiagreport407_export(&report, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 && f.close_calls == 1);
    assert(report.errors == 10 && report.exports == 0 &&
           jr_usbdiagreport407_result(&report) ==
           JR_USBDIAGREPORT407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_usbdiagreport407_export(&report, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_OK);
    assert(report.exports == 1 && report.errors == 10 &&
           jr_usbdiagreport407_result(&report) == JR_USBDIAGREPORT407_OK);
    assert(jr_usbdiagreport407_export(NULL, &data,
                                      "settings.bak.usbdiag") ==
           JR_USBDIAGREPORT407_ERR_INPUT);
}

int main(void)
{
    test_path_and_init();
    test_export_package();
    test_invalid_and_file_errors();
    puts("PASS usbdiagreport407: versioned CRC32 USB diagnostics report "
         "path, package fields, USB file failures and result counters");
    return 0;
}
