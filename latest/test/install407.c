#include "../usb/install407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum {
    ERASE_SIZE = 128,
    WRITE_SIZE = 64
};

struct fake {
    uint8_t flash[16384];
    uint8_t package[2048];
    size_t package_len;
    int package_read_fail;
    int flash_read_fail;
    int flash_erase_fail;
    int flash_write_fail_remaining;
    int fail_write_offset, fail_write_offset_remaining;
    int corrupt_write_remaining;
    int fail_erase_at, fail_write_at, torn_write_at;
    int entropy_fail;
    unsigned reads, writes, erases, erase_calls, write_calls;
};

static uint32_t entropy_serial;

static int fake_entropy(void *ctx, uint8_t *out, size_t len)
{
    struct fake *f = ctx;
    assert(ctx == &fake && out && len);
    if (f->entropy_fail) return 0;
    entropy_serial++;
    uint32_t x = entropy_serial * 2654435761u + 0x9e3779b9u;
    for (size_t i = 0; i < len; i++) {
        out[i] = (uint8_t)(x >> ((i & 3u) * 8u));
        x = x * 1664525u + 1013904223u;
    }
    if (len) out[0] |= 1u;
    return 1;
}

static uint32_t crc32_calc(const uint8_t *p, size_t n)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned b = 0; b < 8; b++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    return crc ^ 0xffffffffu;
}

static void put_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static int pkg_read(void *ctx, uint32_t offset, uint8_t *buf, size_t len)
{
    struct fake *f = ctx;
    if (f->package_read_fail || !buf ||
        (size_t)offset + len > f->package_len) return 0;
    memcpy(buf, f->package + offset, len);
    return 1;
}

static int flash_read(void *ctx, uint32_t offset, uint8_t *buf, size_t len)
{
    struct fake *f = ctx;
    f->reads++;
    if (f->flash_read_fail || !buf ||
        (size_t)offset + len > sizeof f->flash) return 0;
    memcpy(buf, f->flash + offset, len);
    return 1;
}

static int flash_erase(void *ctx, uint32_t offset, size_t len)
{
    struct fake *f = ctx;
    f->erases++;
    f->erase_calls++;
    if (f->flash_erase_fail ||
        (f->fail_erase_at && f->erase_calls == (unsigned)f->fail_erase_at))
        return 0;
    if (offset % ERASE_SIZE || len != ERASE_SIZE ||
        (size_t)offset + len > sizeof f->flash) return 0;
    memset(f->flash + offset, 0xff, len);
    return 1;
}

static int flash_write(void *ctx, uint32_t offset, const uint8_t *buf,
                       size_t len)
{
    struct fake *f = ctx;
    f->writes++;
    f->write_calls++;
    if (!buf || offset % WRITE_SIZE || len != WRITE_SIZE ||
        (size_t)offset + len > sizeof f->flash) return 0;
    if (f->flash_write_fail_remaining > 0) {
        f->flash_write_fail_remaining--;
        return 0;
    }
    if (f->fail_write_offset_remaining > 0 &&
        offset == (uint32_t)f->fail_write_offset) {
        f->fail_write_offset_remaining--;
        return 0;
    }
    if (f->fail_write_at &&
        f->write_calls == (unsigned)f->fail_write_at) return 0;
    if (f->torn_write_at &&
        f->write_calls == (unsigned)f->torn_write_at) {
        memset(f->flash + offset, 0, len / 2);
        return 0;
    }
    memcpy(f->flash + offset, buf, len);
    if (f->corrupt_write_remaining > 0 && len) {
        f->corrupt_write_remaining--;
        f->flash[offset] ^= 0x01u;
    }
    return 1;
}

static struct fake fake;
static struct jr_install407 dev;

enum {
    SLOT_OFF = 0x1000, SLOT_SIZE = 512,
    REC_OFF = 0x1800, REC_SIZE = ERASE_SIZE * 2,
    CPU0_OFF = 0x000, CPU0_SIZE = 256,
    GCD_OFF = 0x200, GCD_SIZE = 512,
    JARM_SIZE = 300
};

static uint8_t jarm_bytes[JARM_SIZE];
static uint8_t cpu0_bytes[CPU0_SIZE];
static uint8_t gcd_bytes[GCD_SIZE];

static void reset_fake(void)
{
    memset(&fake, 0, sizeof fake);
    fake.fail_write_offset = -1;
    memset(fake.flash, 0xff, sizeof fake.flash);
    for (size_t i = 0; i < sizeof jarm_bytes; i++)
        jarm_bytes[i] = (uint8_t)(i * 7u + 3u);
    for (size_t i = 0; i < sizeof cpu0_bytes; i++)
        cpu0_bytes[i] = (uint8_t)(i * 3u + 1u);
    for (size_t i = 0; i < sizeof gcd_bytes; i++)
        gcd_bytes[i] = (uint8_t)(i * 5u + 7u);
    memcpy(fake.flash + CPU0_OFF, cpu0_bytes, sizeof cpu0_bytes);
    memcpy(fake.flash + GCD_OFF, gcd_bytes, sizeof gcd_bytes);
    for (size_t i = 0; i < SLOT_SIZE; i++)
        fake.flash[SLOT_OFF + i] = 0x55;
}

