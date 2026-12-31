#ifndef JR_USBMONITORREPORT407_H
#define JR_USBMONITORREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "usbmonitorscreen407.h"

/* Versioned CRC32 export of the live USB port monitor snapshot through the
 * shared USB file callbacks. The package stores the check time and monitor
 * flags, both port monitor rows (slot, state, last check time, probe count,
 * transition count and error count) and the recent port transition events
 * next to the settings backup path ("<backup path>.usbmonitor"). */
enum {
    JR_USBMONITORREPORT407_VERSION = 1,
    JR_USBMONITORREPORT407_HEADER_SIZE = 16,
    JR_USBMONITORREPORT407_PORT_SIZE = 20,
    JR_USBMONITORREPORT407_EVENT_SIZE = 12,
    JR_USBMONITORREPORT407_EVENT_COUNT_SIZE = 4,
    JR_USBMONITORREPORT407_BODY_SIZE = JR_USBMONITORREPORT407_EVENT_COUNT_SIZE +
        JR_USBMONITORSCREEN407_PORTS * JR_USBMONITORREPORT407_PORT_SIZE +
        JR_USBMONITORSCREEN407_MAX_EVENTS *
            JR_USBMONITORREPORT407_EVENT_SIZE,
    JR_USBMONITORREPORT407_PACKAGE_SIZE = JR_USBMONITORREPORT407_HEADER_SIZE +
        JR_USBMONITORREPORT407_BODY_SIZE,
    JR_USBMONITORREPORT407_PATH_MAX = 160
};

enum jr_usbmonitorreport407_result {
    JR_USBMONITORREPORT407_OK = 0,
    JR_USBMONITORREPORT407_ERR_INPUT = -1,
    JR_USBMONITORREPORT407_ERR_FILE = -2
};

struct jr_usbmonitorreport407_data {
    int monitor_enabled;
    int log_available;
    int log_corrupt;
    struct jr_usbmonitorscreen407_port
        ports[JR_USBMONITORSCREEN407_PORTS];
    unsigned event_count;
    struct jr_usbmonitorscreen407_event
        events[JR_USBMONITORSCREEN407_MAX_EVENTS];
    uint32_t checked_ms;
    int have_time;
};

struct jr_usbmonitorreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_usbmonitorreport407 {
    const struct jr_usbmonitorreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_usbmonitorreport407_init(struct jr_usbmonitorreport407 *,
                                const struct jr_usbmonitorreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_usbmonitorreport407_path(const char *backup_path, char *out,
                                size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_usbmonitorreport407_encode(
    const struct jr_usbmonitorreport407_data *data, uint8_t *out,
    size_t cap, size_t *length);
int jr_usbmonitorreport407_export(struct jr_usbmonitorreport407 *,
                                  const struct jr_usbmonitorreport407_data *,
                                  const char *path);
int jr_usbmonitorreport407_result(const struct jr_usbmonitorreport407 *);
const char *jr_usbmonitorreport407_result_name(int result);
#endif
