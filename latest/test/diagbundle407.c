#include "../usb/diagbundle407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int open_fail, write_fail;
    unsigned open_calls, write_calls, close_calls;
    char path[JR_DIAGBUNDLE407_PATH_MAX];
    uint8_t blob[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE + 8];
    size_t length;
    int wrote;
};

static struct fake f;
static struct jr_diagbundle407 bundle;
static struct jr_diagbundle407_ops ops;
static uint8_t status_payload[8];
static uint8_t selftest_payload[16];
static uint8_t usbdiag_payload[24];
static uint8_t transitions_payload[20];
static uint8_t eventlog_payload[32];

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
    memset(&bundle, 0, sizeof bundle);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.open_write = open_write_cb;
    ops.write = write_cb;
    ops.close_write = close_write_cb;
}

static void reset_payloads(void)
{
    for (size_t i = 0; i < sizeof status_payload; i++)
        status_payload[i] = (uint8_t)('a' + i);
    for (size_t i = 0; i < sizeof selftest_payload; i++)
        selftest_payload[i] = (uint8_t)('A' + i);
    for (size_t i = 0; i < sizeof usbdiag_payload; i++)
        usbdiag_payload[i] = (uint8_t)(i * 3u);
    for (size_t i = 0; i < sizeof transitions_payload; i++)
        transitions_payload[i] = (uint8_t)(0x40u + i);
    for (size_t i = 0; i < sizeof eventlog_payload; i++)
        eventlog_payload[i] = (uint8_t)(0xf0u - i);
}

static void fill_sections(struct jr_diagbundle407_section *sections)
{
    sections[0].type = JR_DIAGBUNDLE407_SECTION_STATUS;
    sections[0].data = status_payload;
    sections[0].length = sizeof status_payload;
    sections[1].type = JR_DIAGBUNDLE407_SECTION_SELFTEST;
    sections[1].data = selftest_payload;
    sections[1].length = sizeof selftest_payload;
    sections[2].type = JR_DIAGBUNDLE407_SECTION_USBDIAG;
    sections[2].data = usbdiag_payload;
    sections[2].length = sizeof usbdiag_payload;
    sections[3].type = JR_DIAGBUNDLE407_SECTION_EVENTLOG;
    sections[3].data = eventlog_payload;
    sections[3].length = sizeof eventlog_payload;
    sections[4].type = JR_DIAGBUNDLE407_SECTION_TRANSITIONS;
    sections[4].data = transitions_payload;
    sections[4].length = sizeof transitions_payload;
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

static size_t expected_length(void)
{
    return JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE +
        sizeof status_payload + sizeof selftest_payload +
        sizeof usbdiag_payload + sizeof transitions_payload +
        sizeof eventlog_payload;
}

static void test_path_and_init(void)
{
    char path[JR_DIAGBUNDLE407_PATH_MAX];
    assert(jr_diagbundle407_path("settings.bak", path, sizeof path) == 1);
    assert(!strcmp(path, "settings.bak.diag"));
    assert(jr_diagbundle407_path("a", path, sizeof path) == 1);
    assert(!strcmp(path, "a.diag"));
    assert(jr_diagbundle407_path(NULL, path, sizeof path) == 0);
    assert(jr_diagbundle407_path("", path, sizeof path) == 0);
    assert(jr_diagbundle407_path("settings.bak", NULL, 10) == 0);
    char small[9];
    assert(jr_diagbundle407_path("abc", small, 8) == 0);
    assert(jr_diagbundle407_path("abc", small, 9) == 1);
    assert(!strcmp(small, "abc.diag"));

    reset_fake();
    assert(jr_diagbundle407_init(NULL, &ops) == -1);
    assert(jr_diagbundle407_init(&bundle, NULL) == -1);
    struct jr_diagbundle407_ops bad = ops;
    bad.open_write = NULL;
    assert(jr_diagbundle407_init(&bundle, &bad) == -1);
    bad = ops;
    bad.write = NULL;
    assert(jr_diagbundle407_init(&bundle, &bad) == -1);
    bad = ops;
    bad.close_write = NULL;
    assert(jr_diagbundle407_init(&bundle, &bad) == -1);
    assert(jr_diagbundle407_result(&bundle) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_result(NULL) == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_init(&bundle, &ops) == 0);
    assert(bundle.active &&
           jr_diagbundle407_result(&bundle) == JR_DIAGBUNDLE407_OK);
    assert(!strcmp(jr_diagbundle407_result_name(JR_DIAGBUNDLE407_OK),
                   "ok"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_INPUT), "invalid-input"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_FILE), "usb-file-error"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_SECTION), "missing-section"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_SIZE), "bundle-size-error"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_MAGIC),
                   "bundle-magic-mismatch"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_VERSION),
                   "bundle-version-mismatch"));
    assert(!strcmp(jr_diagbundle407_result_name(
                       JR_DIAGBUNDLE407_ERR_CHECKSUM),
                   "bundle-checksum-mismatch"));
    assert(!strcmp(jr_diagbundle407_result_name(99), "unknown"));
}