static size_t make_package(uint32_t garmin, uint32_t radio,
                           uint32_t load, uint32_t entry)
{
    size_t jarm_off = JR_INSTALL407_HEADER_SIZE;
    size_t cpu0_off = (jarm_off + sizeof jarm_bytes + 3u) & ~(size_t)3u;
    size_t gcd_off = (cpu0_off + sizeof cpu0_bytes + 3u) & ~(size_t)3u;
    size_t total = gcd_off + sizeof gcd_bytes;
    assert(total <= sizeof fake.package);
    memset(fake.package, 0, total);
    uint8_t *h = fake.package;
    put_le32(h + 0, JR_INSTALL407_MAGIC);
    put_le16(h + 4, 1);
    put_le16(h + 6, JR_INSTALL407_HEADER_SIZE);
    put_le32(h + 8, 1420);
    put_le32(h + 12, garmin);
    put_le32(h + 16, radio);
    put_le32(h + 20, 7);
    put_le32(h + 24, load);
    put_le32(h + 28, entry);
    put_le32(h + 32, sizeof jarm_bytes);
    put_le32(h + 36, crc32_calc(jarm_bytes, sizeof jarm_bytes));
    put_le32(h + 40, (uint32_t)jarm_off);
    put_le32(h + 44, sizeof cpu0_bytes);
    put_le32(h + 48, crc32_calc(cpu0_bytes, sizeof cpu0_bytes));
    put_le32(h + 52, (uint32_t)cpu0_off);
    put_le32(h + 56, sizeof gcd_bytes);
    put_le32(h + 60, crc32_calc(gcd_bytes, sizeof gcd_bytes));
    put_le32(h + 64, (uint32_t)gcd_off);
    put_le32(h + 68, (uint32_t)total);
    put_le32(h + 72, 0);
    uint32_t hcrc = crc32_calc(h, JR_INSTALL407_HEADER_SIZE);
    put_le32(h + 72, hcrc);
    memcpy(fake.package + jarm_off, jarm_bytes, sizeof jarm_bytes);
    memcpy(fake.package + cpu0_off, cpu0_bytes, sizeof cpu0_bytes);
    memcpy(fake.package + gcd_off, gcd_bytes, sizeof gcd_bytes);
    fake.package_len = total;
    return total;
}

static void fill_ops_layout(struct jr_install407_ops *ops,
                            struct jr_install407_layout *layout)
{
    memset(ops, 0, sizeof *ops);
    ops->ctx = &fake;
    ops->package_read = pkg_read;
    ops->flash_read = flash_read;
    ops->flash_erase = flash_erase;
    ops->flash_write = flash_write;
    ops->entropy = fake_entropy;
    memset(layout, 0, sizeof *layout);
    layout->jarmin_slot_offset = SLOT_OFF;
    layout->jarmin_slot_size = SLOT_SIZE;
    layout->boot_record_offset = REC_OFF;
    layout->boot_record_size = REC_SIZE;
    layout->stock_cpu0_offset = CPU0_OFF;
    layout->stock_cpu0_size = CPU0_SIZE;
    layout->stock_gcd_offset = GCD_OFF;
    layout->stock_gcd_size = GCD_SIZE;
    layout->erase_size = ERASE_SIZE;
    layout->write_size = WRITE_SIZE;
}

static void init_407(void)
{
    static struct jr_install407_ops ops;
    static struct jr_install407_layout layout;
    fill_ops_layout(&ops, &layout);
    struct jr_install407_device device = {1420, 407, 500007};
    assert(jr_install407_init(&dev, &ops, &layout, &device) == 0);
    make_package(407, 500007, 0x80100000u, 0x80100010u);
}

static void restart_dev(void)
{
    static struct jr_install407_ops ops;
    static struct jr_install407_layout layout;
    fill_ops_layout(&ops, &layout);
    struct jr_install407_device device = {1420, 407, 500007};
    memset(&dev, 0, sizeof dev);
    assert(jr_install407_init(&dev, &ops, &layout, &device) == 0);
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
}

static void install_trial(void)
{
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    assert(jr_install407_install(&dev) == 0);
}

static void init_407_without_package(void)
{
    static struct jr_install407_ops ops;
    static struct jr_install407_layout layout;
    fill_ops_layout(&ops, &layout);
    struct jr_install407_device device = {1420, 407, 500007};
    memset(&dev, 0, sizeof dev);
    assert(jr_install407_init(&dev, &ops, &layout, &device) == 0);
}

static void erase_records(void)
{
    memset(fake.flash + REC_OFF, 0xff, REC_SIZE);
}

