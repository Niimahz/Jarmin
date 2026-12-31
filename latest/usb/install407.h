#ifndef JR_INSTALL407_H
#define JR_INSTALL407_H
#include <stddef.h>
#include <stdint.h>

/* Recovery-first install strategy for the supported Garmin 4.07 / 50.00.07
 * target (HWID 1420). Packages contain a flat Jarmin image, full stock
 * CPU0/GCD restore blobs, version/hardware IDs and CRC32 checks.
 *
 * Installation writes only the provider-supplied sidecar Jarmin slot and two
 * redundant boot records in independent erase blocks; stock images are
 * verified before install and are restored only from the validated package by
 * an explicit recovery call. The boot record stores the Jarmin load address,
 * entry point and expected stock digests so selection and recovery do not
 * depend on the package medium being mounted. The provider must supply
 * verified erase-block and write-page geometry; no physical map is derived
 * from package lengths. */
enum {
    JR_INSTALL407_HEADER_SIZE = 128,
    JR_INSTALL407_RECORD_SIZE = 112,
    JR_INSTALL407_RECORD_VERSION = 3,
    JR_INSTALL407_RECORD_V2_SIZE = 80,
    JR_INSTALL407_ID_BYTES = 16,
    JR_INSTALL407_FLAG_JARMIN = 1,
    JR_INSTALL407_FLAG_STOCK_CPU0 = 2,
    JR_INSTALL407_FLAG_STOCK_GCD = 4,
    JR_INSTALL407_FLAG_REQUIRED = 7,
    JR_INSTALL407_SLOT_STOCK = 0,
    JR_INSTALL407_SLOT_JARMIN = 1,
    JR_INSTALL407_SLOT_RESCUE = 2,
    JR_INSTALL407_STATE_STOCK = 0,
    JR_INSTALL407_STATE_TRIAL = 1,
    JR_INSTALL407_STATE_CONFIRMED = 2,
    JR_INSTALL407_STATE_RESCUE = 3,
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
    JR_INSTALL407_ERR_STATE = -38,
    JR_INSTALL407_ERR_ENTROPY = -39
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
    uint32_t version;
    uint32_t active_slot, state;
    uint32_t boot_attempts, boot_limit;
    uint32_t jarmin_crc32, jarmin_size;
    uint32_t garmin_version, radio_release;
    uint32_t package_crc32;
    uint32_t jarmin_load_address, jarmin_entry;
    uint32_t stock_cpu0_crc32, stock_cpu0_size;
    uint32_t stock_gcd_crc32, stock_gcd_size;
    uint32_t sequence;
    uint8_t installation_id[JR_INSTALL407_ID_BYTES];
    uint8_t trial_id[JR_INSTALL407_ID_BYTES];
};

struct jr_install407_device {
    uint32_t hwid, garmin_version, radio_release;
};

/* Runtime health evidence captured by the actually running trial build.
 * installation_id and trial_id bind the report to the current installation
 * and boot attempt; record_sequence and boot_attempts bind it to the current
 * trial selection; image identity fields bind it to the running build and the
 * loaded package. initialized must be 1 and health_result 0 only after the
 * application's runtime initialization and health checks succeeded. */
struct jr_install407_runtime_evidence {
    uint8_t installation_id[JR_INSTALL407_ID_BYTES];
    uint8_t trial_id[JR_INSTALL407_ID_BYTES];
    uint32_t record_sequence;
    uint32_t boot_attempts;
    uint32_t jarmin_crc32, jarmin_size;
    uint32_t jarmin_load_address, jarmin_entry;
    uint32_t header_crc32;
    int initialized;
    int health_result;
};

struct jr_install407_layout {
    uint32_t jarmin_slot_offset, jarmin_slot_size;
    uint32_t boot_record_offset, boot_record_size;
    uint32_t stock_cpu0_offset, stock_cpu0_size;
    uint32_t stock_gcd_offset, stock_gcd_size;
    /* Verified erase block and write page sizes supplied by the hardware
     * provider. All region offsets and sizes must be erase-aligned, the
     * boot-record region must contain two independent erase blocks, and the
     * write page size must be a power of two no larger than 256 bytes that
     * divides the erase block size. */
    uint32_t erase_size, write_size;
};

