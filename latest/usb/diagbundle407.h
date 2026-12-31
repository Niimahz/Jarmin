#ifndef JR_DIAGBUNDLE407_H
#define JR_DIAGBUNDLE407_H
#include <stddef.h>
#include <stdint.h>
#include "statusreport407.h"
#include "selftestreport407.h"
#include "usbdiagreport407.h"
#include "usbtransitionreport407.h"
#include "eventlog407.h"

/* Versioned CRC32 complete diagnostic bundle exported through the shared USB
 * file callbacks. The package header records the version and the five-section
 * count, followed by a fixed descriptor table and one separate payload section
 * for the device status report, the headless self-test snapshot, the both-port
 * USB diagnostics report, the USB port transition history (ALL filter) and the
 * rotating event log snapshot. It is written next to the settings backup path
 * ("<backup path>.diag") and needs no screen callbacks. */
enum {
    JR_DIAGBUNDLE407_VERSION = 2,
    JR_DIAGBUNDLE407_HEADER_SIZE = 16,
    JR_DIAGBUNDLE407_SECTION_DESC_SIZE = 8,
    JR_DIAGBUNDLE407_SECTIONS = 5,
    JR_DIAGBUNDLE407_SECTION_STATUS = 1,
    JR_DIAGBUNDLE407_SECTION_SELFTEST = 2,
    JR_DIAGBUNDLE407_SECTION_USBDIAG = 3,
    JR_DIAGBUNDLE407_SECTION_EVENTLOG = 4,
    JR_DIAGBUNDLE407_SECTION_TRANSITIONS = 5,
    JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE +
        JR_STATUSREPORT407_PACKAGE_SIZE +
        JR_SELFTESTREPORT407_PACKAGE_SIZE +
        JR_USBDIAGREPORT407_PACKAGE_SIZE +
        JR_USBTRANSITIONREPORT407_PACKAGE_SIZE +
        JR_EVENTLOG407_PACKAGE_MAX_SIZE,
    JR_DIAGBUNDLE407_PATH_MAX = 160
};

enum jr_diagbundle407_result {
    JR_DIAGBUNDLE407_OK = 0,
    JR_DIAGBUNDLE407_ERR_INPUT = -1,
    JR_DIAGBUNDLE407_ERR_FILE = -2,
    JR_DIAGBUNDLE407_ERR_SECTION = -3,
    JR_DIAGBUNDLE407_ERR_SIZE = -4,
    JR_DIAGBUNDLE407_ERR_MAGIC = -5,
    JR_DIAGBUNDLE407_ERR_VERSION = -6,
    JR_DIAGBUNDLE407_ERR_CHECKSUM = -7
};

struct jr_diagbundle407_section {
    unsigned type;
    const uint8_t *data;
    size_t length;
};

struct jr_diagbundle407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_diagbundle407 {
    const struct jr_diagbundle407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_diagbundle407_init(struct jr_diagbundle407 *,
                          const struct jr_diagbundle407_ops *);
/* Derive the bundle path next to the settings backup path. */
int jr_diagbundle407_path(const char *backup_path, char *out, size_t cap);
/* Encode all five required sections into one versioned CRC32 bundle. A
 * missing, duplicate, unknown or empty section fails with ERR_SECTION. */
int jr_diagbundle407_encode(const struct jr_diagbundle407_section *sections,
                            unsigned count, uint32_t created_ms,
                            int have_time, uint8_t *out, size_t cap,
                            size_t *length);
/* Validate header magic/version/section count, section descriptors, total
 * length and CRC32 of an encoded bundle. */
int jr_diagbundle407_validate(const uint8_t *blob, size_t length);
int jr_diagbundle407_export(struct jr_diagbundle407 *,
                            const struct jr_diagbundle407_section *sections,
                            unsigned count, uint32_t created_ms,
                            int have_time, const char *path);
int jr_diagbundle407_result(const struct jr_diagbundle407 *);
const char *jr_diagbundle407_result_name(int result);
#endif