static void test_encode_and_validate(void)
{
    reset_payloads();
    struct jr_diagbundle407_section sections[
        JR_DIAGBUNDLE407_SECTIONS];
    fill_sections(sections);
    uint8_t blob[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE];
    size_t length = 0;
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS,
                                   0x11223344u, 1, blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_OK);
    size_t total = expected_length();
    assert(length == total);
    assert(blob[0] == 'J' && blob[1] == 'D' && blob[2] == 'B' &&
           blob[3] == '1');
    assert(blob[4] == JR_DIAGBUNDLE407_VERSION);
    assert(blob[5] == JR_DIAGBUNDLE407_SECTIONS);
    assert(blob[6] == JR_DIAGBUNDLE407_HEADER_SIZE);
    assert(blob[7] == 1);
    assert(get_u32(blob + 8) == 0x11223344u);
    const uint8_t *expected_data[JR_DIAGBUNDLE407_SECTIONS] = {
        status_payload, selftest_payload, usbdiag_payload,
        transitions_payload, eventlog_payload
    };
    size_t expected_sizes[JR_DIAGBUNDLE407_SECTIONS] = {
        sizeof status_payload, sizeof selftest_payload,
        sizeof usbdiag_payload, sizeof transitions_payload,
        sizeof eventlog_payload
    };
    size_t offset = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
    for (unsigned i = 0; i < JR_DIAGBUNDLE407_SECTIONS; i++) {
        const uint8_t *desc = blob + JR_DIAGBUNDLE407_HEADER_SIZE +
            i * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
        assert(desc[0] == i + 1 && desc[1] == 0 && desc[2] == 0 &&
               desc[3] == 0);
        assert(get_u32(desc + 4) == expected_sizes[i]);
        assert(!memcmp(blob + offset, expected_data[i], expected_sizes[i]));
        offset += expected_sizes[i];
    }
    assert(offset == total);
    uint32_t expected_crc = 0xffffffffu;
    static const uint8_t zeros[4] = {0, 0, 0, 0};
    expected_crc = crc32_bytes(expected_crc, blob, 12);
    expected_crc = crc32_bytes(expected_crc, zeros, sizeof zeros);
    expected_crc = crc32_bytes(expected_crc,
                               blob + JR_DIAGBUNDLE407_HEADER_SIZE,
                               total - JR_DIAGBUNDLE407_HEADER_SIZE);
    assert(get_u32(blob + 12) == (expected_crc ^ 0xffffffffu));
    assert(jr_diagbundle407_validate(blob, length) ==
           JR_DIAGBUNDLE407_OK);

    /* Sections may appear in any order and header have_time is recorded. */
    struct jr_diagbundle407_section reversed[
        JR_DIAGBUNDLE407_SECTIONS];
    for (unsigned i = 0; i < JR_DIAGBUNDLE407_SECTIONS; i++)
        reversed[i] = sections[JR_DIAGBUNDLE407_SECTIONS - 1 - i];
    assert(jr_diagbundle407_encode(reversed, JR_DIAGBUNDLE407_SECTIONS,
                                   0xa5a5a5a5u, 0, blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_OK);
    assert(blob[7] == 0 && get_u32(blob + 8) == 0xa5a5a5a5u);
    assert(jr_diagbundle407_validate(blob, length) ==
           JR_DIAGBUNDLE407_OK);
}