struct jr_install407_ops {
    void *ctx;
    /* 1 on success. package_read reads from the install package medium;
     * flash_* access the receiver's persistent storage. flash_erase must be
     * called with whole erase blocks and flash_write with whole write pages. */
    int (*package_read)(void *, uint32_t offset, uint8_t *buffer, size_t len);
    int (*flash_read)(void *, uint32_t offset, uint8_t *buffer, size_t len);
    int (*flash_erase)(void *, uint32_t offset, size_t len);
    int (*flash_write)(void *, uint32_t offset, const uint8_t *buffer,
                       size_t len);
    /* Platform secure random source used for unique installation and trial
     * identifiers. Returns 1 only after filling len bytes with fresh entropy.
     * If unavailable or failing, install/boot fail safely and confirmation is
     * rejected. */
    int (*entropy)(void *, uint8_t *buffer, size_t len);
};

struct jr_install407 {
    const struct jr_install407_ops *ops;
    struct jr_install407_layout layout;
    struct jr_install407_device device;
    struct jr_install407_header header;
    struct jr_install407_record record;
    struct jr_install407_runtime_evidence runtime_evidence;
    int package_loaded, record_loaded, active;
    int runtime_valid;
};

int jr_install407_init(struct jr_install407 *,
                       const struct jr_install407_ops *,
                       const struct jr_install407_layout *,
                       const struct jr_install407_device *);
/* Read and validate the package header, target, versions and layout, then
 * verify the CRC32 of every payload without modifying flash. package_limit
 * must equal the package's declared exact size. */
int jr_install407_load_package(struct jr_install407 *, uint32_t package_limit);
/* Verify the current stock CPU0/GCD regions against the package metadata. */
int jr_install407_validate_stock(struct jr_install407 *);
/* Write the Jarmin sidecar slot, verify readback, then commit a trial boot
 * record selecting Jarmin to the older of the two redundant record copies.
 * Stock images are not modified; a failed commit leaves the previous valid
 * record copy intact. */
int jr_install407_install(struct jr_install407 *);
/* Decide stock, Jarmin or rescue for the next boot: validates the selected
 * image against the stored digests, enforces the trial attempt limit and
 * falls back safely when a record commit fails. Returns 0 only when a boot
 * target was selected; a nonzero error means the selection is temporary and
 * the fallback record could not be persisted. When neither Jarmin nor stock
 * validates, *slot is JR_INSTALL407_SLOT_RESCUE (never unverified stock). */
int jr_install407_boot_select(struct jr_install407 *, uint32_t *slot);
/* Confirm a trial Jarmin boot as healthy. Rejects confirmation before an
 * actual trial selection (boot_attempts == 0). Unlike the old metadata-only
 * wrapper, confirmation requires genuine runtime health evidence reported by
 * the running build for the current trial and build. */
int jr_install407_confirm(struct jr_install407 *);
/* Report runtime health evidence from the running trial build without changing
 * the boot record. Validates the trial sequence/attempt binding, running image
 * identity, loaded package (when loaded) and initialized/health_result. */
int jr_install407_report_runtime(struct jr_install407 *,
                                 const struct jr_install407_runtime_evidence *);
/* Validate runtime evidence and confirm the current trial in one call. */
int jr_install407_confirm_runtime(
    struct jr_install407 *, const struct jr_install407_runtime_evidence *);
/* Legacy evidence wrapper: operates only on runtime health evidence previously
 * reported with jr_install407_report_runtime; the observed CRCs must match
 * that report. It never derives evidence from stored metadata. */
int jr_install407_confirm_evidence(struct jr_install407 *,
                                   uint32_t observed_jarmin_crc32,
                                   uint32_t observed_header_crc32);
/* Return the currently loaded boot record identity for runtime reporting:
 * 1 when a valid record is loaded, 0 otherwise. */
int jr_install407_record_identity(const struct jr_install407 *,
                                  uint32_t *sequence, uint32_t *boot_attempts);
/* Validate stock and commit it as bootable, or persist a rescue state when
 * stock is invalid. With restore_images=1, first persist the rescue state,
 * rewrite and verify both stock blobs, then commit stock only after complete
 * validation; interrupted recovery remains in rescue state and is retryable. */
int jr_install407_recover_stock(struct jr_install407 *, int restore_images);
int jr_install407_record_valid(const struct jr_install407_record *);
#endif
