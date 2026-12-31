#ifndef JR_SELFTESTREPORT407_H
#define JR_SELFTESTREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "selftest407.h"

/* Versioned CRC32 export of the self-test snapshot through the shared USB
 * file callbacks. The package stores the overall result, error count,
 * dashboard probe result and all ten rows (status, reason and timestamp)
 * next to the settings backup path ("<backup path>.selftest"). */
enum {
    JR_SELFTESTREPORT407_VERSION = 1,
    JR_SELFTESTREPORT407_HEADER_SIZE = 16,
    JR_SELFTESTREPORT407_ROW_SIZE = 1 + 4 + JR_SELFTEST407_REASON_MAX,
    JR_SELFTESTREPORT407_BODY_FIXED_SIZE = 1 + 4 + 1 +
        JR_SELFTEST407_REASON_MAX,
    JR_SELFTESTREPORT407_PACKAGE_SIZE = JR_SELFTESTREPORT407_HEADER_SIZE +
        JR_SELFTESTREPORT407_BODY_FIXED_SIZE +
        JR_SELFTEST407_ROWS * JR_SELFTESTREPORT407_ROW_SIZE,
    JR_SELFTESTREPORT407_PATH_MAX = 160
};

enum jr_selftestreport407_result {
    JR_SELFTESTREPORT407_OK = 0,
    JR_SELFTESTREPORT407_ERR_INPUT = -1,
    JR_SELFTESTREPORT407_ERR_FILE = -2
};

struct jr_selftestreport407_data {
    int overall;
    unsigned error_count;
    int dashboard_status;
    char dashboard_reason[JR_SELFTEST407_REASON_MAX];
    int row_status[JR_SELFTEST407_ROWS];
    char row_reason[JR_SELFTEST407_ROWS][JR_SELFTEST407_REASON_MAX];
    uint32_t row_checked_ms[JR_SELFTEST407_ROWS];
    uint32_t updated_ms;
    int have_time;
};

struct jr_selftestreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_selftestreport407 {
    const struct jr_selftestreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_selftestreport407_init(struct jr_selftestreport407 *,
                              const struct jr_selftestreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_selftestreport407_path(const char *backup_path, char *out, size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_selftestreport407_encode(const struct jr_selftestreport407_data *data,
                                uint8_t *out, size_t cap, size_t *length);
int jr_selftestreport407_export(struct jr_selftestreport407 *,
                                const struct jr_selftestreport407_data *,
                                const char *path);
int jr_selftestreport407_result(const struct jr_selftestreport407 *);
const char *jr_selftestreport407_result_name(int result);
#endif