static void write_fake_record(unsigned copy, uint32_t sequence, uint32_t state,
                              uint32_t attempts,
                              const uint8_t installation_id[16],
                              const uint8_t trial_id[16])
{
    uint8_t raw[JR_INSTALL407_RECORD_SIZE];
    memset(raw, 0, sizeof raw);
    put_le32(raw, 0x324D524Au);
    put_le16(raw + 4, JR_INSTALL407_RECORD_VERSION);
    put_le16(raw + 6, JR_INSTALL407_RECORD_SIZE);
    put_le32(raw + 8, (state == JR_INSTALL407_STATE_STOCK ||
                       state == JR_INSTALL407_STATE_RESCUE) ?
        JR_INSTALL407_SLOT_STOCK : JR_INSTALL407_SLOT_JARMIN);
    put_le32(raw + 12, state);
    put_le32(raw + 16, attempts);
    put_le32(raw + 20, JR_INSTALL407_BOOT_LIMIT);
    put_le32(raw + 24, crc32_calc(jarm_bytes, sizeof jarm_bytes));
    put_le32(raw + 28, JARM_SIZE);
    put_le32(raw + 32, 407);
    put_le32(raw + 36, 500007);
    put_le32(raw + 40, 0);
    put_le32(raw + 44, 0x80100000u);
    put_le32(raw + 48, 0x80100010u);
    put_le32(raw + 52, crc32_calc(cpu0_bytes, sizeof cpu0_bytes));
    put_le32(raw + 56, CPU0_SIZE);
    put_le32(raw + 60, crc32_calc(gcd_bytes, sizeof gcd_bytes));
    put_le32(raw + 64, GCD_SIZE);
    put_le32(raw + 68, sequence);
    memcpy(raw + 72, installation_id, 16);
    memcpy(raw + 88, trial_id, 16);
    uint32_t crc = crc32_calc(raw, JR_INSTALL407_RECORD_SIZE);
    put_le32(raw + 108, crc);
    memcpy(fake.flash + REC_OFF + copy * ERASE_SIZE, raw, sizeof raw);
}

static void make_runtime_evidence(struct jr_install407_runtime_evidence *ev)
{
    memset(ev, 0, sizeof *ev);
    memcpy(ev->installation_id, dev.record.installation_id,
           JR_INSTALL407_ID_BYTES);
    memcpy(ev->trial_id, dev.record.trial_id, JR_INSTALL407_ID_BYTES);
    ev->record_sequence = dev.record.sequence;
    ev->boot_attempts = dev.record.boot_attempts;
    ev->jarmin_crc32 = dev.record.jarmin_crc32;
    ev->jarmin_size = dev.record.jarmin_size;
    ev->jarmin_load_address = dev.record.jarmin_load_address;
    ev->jarmin_entry = dev.record.jarmin_entry;
    ev->header_crc32 = dev.record.package_crc32;
    ev->initialized = 1;
    ev->health_result = 0;
}

static int confirm_current_trial(void)
{
    struct jr_install407_runtime_evidence ev;
    make_runtime_evidence(&ev);
    return jr_install407_confirm_runtime(&dev, &ev);
}

static int report_and_confirm_current_trial(void)
{
    struct jr_install407_runtime_evidence ev;
    make_runtime_evidence(&ev);
    int rc = jr_install407_report_runtime(&dev, &ev);
    if (rc != JR_INSTALL407_OK) return rc;
    return jr_install407_confirm(&dev);
}

