#include "../usb/install407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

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
    unsigned reads, writes, erases;
};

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
    if (f->flash_erase_fail ||
        (size_t)offset + len > sizeof f->flash) return 0;
    memset(f->flash + offset, 0xff, len);
    return 1;
}

static int flash_write(void *ctx, uint32_t offset, const uint8_t *buf,
                       size_t len)
{
    struct fake *f = ctx;
    f->writes++;
    if (!buf || (size_t)offset + len > sizeof f->flash) return 0;
    if (f->flash_write_fail_remaining > 0) {
        f->flash_write_fail_remaining--;
        return 0;
    }
    if (f->fail_write_offset_remaining > 0 &&
        offset == (uint32_t)f->fail_write_offset) {
        f->fail_write_offset_remaining--;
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
    REC_OFF = 0x1800, REC_SIZE = 64,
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
    memset(layout, 0, sizeof *layout);
    layout->jarmin_slot_offset = SLOT_OFF;
    layout->jarmin_slot_size = SLOT_SIZE;
    layout->boot_record_offset = REC_OFF;
    layout->boot_record_size = REC_SIZE;
    layout->stock_cpu0_offset = CPU0_OFF;
    layout->stock_cpu0_size = CPU0_SIZE;
    layout->stock_gcd_offset = GCD_OFF;
    layout->stock_gcd_size = GCD_SIZE;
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

static void init_511_device(void)
{
    struct jr_install407_device device = {1420, 511, 500101};
    static struct jr_install407_ops ops;
    static struct jr_install407_layout layout;
    fill_ops_layout(&ops, &layout);
    assert(jr_install407_init(&dev, &ops, &layout, &device) == 0);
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
    bad.boot_record_size = 32;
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
    struct jr_install407_device wrong = {1420, 407, 500101};
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);
    wrong.hwid = 1234;
    wrong.garmin_version = 407;
    wrong.radio_release = 500007;
    assert(jr_install407_init(&dev, &ops, &layout, &wrong) ==
           JR_INSTALL407_ERR_VERSION);

    init_407();
    assert(jr_install407_load_package(&dev, 100) ==
           JR_INSTALL407_ERR_PACKAGE);
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(dev.package_loaded);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Version compatibility: a 50.01.01 device rejects a 4.07 package. */
    init_511_device();
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_VERSION);

    /* Corrupt header CRC. */
    init_407();
    fake.package[10] ^= 1;
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_PACKAGE);

    /* Corrupt payload CRC. */
    init_407();
    fake.package[JR_INSTALL407_HEADER_SIZE] ^= 1;
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_CHECKSUM);

    /* Package read failure. */
    init_407();
    fake.package_read_fail = 1;
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_IO);
    fake.package_read_fail = 0;

    /* Stock region mismatch blocks installation before any write. */
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    fake.flash[CPU0_OFF] ^= 1;
    assert(jr_install407_validate_stock(&dev) ==
           JR_INSTALL407_ERR_CHECKSUM);
    unsigned writes = fake.writes, erases = fake.erases;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_CHECKSUM);
    assert(fake.writes == writes && fake.erases == erases);
    fake.flash[CPU0_OFF] ^= 1;

    /* Layout mismatch with package blob sizes. */
    reset_fake();
    fill_ops_layout(&ops, &layout);
    layout.stock_cpu0_size = CPU0_SIZE + 4;
    struct jr_install407_device d407 = {1420, 407, 500007};
    assert(jr_install407_init(&dev, &ops, &layout, &d407) == 0);
    make_package(407, 500007, 0x80100000u, 0x80100010u);
    assert(jr_install407_load_package(&dev, sizeof fake.package) ==
           JR_INSTALL407_ERR_LAYOUT);
}

