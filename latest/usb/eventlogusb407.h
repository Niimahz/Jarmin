#ifndef JR_EVENTLOGUSB407_H
#define JR_EVENTLOGUSB407_H
#include <stddef.h>
#include <stdint.h>
#include "eventlog407.h"

/* Production USB export/restore for the rotating event log. Writes the
 * versioned CRC32 event-log snapshot package through the shared USB file
 * callbacks to a path next to the settings backup ("<backup path>.log") and
 * restores a validated package into the live log. Validation and storage
 * failures leave the current log unchanged and are reported with a specific
 * result name for event recording. */
enum jr_eventlogusb407_result {
    JR_EVENTLOGUSB407_OK = 0,
    JR_EVENTLOGUSB407_ERR_INPUT = -1,
    JR_EVENTLOGUSB407_ERR_FILE = -2,
    JR_EVENTLOGUSB407_ERR_SIZE = -3,
    JR_EVENTLOGUSB407_ERR_MAGIC = -4,
    JR_EVENTLOGUSB407_ERR_VERSION = -5,
    JR_EVENTLOGUSB407_ERR_CHECKSUM = -6,
    JR_EVENTLOGUSB407_ERR_RANGE = -7,
    JR_EVENTLOGUSB407_ERR_STORAGE = -8
};

enum { JR_EVENTLOGUSB407_PATH_MAX = 160 };

struct jr_eventlogusb407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
    int (*open_read)(void *, const char *path, size_t *size);
    int (*read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    void (*close_read)(void *);
};

struct jr_eventlogusb407 {
    const struct jr_eventlogusb407_ops *ops;
    int active, result;
    unsigned exports, restores, errors;
};

int jr_eventlogusb407_init(struct jr_eventlogusb407 *,
                           const struct jr_eventlogusb407_ops *);
/* Derive the event-log file path next to the settings backup path. */
int jr_eventlogusb407_path(const char *backup_path, char *out, size_t cap);
int jr_eventlogusb407_export(struct jr_eventlogusb407 *,
                             const struct jr_eventlog407 *log,
                             const char *path);
int jr_eventlogusb407_restore(struct jr_eventlogusb407 *,
                              struct jr_eventlog407 *log,
                              const char *path);
int jr_eventlogusb407_result(const struct jr_eventlogusb407 *);
const char *jr_eventlogusb407_result_name(int result);
#endif