static void test_init_and_package_validation(void)
{
    reset_fake();
    struct jr_install407_ops ops;
    struct jr_install407_layout layout;
    fill_ops_layout(&ops, &layout);
    struct jr_install407_device device = {1420, 407, 500007};
    assert(jr_install407_init(NULL, &ops, &layout, &device) < 0);
    assert(jr_install407_init(&dev, NULL, &layout, &device) < 0);
    assert(jr_install407_init(&dev, &ops, NULL, &device) < 0);
    assert(jr_install407_init(&dev, &ops, &layout, NULL) < 0);
    struct jr_install407_layout bad = layout;
    bad.boot_record_size = ERASE_SIZE;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.erase_size = 0;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.write_size = 0;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.write_size = 96;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.write_size = 512;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.erase_size = 64;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.stock_cpu0_offset = 4;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.stock_cpu0_size = CPU0_SIZE + 4;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.jarmin_slot_offset = CPU0_OFF;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    bad = layout;
    bad.stock_gcd_offset = 0xffffff00u;
    assert(jr_install407_init(&dev, &ops, &bad, &device) ==
           JR_INSTALL407_ERR_LAYOUT);
    struct jr_install407_device wrong = {1420, 511, 500101};
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);
    wrong.hwid = 1234;
    wrong.garmin_version = 407;
    wrong.radio_release = 500007;
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);
    wrong.hwid = 1420;
    wrong.garmin_version = 0;
    wrong.radio_release = 500007;
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);
    wrong.hwid = 0;
    wrong.garmin_version = 407;
    wrong.radio_release = 500007;
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);

    init_407();
    assert(jr_install407_load_package(&dev, 100) ==
           JR_INSTALL407_ERR_PACKAGE);
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_PACKAGE);
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    assert(dev.package_loaded);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Production target policy rejects the historical 50.01.01/511 pair. */
    struct jr_install407_device d511 = {1420, 511, 500101};
    assert(jr_install407_init(&dev, &ops, &layout, &d511) ==
           JR_INSTALL407_ERR_VERSION);
    init_407();
    make_package(511, 500101, 0x80100000u, 0x80100010u);
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) ==
           JR_INSTALL407_ERR_VERSION);

    /* Corrupt header CRC. */
    init_407();
    fake.package[10] ^= 1;
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) ==
           JR_INSTALL407_ERR_PACKAGE);

    /* Corrupt payload CRC. */
    init_407();
    fake.package[JR_INSTALL407_HEADER_SIZE] ^= 1;
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) ==
           JR_INSTALL407_ERR_CHECKSUM);

    /* Package read failure and stale package_loaded clearing. */
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.package_read_fail = 1;
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) ==
           JR_INSTALL407_ERR_IO);
    assert(!dev.package_loaded);
    fake.package_read_fail = 0;

    /* Stock region mismatch blocks installation before any write. */
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.flash[CPU0_OFF] ^= 1;
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    unsigned writes = fake.writes, erases = fake.erases;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_CHECKSUM);
    assert(fake.writes == writes && fake.erases == erases);
    fake.flash[CPU0_OFF] ^= 1;

    /* A physical region larger than the package blob is valid; a blob that
     * exceeds its region is a layout mismatch. */
    reset_fake();
    fill_ops_layout(&ops, &layout);
    layout.stock_cpu0_size = CPU0_SIZE + ERASE_SIZE;
    struct jr_install407_device d407 = {1420, 407, 500007};
    assert(jr_install407_init(&dev, &ops, &layout, &d407) == 0);
    make_package(407, 500007, 0x80100000u, 0x80100010u);
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    reset_fake();
    fill_ops_layout(&ops, &layout);
    layout.stock_cpu0_size = CPU0_SIZE - ERASE_SIZE;
    assert(jr_install407_init(&dev, &ops, &layout, &d407) == 0);
    make_package(407, 500007, 0x80100000u, 0x80100010u);
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) ==
           JR_INSTALL407_ERR_LAYOUT);
}

static void test_install_confirm_trial(void)
{
    install_trial();
    uint32_t slot = 99;

    /* Observation A: confirmation needs an actual trial selection. */
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    assert(dev.record.boot_attempts == 0);
    assert(jr_install407_confirm_evidence(
        &dev, dev.header.jarmin_crc32, dev.header.header_crc32) ==
        JR_INSTALL407_ERR_STATE);

    uint8_t cpu_before[CPU0_SIZE], gcd_before[GCD_SIZE];
    memcpy(cpu_before, fake.flash + CPU0_OFF, sizeof cpu_before);
    memcpy(gcd_before, fake.flash + GCD_OFF, sizeof gcd_before);
    assert(!memcmp(fake.flash + SLOT_OFF, jarm_bytes, sizeof jarm_bytes));
    assert(!memcmp(fake.flash + CPU0_OFF, cpu_before, sizeof cpu_before));
    assert(!memcmp(fake.flash + GCD_OFF, gcd_before, sizeof gcd_before));

    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);

    /* P0-F: confirmation without genuine runtime health evidence must reject
     * even after boot_select has executed. */
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    struct jr_install407_runtime_evidence ev;
    make_runtime_evidence(&ev);
    assert(jr_install407_report_runtime(&dev, &ev) == 0);
    assert(jr_install407_confirm_evidence(
        &dev, dev.header.jarmin_crc32 ^ 1u,
        dev.header.header_crc32) == JR_INSTALL407_ERR_VERIFY);
    assert(jr_install407_confirm_evidence(
        &dev, dev.header.jarmin_crc32,
        dev.header.header_crc32 ^ 1u) == JR_INSTALL407_ERR_VERIFY);
    assert(jr_install407_confirm_evidence(
        &dev, dev.header.jarmin_crc32, dev.header.header_crc32) == 0);
    slot = 99;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(report_and_confirm_current_trial() == 0);

    /* Confirmation is tied to the loaded build. */
    struct jr_install407_record rec = dev.record;
    dev.header.header_crc32 ^= 1u;
    assert(jr_install407_confirm_evidence(
        &dev, rec.jarmin_crc32, rec.package_crc32) ==
        JR_INSTALL407_ERR_VERIFY);
    dev.header.header_crc32 ^= 1u;

    /* Trial attempt cap falls back to stock automatically. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    assert(jr_install407_install(&dev) == 0);
    for (unsigned i = 0; i < JR_INSTALL407_BOOT_LIMIT; i++) {
        assert(jr_install407_boot_select(&dev, &slot) == 0 &&
               slot == JR_INSTALL407_SLOT_JARMIN);
    }
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Corrupt Jarmin slot and corrupt boot record fall back safely. */
    install_trial();
    fake.flash[SLOT_OFF + 10] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    assert(jr_install407_install(&dev) == 0);
    fake.flash[REC_OFF + 5] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Observation B: a failed fallback commit surfaces the error, keeps a
     * safe temporary selection, and does not cache stock as the stored
     * record; a restart re-reads the unchanged trial record. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    uint8_t record_before[REC_SIZE];
    memcpy(record_before, fake.flash + REC_OFF, sizeof record_before);
    fake.flash[SLOT_OFF] ^= 1;
    fake.flash_erase_fail = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_IO);
    assert(slot == JR_INSTALL407_SLOT_STOCK);
    assert(!memcmp(fake.flash + REC_OFF, record_before,
                   sizeof record_before));
    assert(dev.record_loaded && dev.record.active_slot ==
           JR_INSTALL407_SLOT_JARMIN);
    fake.flash_erase_fail = 0;
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Install failure on Jarmin write leaves the existing record intact. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    assert(jr_install407_install(&dev) == 0);
    memcpy(record_before, fake.flash + REC_OFF, sizeof record_before);
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_IO);
    assert(!memcmp(fake.flash + REC_OFF, record_before, sizeof record_before));
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Write-back corruption is detected by readback CRC verification. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.corrupt_write_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_VERIFY);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Record write failure leaves the previous redundant copy intact. */
    install_trial();
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(report_and_confirm_current_trial() == 0);
    assert(jr_install407_install(&dev) == 0); /* trial again */
    fake.fail_write_offset = REC_OFF;
    fake.fail_write_offset_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_IO);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);

    /* Upgrade with a different payload and a failed new record: the old
     * record points at the previous payload CRC and must fall back to stock
     * instead of reporting stale Jarmin. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(confirm_current_trial() == 0);
    jarm_bytes[0] ^= 0x5a;
    make_package(407, 500007, 0x80100000u, 0x80100010u);
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.fail_write_offset = REC_OFF + ERASE_SIZE;
    fake.fail_write_offset_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_IO);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Redundant copies survive one torn/corrupt copy; read failure is
     * surfaced with a safe temporary selection. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(report_and_confirm_current_trial() == 0);
    fake.flash[REC_OFF + 10] ^= 1;
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    fake.flash_read_fail = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_IO);
    assert(slot == JR_INSTALL407_SLOT_RESCUE && !dev.record_loaded);
    fake.flash_read_fail = 0;

    /* Failed trial-record write surfaces the persistence error but safely
     * boots stock for this attempt; the stored trial record remains. */
    install_trial();
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_IO &&
           slot == JR_INSTALL407_SLOT_STOCK);
    fake.flash_write_fail_remaining = 0;
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
}