static void test_install_confirm_trial(void)
{
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    uint8_t cpu_before[CPU0_SIZE], gcd_before[GCD_SIZE];
    memcpy(cpu_before, fake.flash + CPU0_OFF, sizeof cpu_before);
    memcpy(gcd_before, fake.flash + GCD_OFF, sizeof gcd_before);
    assert(jr_install407_install(&dev) == 0);
    assert(!memcmp(fake.flash + SLOT_OFF, jarm_bytes, sizeof jarm_bytes));
    assert(!memcmp(fake.flash + CPU0_OFF, cpu_before, sizeof cpu_before));
    assert(!memcmp(fake.flash + GCD_OFF, gcd_before, sizeof gcd_before));

    uint32_t slot = 99;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_confirm(&dev) == 0);
    slot = 99;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
    assert(jr_install407_confirm(&dev) == 0);

    /* Trial attempt cap falls back to stock automatically. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    for (unsigned i = 0; i < JR_INSTALL407_BOOT_LIMIT; i++) {
        assert(jr_install407_boot_select(&dev, &slot) == 0 &&
               slot == JR_INSTALL407_SLOT_JARMIN);
    }
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Corrupt Jarmin slot and corrupt boot record both fall back to stock. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    fake.flash[SLOT_OFF + 10] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    fake.flash[REC_OFF + 5] ^= 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Install failure on Jarmin write leaves the existing record intact. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    uint8_t record_before[REC_SIZE];
    memcpy(record_before, fake.flash + REC_OFF, sizeof record_before);
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_IO);
    assert(!memcmp(fake.flash + REC_OFF, record_before, sizeof record_before));
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Write-back corruption is detected by readback CRC verification. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    fake.corrupt_write_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_VERIFY);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Record write failure rolls back the previous valid record. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    assert(jr_install407_confirm(&dev) == 0);
    assert(jr_install407_install(&dev) == 0); /* trial again */
    fake.fail_write_offset = REC_OFF;
    fake.fail_write_offset_remaining = 1;
    assert(jr_install407_install(&dev) == JR_INSTALL407_ERR_IO);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);
}

static void test_recover_stock(void)
{
    reset_fake();
    init_407();
    assert(jr_install407_recover_stock(&dev, 0) ==
           JR_INSTALL407_ERR_STATE);
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    uint32_t slot = 99;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_JARMIN);

    /* Selection alone is safe when stock images are intact. */
    assert(jr_install407_recover_stock(&dev, 0) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Corrupt stock images: selection still turns off Jarmin, full restore
     * rewrites verified stock blobs from the package. */
    fake.flash[CPU0_OFF + 3] ^= 1;
    fake.flash[GCD_OFF + 7] ^= 1;
    assert(jr_install407_recover_stock(&dev, 0) ==
           JR_INSTALL407_ERR_CHECKSUM);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(!memcmp(fake.flash + CPU0_OFF, cpu0_bytes, sizeof cpu0_bytes));
    assert(!memcmp(fake.flash + GCD_OFF, gcd_bytes, sizeof gcd_bytes));
    assert(jr_install407_validate_stock(&dev) == 0);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);

    /* Recovery write failure leaves the stock record selected; retry succeeds. */
    fake.flash[CPU0_OFF + 1] ^= 1;
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_recover_stock(&dev, 1) < 0);
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
    assert(jr_install407_recover_stock(&dev, 1) == 0);
    assert(jr_install407_validate_stock(&dev) == 0);

    /* Confirm is rejected when the Jarmin slot no longer matches. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    fake.flash[SLOT_OFF] ^= 1;
    assert(jr_install407_confirm(&dev) == JR_INSTALL407_ERR_VERIFY);

    /* Failed trial-record write safely boots stock. */
    reset_fake();
    init_407();
    assert(jr_install407_load_package(&dev, sizeof fake.package) == 0);
    assert(jr_install407_install(&dev) == 0);
    fake.flash_write_fail_remaining = 1;
    assert(jr_install407_boot_select(&dev, &slot) == 0 &&
           slot == JR_INSTALL407_SLOT_STOCK);
}

int main(void)
{
    test_init_and_package_validation();
    test_install_confirm_trial();
    test_recover_stock();
    puts("PASS install407: package checksum/version, sidecar install, trial "
         "boot selection, fallback and full stock recovery");
    return 0;
}
