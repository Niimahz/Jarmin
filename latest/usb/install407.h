#ifndef JR_INSTALL407_H
#define JR_INSTALL407_H
#include <stddef.h>
#include <stdint.h>

/* Recovery-first install strategy for the Garmin 4.07 / 50.00.07 (Garmin 407)
 * and 50.01.01 (Garmin 5.11) targets. Packages contain a flat Jarmin image,
 * full stock CPU0/GCD restore blobs, version/hardware IDs and CRC32 checks.
 * Installation writes only the provider-supplied sidecar Jarmin slot and a
 * boot record; stock images are verified before install and are restored only
 * from the validated package by an explicit recovery call. No storage address
 * or flash geometry is assumed here. */
enum {
    JR_INSTALL407_HEADER_SIZE = 128,
    JR_INSTALL407_RECORD_SIZE = 64,
    JR_INSTALL407_FLAG_JARMIN = 1,
    JR_INSTALL407_FLAG_STOCK_CPU0 = 2,
    JR_INSTALL407_FLAG_STOCK_GCD = 4,
    JR_INSTALL407_FLAG_REQUIRED = 7,
    JR_INSTALL407_SLOT_STOCK = 0,
    JR_INSTALL407_SLOT_JARMIN = 1,
    JR_INSTALL407_STATE_STOCK = 0,
    JR_INSTALL407_STATE_TRIAL = 1,
    JR_INSTALL407_STATE_CONFIRMED = 2,
    JR_INSTALL407_BOOT_LIMIT = 3,
    JR_INSTALL407_HWID = 1420,
    JR_INSTALL407_GARMIN_407 = 407,
    JR_INSTALL407_GARMIN_511 = 511,
    JR_INSTALL407_RADIO_500007 = 500007,
    JR_INSTALL407_RADIO_500101 = 500101,
    JR_INSTALL407_MAGIC = 0x314D524Au,
    JR_INSTALL407_RECORD_MAGIC = 0x324D524Au
};

enum jr_install407_error {
    JR_INSTALL407_OK = 0,
    JR_INSTALL407_ERR_INPUT = -30,
    JR_INSTALL407_ERR_PACKAGE = -31,
    JR_INSTALL407_ERR_VERSION = -32,
    JR_INSTALL407_ERR_CHECKSUM = -33,
    JR_INSTALL407_ERR_LAYOUT = -34,
    JR_INSTALL407_ERR_IO = -35,
    JR_INSTALL407_ERR_VERIFY = -36,
    JR_INSTALL407_ERR_RECOVERY = -37,
    JR_INSTALL407_ERR_STATE = -38
};

struct jr_install407_header {
    uint32_t hwid, garmin_version, radio_release, flags;
    uint32_t jarmin_load_address, jarmin_entry;
    uint32_t jarmin_size, jarmin_crc32, jarmin_offset;
    uint32_t stock_cpu0_size, stock_cpu0_crc32, stock_cpu0_offset;
    uint32_t stock_gcd_size, stock_gcd_crc32, stock_gcd_offset;
    uint32_t package_size, header_crc32;
};

struct jr_install407_record {
    uint32_t active_slot, state;
    uint32_t boot_attempts, boot_limit;
    uint32_t jarmin_crc32, jarmin_size;
    uint32_t garmin_version, radio_release;
    uint32_t package_crc32;
};

struct jr_install407_device {
    uint32_t hwid, garmin_version, radio_release;
};

struct jr_install407_layout {
    uint32_t jarmin_slot_offset, jarmin_slot_size;
    uint32_t boot_record_offset, boot_record_size;
    uint32_t stock_cpu0_offset, stock_cpu0_size;
    uint32_t stock_gcd_offset, stock_gcd_size;
};

struct jr_install407_ops {
    void *ctx;
    /* 1 on success. package_read reads from the install package medium;
     * flash_* access the receiver's persistent storage. */
    int (*package_read)(void *, uint32_t offset, uint8_t *buffer, size_t len);
    int (*flash_read)(void *, uint32_t offset, uint8_t *buffer, size_t len);
    int (*flash_erase)(void *, uint32_t offset, size_t len);
    int (*flash_write)(void *, uint32_t offset, const uint8_t *buffer,
                       size_t len);
};

struct jr_install407 {
    const struct jr_install407_ops *ops;
    struct jr_install407_layout layout;
    struct jr_install407_device device;
    struct jr_install407_header header;
    struct jr_install407_record record;
    int package_loaded, record_loaded, active;
};

int jr_install407_init(struct jr_install407 *,
                       const struct jr_install407_ops *,
                       const struct jr_install407_layout *,
                       const struct jr_install407_device *);
/* Read and validate the package header, versions and layout, then verify the
 * CRC32 of every payload without modifying flash. */
int jr_install407_load_package(struct jr_install407 *, uint32_t package_limit);
/* Verify the current stock CPU0/GCD regions against the package metadata. */
int jr_install407_validate_stock(struct jr_install407 *);
/* Write the Jarmin sidecar slot, verify readback, then write a trial boot
 * record selecting Jarmin. Stock images are not modified. On failure the
 * previous boot record is restored. */
int jr_install407_install(struct jr_install407 *);
/* Decide stock vs Jarmin for the next boot: checks the boot record, Jarmin
 * slot CRC, trial attempt limit and falls back to stock on any failure. */
int jr_install407_boot_select(struct jr_install407 *, uint32_t *slot);
/* Confirm a trial Jarmin boot as healthy. */
int jr_install407_confirm(struct jr_install407 *);
/* Restore stock selection and optionally rewrite verified full stock CPU0/GCD
 * blobs from the package. Idempotent once stock is selected. */
int jr_install407_recover_stock(struct jr_install407 *, int restore_images);
int jr_install407_record_valid(const struct jr_install407_record *);
#endif