static void test_recover_stock(void)
{
    uint32_t slot = 99;
    install_trial();
    assert(jr_install407_recover_stock(&dev, 0) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Observation C: unverified stock is not reported bootable. Selection
     * persists a rescue state and never reports stock success. */
    install_trial();
    fake.flash[CPU0_OFF + 3] ^= 1;
    fake.flash[GCD_OFF + 7] ^= 1;
    assert(jr_install407_recover_stock(&dev, 0) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(dev.record_loaded &&
           dev.record.state == JR_INSTALL407_STATE_RESCUE);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(!memcmp(fake.flash + CPU0_OFF, cpu0_bytes, sizeof cpu0_bytes));
    assert(!memcmp(fake.flash + GCD_OFF, gcd_bytes, sizeof gcd_bytes));
    assert(jr_install407_validate_stock(&dev) == 0);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Observation D: failed GCD restore leaves a persisted rescue state, not
     * a bootable stock selection; a fresh restart sees rescue and retry
     * completes recovery. */
    install_trial();
    fake.fail_write_offset = GCD_OFF;
    fake.fail_write_offset_remaining = 1;
    assert(jr_install407_recover_stock(&dev, 1) ==
           JR_INSTALL407_ERR_IO);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Recovery image write failure leaves rescue selected; retry succeeds. */
    install_trial();
    fake.fail_write_offset = CPU0_OFF;
    fake.fail_write_offset_remaining = 1;
    assert(jr_install407_recover_stock(&dev, 1) ==
           JR_INSTALL407_ERR_IO);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* A failed rescue-record write leaves the intact trial record in place. */
    install_trial();
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_recover_stock(&dev, 1) ==
           JR_INSTALL407_ERR_RECOVERY);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Confirm is rejected when the Jarmin slot no longer matches. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    fake.flash[SLOT_OFF] ^= 1;
    assert(confirm_current_trial() == JR_INSTALL407_ERR_VERIFY);
}

static void test_invalid_and_missing_records(void)
{
    uint32_t slot = 99;

    /* P0-E reproduction: invalid records plus corrupted stock must not report
     * unverified stock as a successful selection; rescue is persisted. */
    install_trial();
    fake.flash[CPU0_OFF + 3] ^= 1;
    fake.flash[SLOT_OFF] ^= 1;
    erase_records();
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(dev.record_loaded &&
           dev.record.state == JR_INSTALL407_STATE_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Missing (erased) records: stock is selected only after it validates
     * against the loaded package header. */
    install_trial();
    erase_records();
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Both records present but invalid (bad magic/CRC). */
    install_trial();
    memset(fake.flash + REC_OFF, 0x00, REC_SIZE);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Both redundant copies corrupted (valid record with bad CRC in each)
     * plus corrupted stock still selects and persists rescue. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    fake.flash[REC_OFF + 10] ^= 1;
    fake.flash[REC_OFF + ERASE_SIZE + 10] ^= 1;
    fake.flash[GCD_OFF] ^= 1;
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(dev.record_loaded &&
           dev.record.state == JR_INSTALL407_STATE_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);

    /* Missing records with corrupted stock persist rescue, never stock. */
    install_trial();
    fake.flash[GCD_OFF + 7] ^= 1;
    erase_records();
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(dev.record_loaded &&
           dev.record.state == JR_INSTALL407_STATE_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);

    /* Without a loaded package there is no trusted stock digest: missing
     * records cannot select stock even when the bytes happen to be healthy. */
    reset_fake();
    init_407_without_package();
    erase_records();
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(slot == JR_INSTALL407_SLOT_RESCUE && !dev.record_loaded);
    fake.flash[CPU0_OFF] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(slot == JR_INSTALL407_SLOT_RESCUE && !dev.record_loaded);

    /* Read failure makes both record and stock validation impossible. */
    install_trial();
    fake.flash_read_fail = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_IO);
    assert(slot == JR_INSTALL407_SLOT_RESCUE && !dev.record_loaded);
    fake.flash_read_fail = 0;

    /* A valid stock record whose stock later corrupts persists rescue. */
    install_trial();
    assert(jr_install407_recover_stock(&dev, 0) == 0);
    fake.flash[CPU0_OFF] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_RESCUE);
    assert(dev.record_loaded &&
           dev.record.state == JR_INSTALL407_STATE_RESCUE);
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
}