static void test_missing_sections_and_validation_errors(void)
{
    reset_payloads();
    struct jr_diagbundle407_section sections[
        JR_DIAGBUNDLE407_SECTIONS];
    fill_sections(sections);
    uint8_t blob[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE];
    size_t length = 0;

    /* Missing section list entry, duplicate, unknown, empty and null data. */
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS - 1u,
                                   1, 1, blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_SECTION);
    assert(length == 0);
    struct jr_diagbundle407_section bad[JR_DIAGBUNDLE407_SECTIONS];
    memcpy(bad, sections, sizeof bad);
    bad[3].type = JR_DIAGBUNDLE407_SECTION_STATUS;
    assert(jr_diagbundle407_encode(bad, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(bad, sections, sizeof bad);
    bad[1].type = 9;
    assert(jr_diagbundle407_encode(bad, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(bad, sections, sizeof bad);
    bad[2].length = 0;
    assert(jr_diagbundle407_encode(bad, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(bad, sections, sizeof bad);
    bad[0].data = NULL;
    assert(jr_diagbundle407_encode(bad, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_SECTION);
    assert(jr_diagbundle407_encode(NULL, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   NULL) == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   NULL, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, 64,
                                   &length) == JR_DIAGBUNDLE407_ERR_SIZE);
    assert(jr_diagbundle407_encode(sections, JR_DIAGBUNDLE407_SECTIONS, 1, 1,
                                   blob, sizeof blob,
                                   &length) == JR_DIAGBUNDLE407_OK);
    size_t total = length;

    /* Header, descriptor and payload corruption are detected specifically. */
    assert(jr_diagbundle407_validate(NULL, total) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_validate(blob, 32) ==
           JR_DIAGBUNDLE407_ERR_SIZE);
    uint8_t copy[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE];
    memcpy(copy, blob, total);
    copy[0] = 'X';
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_MAGIC);
    memcpy(copy, blob, total);
    copy[4] = 9;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_VERSION);
    memcpy(copy, blob, total);
    copy[6] = 8;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SIZE);
    memcpy(copy, blob, total);
    copy[7] = 2;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SIZE);
    memcpy(copy, blob, total);
    copy[5] = 3;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(copy, blob, total);
    copy[JR_DIAGBUNDLE407_HEADER_SIZE] = 0;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(copy, blob, total);
    copy[JR_DIAGBUNDLE407_HEADER_SIZE +
         JR_DIAGBUNDLE407_SECTION_DESC_SIZE] =
        JR_DIAGBUNDLE407_SECTION_STATUS;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    memcpy(copy, blob, total);
    copy[JR_DIAGBUNDLE407_HEADER_SIZE + 4] = 0;
    copy[JR_DIAGBUNDLE407_HEADER_SIZE + 5] = 0;
    copy[JR_DIAGBUNDLE407_HEADER_SIZE + 6] = 0;
    copy[JR_DIAGBUNDLE407_HEADER_SIZE + 7] = 0;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    assert(jr_diagbundle407_validate(blob, total - 1) ==
           JR_DIAGBUNDLE407_ERR_SIZE);
    memcpy(copy, blob, total);
    copy[total - 1] ^= 0x55;
    assert(jr_diagbundle407_validate(copy, total) ==
           JR_DIAGBUNDLE407_ERR_CHECKSUM);
}

static void test_export_and_file_errors(void)
{
    reset_fake();
    assert(jr_diagbundle407_init(&bundle, &ops) == 0);
    reset_payloads();
    struct jr_diagbundle407_section sections[
        JR_DIAGBUNDLE407_SECTIONS];
    fill_sections(sections);
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0x55667788u, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_OK);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1 && f.wrote);
    assert(!strcmp(f.path, "settings.bak.diag"));
    assert(f.length == expected_length());
    assert(f.blob[0] == 'J' && f.blob[1] == 'D' && f.blob[2] == 'B' &&
           f.blob[3] == '1');
    assert(jr_diagbundle407_validate(f.blob, f.length) ==
           JR_DIAGBUNDLE407_OK);
    assert(bundle.exports == 1 && bundle.errors == 0 &&
           jr_diagbundle407_result(&bundle) == JR_DIAGBUNDLE407_OK);

    /* Missing section is rejected before opening the USB file. */
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS - 1u,
                                   0x55667788u, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    assert(f.open_calls == 1 && f.write_calls == 1 &&
           f.close_calls == 1);
    assert(bundle.exports == 1 && bundle.errors == 1 &&
           jr_diagbundle407_result(&bundle) ==
           JR_DIAGBUNDLE407_ERR_SECTION);

    /* Invalid arguments. */
    assert(jr_diagbundle407_export(NULL, sections, JR_DIAGBUNDLE407_SECTIONS,
                                   0, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_export(&bundle, NULL, JR_DIAGBUNDLE407_SECTIONS,
                                   0, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0, 1,
                                   NULL) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0, 1, "") ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(f.open_calls == 1 && bundle.errors == 4 &&
           jr_diagbundle407_result(&bundle) ==
           JR_DIAGBUNDLE407_ERR_INPUT);

    f.open_fail = 1;
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_ERR_FILE);
    assert(f.open_calls == 2 && f.write_calls == 1 &&
           f.close_calls == 1);
    assert(bundle.errors == 5 && bundle.exports == 1 &&
           jr_diagbundle407_result(&bundle) ==
           JR_DIAGBUNDLE407_ERR_FILE);
    f.open_fail = 0;

    f.write_fail = 1;
    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_ERR_FILE);
    assert(f.open_calls == 3 && f.write_calls == 2 &&
           f.close_calls == 2);
    assert(bundle.errors == 6 && bundle.exports == 1 &&
           jr_diagbundle407_result(&bundle) ==
           JR_DIAGBUNDLE407_ERR_FILE);
    f.write_fail = 0;

    assert(jr_diagbundle407_export(&bundle, sections,
                                   JR_DIAGBUNDLE407_SECTIONS, 0, 1,
                                   "settings.bak.diag") ==
           JR_DIAGBUNDLE407_OK);
    assert(bundle.exports == 2 && bundle.errors == 6 &&
           jr_diagbundle407_result(&bundle) == JR_DIAGBUNDLE407_OK);
}

int main(void)
{
    test_path_and_init();
    test_encode_and_validate();
    test_missing_sections_and_validation_errors();
    test_export_and_file_errors();
    puts("PASS diagbundle407: versioned CRC32 complete diagnostic bundle "
         "path, section table, validation and USB file failures");
    return 0;
}
