#include "../usb/install407.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Host validator for a built install package: loads the package through
 * jr_install407_load_package and verifies the simulated current stock CPU0/GCD
 * regions through jr_install407_validate_stock. Nothing is written to flash. */
struct blob {
    uint8_t *data;
    size_t size;
};

struct fake {
    struct blob package;
    struct blob cpu0;
    struct blob gcd;
    uint32_t cpu0_off, cpu0_size;
    uint32_t gcd_off, gcd_size;
};

static uint32_t get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t align_up(uint32_t value, uint32_t alignment)
{
    return (value + alignment - 1u) & ~(alignment - 1u);
}

static int blob_load(const char *path, struct blob *out)
{
    if (!path || !out) return 0;
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    long size = ftell(file);
    if (size < 0) {
        fclose(file);
        return 0;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    out->data = malloc((size_t)size + 1u);
    if (!out->data) {
        fclose(file);
        return 0;
    }
    out->size = size ? fread(out->data, 1, (size_t)size, file) : 0;
    fclose(file);
    return out->size == (size_t)size;
}

static int package_read(void *ctx, uint32_t offset, uint8_t *buffer,
                        size_t length)
{
    struct fake *f = ctx;
    if (!f || !buffer || (size_t)offset > f->package.size ||
        length > f->package.size - (size_t)offset)
        return 0;
    memcpy(buffer, f->package.data + offset, length);
    return 1;
}

static int region_read(const struct blob *blob, uint32_t region_offset,
                       uint32_t region_size, uint32_t offset,
                       uint8_t *buffer, size_t length)
{
    if (!blob || offset < region_offset) return 0;
    size_t relative = (size_t)(offset - region_offset);
    if (relative > region_size || length > region_size - relative)
        return 0;
    if (relative > blob->size || length > blob->size - relative)
        return 0;
    memcpy(buffer, blob->data + relative, length);
    return 1;
}

static int flash_read(void *ctx, uint32_t offset, uint8_t *buffer,
                      size_t length)
{
    struct fake *f = ctx;
    if (!f || !buffer) return 0;
    if (offset >= f->cpu0_off && offset < f->cpu0_off + f->cpu0_size)
        return region_read(&f->cpu0, f->cpu0_off, f->cpu0_size, offset,
                           buffer, length);
    if (offset >= f->gcd_off && offset < f->gcd_off + f->gcd_size)
        return region_read(&f->gcd, f->gcd_off, f->gcd_size, offset,
                           buffer, length);
    memset(buffer, 0xff, length);
    return 1;
}

static int flash_erase(void *ctx, uint32_t offset, size_t length)
{
    (void)ctx;
    (void)offset;
    (void)length;
    return 1;
}

static int flash_write(void *ctx, uint32_t offset, const uint8_t *buffer,
                       size_t length)
{
    (void)ctx;
    (void)offset;
    (void)buffer;
    (void)length;
    return 1;
}

static int validate_entropy(void *ctx, uint8_t *out, size_t len)
{
    (void)ctx;
    if (!out || !len) return 0;
    for (size_t i = 0; i < len; i++) out[i] = (uint8_t)(0x51u + i);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 7) {
        fprintf(stderr, "usage: install_validate407 <package.jrm> "
                        "<stock_cpu0.bin> <stock_gcd.bin> [garmin_version] "
                        "[radio_release] [hwid]\n");
        return 2;
    }
    struct fake f;
    memset(&f, 0, sizeof f);
    if (!blob_load(argv[1], &f.package) || !blob_load(argv[2], &f.cpu0) ||
        !blob_load(argv[3], &f.gcd)) {
        fprintf(stderr, "install_validate407: cannot read input files\n");
        return 2;
    }
    uint32_t garmin = JR_INSTALL407_GARMIN_407;
    uint32_t radio = JR_INSTALL407_RADIO_500007;
    uint32_t hwid = JR_INSTALL407_HWID;
    if (argc > 4) garmin = (uint32_t)strtoul(argv[4], NULL, 0);
    if (argc > 5) radio = (uint32_t)strtoul(argv[5], NULL, 0);
    if (argc > 6) hwid = (uint32_t)strtoul(argv[6], NULL, 0);
    uint32_t cpu0_size = 1, gcd_size = 1, jarmin_size = 1;
    if (f.package.size >= JR_INSTALL407_HEADER_SIZE &&
        get_le32(f.package.data) == JR_INSTALL407_MAGIC) {
        uint32_t c = get_le32(f.package.data + 44);
        uint32_t g = get_le32(f.package.data + 56);
        uint32_t j = get_le32(f.package.data + 32);
        if (c && g && j) {
            cpu0_size = c;
            gcd_size = g;
            jarmin_size = j;
        }
    }
    struct jr_install407_layout layout;
    memset(&layout, 0, sizeof layout);
    const uint32_t erase_size = 4096;
    const uint32_t write_size = 256;
    uint32_t cpu0_region = align_up(cpu0_size, erase_size);
    uint32_t gcd_region = align_up(gcd_size, erase_size);
    uint32_t jarmin_region = align_up(jarmin_size, erase_size);
    layout.stock_cpu0_offset = 0;
    layout.stock_cpu0_size = cpu0_region;
    layout.stock_gcd_offset = cpu0_region;
    layout.stock_gcd_size = gcd_region;
    layout.jarmin_slot_offset = layout.stock_gcd_offset + gcd_region;
    layout.jarmin_slot_size = jarmin_region;
    layout.boot_record_offset =
        layout.jarmin_slot_offset + jarmin_region;
    layout.boot_record_size = 2u * erase_size;
    layout.erase_size = erase_size;
    layout.write_size = write_size;
    f.cpu0_off = layout.stock_cpu0_offset;
    f.cpu0_size = cpu0_size;
    f.gcd_off = layout.stock_gcd_offset;
    f.gcd_size = gcd_size;
    struct jr_install407_ops ops;
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.package_read = package_read;
    ops.flash_read = flash_read;
    ops.flash_erase = flash_erase;
    ops.flash_write = flash_write;
    ops.entropy = validate_entropy;
    struct jr_install407_device device;
    device.hwid = hwid;
    device.garmin_version = garmin;
    device.radio_release = radio;
    struct jr_install407 d;
    int rc = jr_install407_init(&d, &ops, &layout, &device);
    if (rc != JR_INSTALL407_OK) {
        printf("FAIL init rc=%d\n", rc);
        return 1;
    }
    uint32_t limit = f.package.size > 0xffffffffu ?
        0xffffffffu : (uint32_t)f.package.size;
    rc = jr_install407_load_package(&d, limit);    if (rc != JR_INSTALL407_OK) {
        printf("FAIL load_package rc=%d\n", rc);
        return 1;
    }
    rc = jr_install407_validate_stock(&d);
    if (rc != JR_INSTALL407_OK) {
        printf("FAIL validate_stock rc=%d\n", rc);
        return 1;
    }
    printf("PASS install_validate407: package loaded (hwid=%u garmin=%u "
           "radio=%u jarmin=%u cpu0=%u gcd=%u) and stock regions verified\n",
           device.hwid, device.garmin_version, device.radio_release,
           d.header.jarmin_size, d.header.stock_cpu0_size,
           d.header.stock_gcd_size);
    free(f.package.data);
    free(f.cpu0.data);
    free(f.gcd.data);
    return 0;
}
