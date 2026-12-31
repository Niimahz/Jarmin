#ifndef JR_DISPLAYTESTREPORT407_H
#define JR_DISPLAYTESTREPORT407_H
#include <stddef.h>
#include <stdint.h>
#include "displaytestscreen407.h"

/* Versioned CRC32 export of the display and touch test result through the
 * shared USB file callbacks. The package stores the selected colour index,
 * last touch coordinates and touch count, timeout status and timeout readiness
 * (configured timeout, elapsed time and platform clock availability) next to
 * the settings backup path ("<backup path>.displaytest"). */
enum {
    JR_DISPLAYTESTREPORT407_VERSION = 1,
    JR_DISPLAYTESTREPORT407_HEADER_SIZE = 16,
    JR_DISPLAYTESTREPORT407_BODY_SIZE = 20,
    JR_DISPLAYTESTREPORT407_PACKAGE_SIZE = JR_DISPLAYTESTREPORT407_HEADER_SIZE +
        JR_DISPLAYTESTREPORT407_BODY_SIZE,
    JR_DISPLAYTESTREPORT407_PATH_MAX = 160
};

enum jr_displaytestreport407_result {
    JR_DISPLAYTESTREPORT407_OK = 0,
    JR_DISPLAYTESTREPORT407_ERR_INPUT = -1,
    JR_DISPLAYTESTREPORT407_ERR_FILE = -2
};

struct jr_displaytestreport407_data {
    int color;
    int have_touch;
    uint16_t last_x, last_y;
    unsigned touches;
    int timed_out;
    int timeout_ready;
    uint32_t timeout_ms;
    uint32_t elapsed_ms;
    uint32_t updated_ms;
    int have_time;
};

struct jr_displaytestreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_displaytestreport407 {
    const struct jr_displaytestreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_displaytestreport407_init(struct jr_displaytestreport407 *,
                                 const struct jr_displaytestreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_displaytestreport407_path(const char *backup_path, char *out,
                                 size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_displaytestreport407_encode(
    const struct jr_displaytestreport407_data *data, uint8_t *out,
    size_t cap, size_t *length);
int jr_displaytestreport407_export(struct jr_displaytestreport407 *,
                                   const struct jr_displaytestreport407_data *,
                                   const char *path);
int jr_displaytestreport407_result(const struct jr_displaytestreport407 *);
const char *jr_displaytestreport407_result_name(int result);
#endif
