#ifndef JR_INSTALLREPORT407_H
#define JR_INSTALLREPORT407_H
#include <stddef.h>
#include <stdint.h>

/* Versioned CRC32 export of the last on-device pre-install check result and
 * package identity through the shared USB file callbacks. The report is
 * written next to the settings backup path ("<backup path>.install") and
 * contains the check result/message/time, 4.07 target IDs, package header
 * version/CRC32/size and the current event-log record count. */
enum {
    JR_INSTALLREPORT407_VERSION = 1,
    JR_INSTALLREPORT407_HEADER_SIZE = 16,
    JR_INSTALLREPORT407_MESSAGE_MAX = 32,
    JR_INSTALLREPORT407_BODY_SIZE = 4 + 4 + 2 + 4 + 4 * 7 +
        JR_INSTALLREPORT407_MESSAGE_MAX,
    JR_INSTALLREPORT407_PACKAGE_SIZE = JR_INSTALLREPORT407_HEADER_SIZE +
        JR_INSTALLREPORT407_BODY_SIZE,
    JR_INSTALLREPORT407_PATH_MAX = 160
};

enum jr_installreport407_result {
    JR_INSTALLREPORT407_OK = 0,
    JR_INSTALLREPORT407_ERR_INPUT = -1,
    JR_INSTALLREPORT407_ERR_FILE = -2
};

struct jr_installreport407_data {
    int check_result;
    uint32_t check_ms;
    int check_have_time;
    int package_valid;
    uint32_t hwid;
    uint32_t garmin_version;
    uint32_t radio_release;
    uint32_t package_garmin;
    uint32_t package_radio;
    uint32_t package_crc32;
    uint32_t package_size;
    unsigned event_count;
    char check_message[JR_INSTALLREPORT407_MESSAGE_MAX];
};

struct jr_installreport407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
};

struct jr_installreport407 {
    const struct jr_installreport407_ops *ops;
    int active, result;
    unsigned exports, errors;
};

int jr_installreport407_init(struct jr_installreport407 *,
                             const struct jr_installreport407_ops *);
/* Derive the report path next to the settings backup path. */
int jr_installreport407_path(const char *backup_path, char *out, size_t cap);
/* Encode the versioned CRC32 report package into a caller buffer. */
int jr_installreport407_encode(const struct jr_installreport407_data *data,
                               uint8_t *out, size_t cap, size_t *length);
int jr_installreport407_export(struct jr_installreport407 *,
                               const struct jr_installreport407_data *,
                               const char *path);
int jr_installreport407_result(const struct jr_installreport407 *);
const char *jr_installreport407_result_name(int result);
#endif
