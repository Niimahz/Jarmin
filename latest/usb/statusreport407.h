#ifndef JR_STATUSREPORT407_H
#define JR_STATUSREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "statusscreen407.h"

/* Versioned CRC32 export of the Device Status overview through the shared
 * USB file callbacks. The package stores the overall status, update time and
 * every card level and detail string next to the settings backup path
 * ("<backup path>.status"). */
enum {
    JR_STATUSREPORT407_VERSION = 1,
    JR_STATUSREPORT407_HEADER_SIZE = 16,
    JR_STATUSREPORT407_CARD_SIZE = 1 + JR_STATUSSCREEN407_DETAIL_MAX,
    JR_STATUSREPORT407_PACKAGE_SIZE = JR_STATUSREPORT407_HEADER_SIZE + 4 +
        JR_STATUSSCREEN407_CARDS * JR_STATUSREPORT407_CARD_SIZE,
    JR_STATUSREPORT407_PATH_MAX = 160
};

enum jr_statusreport407_result {
    JR_STATUSREPORT407_OK = 0,
    JR_STATUSREPORT407_ERR_INPUT = -1,
    JR_STATUSREPORT407_ERR_FILE = -2
};

struct jr_statusreport407_data {
    int overall;
    int level[JR_STATUSSCREEN407_CARDS];
    char detail[JR_STATUSSCREEN407_CARDS][JR_STATUSSCREEN407_DETAIL_MAX];
    uint32_t updated_ms;
    int have_time;
};

struct jr_statusreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_statusreport407 {
    const struct jr_statusreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_statusreport407_init(struct jr_statusreport407 *,
                            const struct jr_statusreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_statusreport407_path(const char *backup_path, char *out, size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_statusreport407_encode(const struct jr_statusreport407_data *data,
                              uint8_t *out, size_t cap, size_t *length);
int jr_statusreport407_export(struct jr_statusreport407 *,
                              const struct jr_statusreport407_data *,
                              const char *path);
int jr_statusreport407_result(const struct jr_statusreport407 *);
const char *jr_statusreport407_result_name(int result);
#endif