static void test_runtime_confirmation(void)
{
    uint32_t slot = 99;
    struct jr_install407_runtime_evidence ev, bad, stale;
    struct jr_install407_runtime_evidence confirmed_evidence;

    /* Premature runtime report/confirmation before any trial selection. */
    install_trial();
    make_runtime_evidence(&ev);
    assert(ev.boot_attempts == 0 && ev.initialized == 1);
    assert(jr_install407_report_runtime(&dev, &ev) ==
           JR_INSTALL407_ERR_STATE);
    assert(jr_install407_confirm_runtime(&dev, &ev) ==
           JR_INSTALL407_ERR_STATE);
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    assert(jr_install407_confirm_evidence(
        &dev, ev.jarmin_crc32, ev.header_crc32) ==
        JR_INSTALL407_ERR_STATE);

    /* P0-F reproduction: boot_select alone is not runtime evidence. */
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.state == JR_INSTALL407_STATE_TRIAL &&
           dev.record.boot_attempts == 1);
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    assert(jr_install407_confirm_evidence(
        &dev, dev.record.jarmin_crc32, dev.record.package_crc32) ==
        JR_INSTALL407_ERR_STATE);

    /* Failed initialization or health rejects confirmation. */
    make_runtime_evidence(&ev);
    assert(ev.record_sequence == dev.record.sequence &&
           ev.boot_attempts == dev.record.boot_attempts);
    bad = ev;
    bad.initialized = 0;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_STATE);
    bad = ev;
    bad.health_result = -1;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_STATE);
    assert(jr_install407_report_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_STATE);
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_STATE);
    assert(dev.record.state == JR_INSTALL407_STATE_TRIAL);

    /* Evidence bound to another select/attempt or another build is stale. */
    stale = ev;
    stale.record_sequence ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &stale) ==
           JR_INSTALL407_ERR_STATE);
    stale = ev;
    stale.boot_attempts = 0;
    assert(jr_install407_confirm_runtime(&dev, &stale) ==
           JR_INSTALL407_ERR_STATE);
    bad = ev;
    bad.jarmin_crc32 ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_VERIFY);
    bad = ev;
    bad.jarmin_size ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_VERIFY);
    bad = ev;
    bad.jarmin_load_address ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_VERIFY);
    bad = ev;
    bad.jarmin_entry ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_VERIFY);
    bad = ev;
    bad.header_crc32 ^= 1u;
    assert(jr_install407_confirm_runtime(&dev, &bad) ==
           JR_INSTALL407_ERR_VERIFY);
    assert(dev.record.state == JR_INSTALL407_STATE_TRIAL);

    /* A second boot_select advances the trial; previous evidence is stale. */
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.boot_attempts == 2);
    assert(jr_install407_confirm_runtime(&dev, &ev) ==
           JR_INSTALL407_ERR_STATE);
    make_runtime_evidence(&ev);
    assert(ev.boot_attempts == 2 &&
           ev.record_sequence == dev.record.sequence);

    /* Genuine runtime health report is required by the confirm wrapper. */
    assert(jr_install407_report_runtime(&dev, &ev) == 0);
    assert(jr_install407_confirm(&dev) == 0);
    assert(dev.record.state == JR_INSTALL407_STATE_CONFIRMED);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.state == JR_INSTALL407_STATE_CONFIRMED);

    /* Stale evidence from the previous trial is rejected after reinstall. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    make_runtime_evidence(&ev);
    confirmed_evidence = ev;
    assert(jr_install407_confirm_runtime(&dev, &ev) == 0);
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(jr_install407_confirm_runtime(&dev, &confirmed_evidence) ==
           JR_INSTALL407_ERR_STATE);

    /* Corrupt running slot is rejected even with matching metadata. */
    make_runtime_evidence(&ev);
    fake.flash[SLOT_OFF] ^= 1;
    assert(jr_install407_confirm_runtime(&dev, &ev) ==
           JR_INSTALL407_ERR_VERIFY);
    fake.flash[SLOT_OFF] ^= 1;
    assert(jr_install407_confirm_runtime(&dev, &ev) == 0);
    assert(dev.record.state == JR_INSTALL407_STATE_CONFIRMED);
}

