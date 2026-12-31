#ifndef JR_USBTRANSITIONREPORT407_H
#define JR_USBTRANSITIONREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "usbtransitionscreen407.h"

/* Versioned CRC32 export of the USB port transition history displayed on the
 * USB Port Transitions screen. The package stores the active ALL/DASHBOARD/
 * FRONT filter and the matching dashboard/front port events (sequence, time,
 * port event type, state code and repeat count) next to the settings backup
 * path ("<backup path>.usbtransitions"). */
enum {
    JR_USBTRANSITIONREPORT407_VERSION = 1,
    JR_USBTRANSITIONREPORT407_HEADER_SIZE = 16,
    JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE = 4,
    JR_USBTRANSITIONREPORT407_EVENT_SIZE = 20,
    JR_USBTRANSITIONREPORT407_PACKAGE_SIZE =
        JR_USBTRANSITIONREPORT407_HEADER_SIZE +
        JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE +
        JR_USBTRANSITIONSCREEN407_MAX_RECORDS *
            JR_USBTRANSITIONREPORT407_EVENT_SIZE,
    JR_USBTRANSITIONREPORT407_PATH_MAX = 160
};

enum jr_usbtransitionreport407_result {
    JR_USBTRANSITIONREPORT407_OK = 0,
    JR_USBTRANSITIONREPORT407_ERR_INPUT = -1,
    JR_USBTRANSITIONREPORT407_ERR_FILE = -2,
    JR_USBTRANSITIONREPORT407_ERR_SIZE = -3,
    JR_USBTRANSITIONREPORT407_ERR_MAGIC = -4,
    JR_USBTRANSITIONREPORT407_ERR_VERSION = -5,
    JR_USBTRANSITIONREPORT407_ERR_CHECKSUM = -6,
    JR_USBTRANSITIONREPORT407_ERR_RANGE = -7,
    JR_USBTRANSITIONREPORT407_ERR_STORAGE = -8
};

struct jr_usbtransitionreport407_event {
    uint32_t sequence;
    uint32_t timestamp;
    int have_time;
    unsigned type;
    int code;
    unsigned repeat;
};

struct jr_usbtransitionreport407_data {
    int filter;
    unsigned event_count;
    struct jr_usbtransitionreport407_event
        events[JR_USBTRANSITIONSCREEN407_MAX_RECORDS];
    uint32_t checked_ms;
    int have_time;
};

struct jr_usbtransitionreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_usbtransitionreport407 {
    const struct jr_usbtransitionreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_usbtransitionreport407_init(struct jr_usbtransitionreport407 *,
                                   const struct
                                       jr_usbtransitionreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_usbtransitionreport407_path(const char *backup_path, char *out,
                                   size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_usbtransitionreport407_encode(
    const struct jr_usbtransitionreport407_data *data, uint8_t *out,
    size_t cap, size_t *length);
/* Validate a versioned CRC32 transition report package (size, magic,
 * version, header fields, CRC32 and event fields) and decode it. */
int jr_usbtransitionreport407_decode(
    const uint8_t *blob, size_t length,
    struct jr_usbtransitionreport407_data *out);
int jr_usbtransitionreport407_export(
    struct jr_usbtransitionreport407 *,
    const struct jr_usbtransitionreport407_data *, const char *path);
int jr_usbtransitionreport407_result(
    const struct jr_usbtransitionreport407 *);
const char *jr_usbtransitionreport407_result_name(int result);
#endif
