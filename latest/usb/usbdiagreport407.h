#ifndef JR_USBDIAGREPORT407_H
#define JR_USBDIAGREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "usbdiagscreen407.h"

/* Versioned CRC32 export of both USB port diagnostics snapshots through the
 * shared USB file callbacks. The package stores the check time and, for each
 * port (dashboard slot 0, front slot 1), the PORT0 route, generation, CFG
 * readiness, guard state and counters and last error next to the settings
 * backup path ("<backup path>.usbdiag"). */
enum {
    JR_USBDIAGREPORT407_VERSION = 1,
    JR_USBDIAGREPORT407_HEADER_SIZE = 16,
    JR_USBDIAGREPORT407_PORT_SIZE = 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 2 + 4 +
        4 + 4 + 4 + JR_USBDIAGSCREEN407_NAME_MAX + JR_USBDIAGSCREEN407_TEXT_MAX,
    JR_USBDIAGREPORT407_PACKAGE_SIZE = JR_USBDIAGREPORT407_HEADER_SIZE +
        JR_USBDIAGSCREEN407_PORTS * JR_USBDIAGREPORT407_PORT_SIZE,
    JR_USBDIAGREPORT407_PATH_MAX = 160
};

enum jr_usbdiagreport407_result {
    JR_USBDIAGREPORT407_OK = 0,
    JR_USBDIAGREPORT407_ERR_INPUT = -1,
    JR_USBDIAGREPORT407_ERR_FILE = -2
};

struct jr_usbdiagreport407_data {
    struct jr_usbdiag407_port ports[JR_USBDIAGSCREEN407_PORTS];
    uint32_t checked_ms;
    int have_time;
};

struct jr_usbdiagreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_usbdiagreport407 {
    const struct jr_usbdiagreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_usbdiagreport407_init(struct jr_usbdiagreport407 *,
                             const struct jr_usbdiagreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_usbdiagreport407_path(const char *backup_path, char *out, size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_usbdiagreport407_encode(const struct jr_usbdiagreport407_data *data,
                               uint8_t *out, size_t cap, size_t *length);
int jr_usbdiagreport407_export(struct jr_usbdiagreport407 *,
                               const struct jr_usbdiagreport407_data *,
                               const char *path);
int jr_usbdiagreport407_result(const struct jr_usbdiagreport407 *);
const char *jr_usbdiagreport407_result_name(int result);
#endif