static void test_installation_and_trial_binding(void)
{
    uint32_t slot = 99;
    struct jr_install407_runtime_evidence old, fresh, previous_trial;

    /* P0-G reproduction: erasing both records and reinstalling identical
     * firmware restarts sequence/attempt numbers; identifiers must still
     * reject the previous installation's runtime evidence. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    make_runtime_evidence(&old);
    assert(dev.record.sequence == 2 && dev.record.boot_attempts == 1);
    uint8_t old_install[16], old_trial[16];
    memcpy(old_install, dev.record.installation_id, sizeof old_install);
    memcpy(old_trial, dev.record.trial_id, sizeof old_trial);
    erase_records();
    restart_dev();
    assert(jr_install407_install(&dev) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.sequence == old.record_sequence &&
           dev.record.boot_attempts == old.boot_attempts);
    assert(memcmp(dev.record.installation_id, old_install, 16) != 0);
    assert(memcmp(dev.record.trial_id, old_trial, 16) != 0);
    assert(jr_install407_confirm_runtime(&dev, &old) ==
           JR_INSTALL407_ERR_STATE);
    assert(dev.record.state == JR_INSTALL407_STATE_TRIAL);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) == 0);
    assert(dev.record.state == JR_INSTALL407_STATE_CONFIRMED);

    /* Evidence from an earlier trial attempt has a different trial id. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    make_runtime_evidence(&previous_trial);
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    assert(memcmp(dev.record.installation_id,
                  previous_trial.installation_id, 16) == 0);
    assert(memcmp(dev.record.trial_id, previous_trial.trial_id, 16) != 0);
    assert(jr_install407_confirm_runtime(&dev, &previous_trial) ==
           JR_INSTALL407_ERR_STATE);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) == 0);

    /* Cold restart creates a fresh trial id; evidence from before restart
     * must not confirm the new boot. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    make_runtime_evidence(&old);
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_confirm_runtime(&dev, &old) ==
           JR_INSTALL407_ERR_STATE);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) == 0);

    /* Interrupted metadata write (torn record write) leaves the previous
     * record valid; the next trial gets a new identifier and old evidence
     * is rejected. */
    install_trial();
    assert(jr_install407_boot_select(&dev, &slot) == 0);
    make_runtime_evidence(&old);
    fake.write_calls = 0;
    fake.torn_write_at = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_IO);
    assert(slot == JR_INSTALL407_SLOT_STOCK);
    fake.torn_write_at = 0;
    restart_dev();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(memcmp(dev.record.trial_id, old.trial_id, 16) != 0);
    assert(jr_install407_confirm_runtime(&dev, &old) ==
           JR_INSTALL407_ERR_STATE);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) == 0);

    /* Unavailable entropy: install fails before writing, trial boot falls
     * back safely to validated stock, and confirmation is rejected. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.entropy_fail = 1;
    unsigned writes = fake.writes, erases = fake.erases;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_ENTROPY);
    assert(fake.writes == writes && fake.erases == erases);
    fake.entropy_fail = 0;
    assert(jr_install407_install(&dev) == 0);
    fake.entropy_fail = 1;
    assert(jr_install407_boot_select(&dev, &slot) ==
           JR_INSTALL407_ERR_ENTROPY);
    assert(slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_validate_stock(&dev) == 0);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) ==
           JR_INSTALL407_ERR_STATE);
    fake.entropy_fail = 0;
    assert(jr_install407_install(&dev) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    make_runtime_evidence(&fresh);
    assert(jr_install407_confirm_runtime(&dev, &fresh) == 0);

    /* Counter rollover: sequence 0xffffffff -> 1 must remain newer than the
     * previous copy under serial-number comparison. */
    reset_fake();
    init_407_without_package();
    memcpy(fake.flash + SLOT_OFF, jarm_bytes, sizeof jarm_bytes);
    erase_records();
    uint8_t installation_id[16] = {0x11};
    uint8_t trial_id[16] = {0x22};
    write_fake_record(0, 0xfffffffeu, JR_INSTALL407_STATE_CONFIRMED, 0,
                      installation_id, trial_id);
    write_fake_record(1, 0xffffffffu, JR_INSTALL407_STATE_CONFIRMED, 0,
                      installation_id, trial_id);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.sequence == 0xffffffffu);
    reset_fake();
    init_407_without_package();
    memcpy(fake.flash + SLOT_OFF, jarm_bytes, sizeof jarm_bytes);
    erase_records();
    memcpy(cpu0_bytes, fake.flash + CPU0_OFF, sizeof cpu0_bytes);
    memcpy(gcd_bytes, fake.flash + GCD_OFF, sizeof gcd_bytes);
    write_fake_record(0, 0xfffffffeu, JR_INSTALL407_STATE_TRIAL, 1,
                      installation_id, trial_id);
    write_fake_record(1, 0xffffffffu, JR_INSTALL407_STATE_TRIAL, 1,
                      installation_id, trial_id);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.sequence == 1u && dev.record.boot_attempts == 2);
    init_407_without_package();
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(dev.record.sequence == 2u && dev.record.boot_attempts == 3);
}

static void test_fault_points_and_restart(void)
{
    /* Measure the operation count of a clean recovery. */
    install_trial();
    fake.erase_calls = fake.write_calls = 0;
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    unsigned erase_ops = fake.erase_calls;
    unsigned write_ops = fake.write_calls;
    assert(erase_ops && write_ops);

    for (unsigned kind = 0; kind < 3; kind++) {
        unsigned limit = kind == 0 ? erase_ops : write_ops;
        for (unsigned at = 1; at <= limit; at++) {
            install_trial();
            fake.erase_calls = fake.write_calls = 0;
            if (kind == 0)
                fake.fail_erase_at = (int)at;
            else if (kind == 1)
                fake.fail_write_at = (int)at;
            else
                fake.torn_write_at = (int)at;
            int rc = jr_install407_recover_stock(&dev, 1);
            assert(rc != JR_INSTALL407_OK);
            restart_dev();
            uint32_t slot = 99;
            int sel = jr_install407_boot_select(&dev, &slot);
            assert(sel == JR_INSTALL407_OK ||
                   sel == JR_INSTALL407_ERR_IO);
            if (slot == JR_INSTALL407_SLOT_STOCK)
                assert(jr_install407_validate_stock(&dev) == 0);
            fake.fail_erase_at = 0;
            fake.fail_write_at = 0;
            fake.torn_write_at = 0;
            assert(jr_install407_recover_stock(&dev, 1) == 0);
            restart_dev();
            assert(jr_install407_boot_select(&dev, &slot) == 0 &&
                   slot == JR_INSTALL407_SLOT_STOCK);
            assert(jr_install407_validate_stock(&dev) == 0);
        }
    }
}

static void test_install_fault_points(void)
{
    /* Every failed/torn operation during install must either leave the
     * previous valid state or a safe stock fallback; retry must succeed. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, (uint32_t)fake.package_len) == 0);
    fake.erase_calls = fake.write_calls = 0;
    assert(jr_install407_install(&dev) == 0);
    unsigned erase_ops = fake.erase_calls;
    unsigned write_ops = fake.write_calls;
    for (unsigned kind = 0; kind < 3; kind++) {
        unsigned limit = kind == 0 ? erase_ops : write_ops;
        for (unsigned at = 1; at <= limit; at++) {
            reset_fake();
            init_407();
            assert(jr_install407_load_package(
                &dev, (uint32_t)fake.package_len) == 0);
            if (kind == 0)
                fake.fail_erase_at = (int)at;
            else if (kind == 1)
                fake.fail_write_at = (int)at;
            else
                fake.torn_write_at = (int)at;
            assert(jr_install407_install(&dev) != JR_INSTALL407_OK);
            fake.fail_erase_at = 0;
            fake.fail_write_at = 0;
            fake.torn_write_at = 0;
            restart_dev();
            uint32_t slot = 99;
            assert(jr_install407_boot_select(&dev, &slot) == 0);
            assert(slot == JR_INSTALL407_SLOT_STOCK ||
                   slot == JR_INSTALL407_SLOT_JARMIN);
            if (slot == JR_INSTALL407_SLOT_STOCK)
                assert(jr_install407_validate_stock(&dev) == 0);
            assert(jr_install407_install(&dev) == 0);
            restart_dev();
            assert(jr_install407_boot_select(&dev, &slot) == 0 &&
                   slot == JR_INSTALL407_SLOT_JARMIN);
        }
    }
}

int main(void)
{
    test_init_and_package_validation();
    test_install_confirm_trial();
    test_invalid_and_missing_records();
    test_runtime_confirmation();
    test_installation_and_trial_binding();
    test_recover_stock();
    test_fault_points_and_restart();
    test_install_fault_points();
    puts("PASS install407: package checksum/version, redundant records, "
         "geometry-aligned flash, invalid-record rescue, runtime-bound "
         "installation/trial evidence, rescue recovery and fault-point "
         "restarts");
    return 0;
}
