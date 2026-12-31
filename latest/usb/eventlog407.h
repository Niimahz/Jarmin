#ifndef JR_EVENTLOG407_H
#define JR_EVENTLOG407_H
#include <stddef.h>
#include <stdint.h>

/* Persistent rotating event log for the receiver. Events are kept in a
 * versioned, CRC32-protected blob in the platform storage region supplied by
 * the read/write callbacks. The newest records are retained up to a bounded
 * configured record count; corrupted, incomplete or version-mismatched data
 * is treated as an empty log. Repeated identical events are coalesced with a
 * repeat counter to prevent floods. A platform clock is optional: without it
 * records carry only their monotonic sequence number. */
enum {
    JR_EVENTLOG407_HEADER_SIZE = 16,
    JR_EVENTLOG407_RECORD_SIZE = 16,
    JR_EVENTLOG407_VERSION = 1,
    JR_EVENTLOG407_DEFAULT_RECORDS = 16,
    JR_EVENTLOG407_MAX_RECORDS = 32,
    JR_EVENTLOG407_FLAG_TIME = 1,
    JR_EVENTLOG407_PACKAGE_HEADER_SIZE = 16,
    JR_EVENTLOG407_PACKAGE_VERSION = 1,
    JR_EVENTLOG407_PACKAGE_MAX_SIZE = JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
        JR_EVENTLOG407_MAX_RECORDS * JR_EVENTLOG407_RECORD_SIZE
};

enum jr_eventlog407_package_result {
    JR_EVENTLOG407_PACKAGE_OK = 0,
    JR_EVENTLOG407_PACKAGE_ERR_INPUT = -1,
    JR_EVENTLOG407_PACKAGE_ERR_SIZE = -2,
    JR_EVENTLOG407_PACKAGE_ERR_MAGIC = -3,
    JR_EVENTLOG407_PACKAGE_ERR_VERSION = -4,
    JR_EVENTLOG407_PACKAGE_ERR_CHECKSUM = -5,
    JR_EVENTLOG407_PACKAGE_ERR_RANGE = -6,
    JR_EVENTLOG407_PACKAGE_ERR_STORAGE = -7
};

enum jr_eventlog407_replace_result {
    JR_EVENTLOG407_REPLACE_OK = 0,
    JR_EVENTLOG407_REPLACE_ERR_INPUT = -1,
    JR_EVENTLOG407_REPLACE_ERR_RANGE = -2,
    JR_EVENTLOG407_REPLACE_ERR_STORAGE = -3
};

enum jr_eventlog407_type {
    JR_EVENTLOG407_EVENT_IPHONE_CONNECT = 1,
    JR_EVENTLOG407_EVENT_IPHONE_DISCONNECT = 2,
    JR_EVENTLOG407_EVENT_ROUTE_CHANGE = 3,
    JR_EVENTLOG407_EVENT_AUTH_RESULT = 4,
    JR_EVENTLOG407_EVENT_PND_ERROR = 5,
    JR_EVENTLOG407_EVENT_STARTUP_ERROR = 6,
    JR_EVENTLOG407_EVENT_OEM_RETURN = 7,
    JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK = 8,
    JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_ERROR = 9,
    JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK = 10,
    JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_INVALID = 11,
    JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR = 12,
    JR_EVENTLOG407_EVENT_LOG_EXPORT_OK = 13,
    JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR = 14,
    JR_EVENTLOG407_EVENT_LOG_RESTORE_OK = 15,
    JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID = 16,
    JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR = 17,
    JR_EVENTLOG407_EVENT_SETTINGS_RESET_OK = 18,
    JR_EVENTLOG407_EVENT_SETTINGS_RESET_ERROR = 19,
    JR_EVENTLOG407_EVENT_STATUS_REPORT_OK = 20,
    JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR = 21,
    JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK = 22,
    JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR = 23,
    JR_EVENTLOG407_EVENT_DASHBOARD_PORT = 24,
    JR_EVENTLOG407_EVENT_USBDIAG_REPORT_OK = 25,
    JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR = 26,
    JR_EVENTLOG407_EVENT_FRONT_PORT = 27,
    JR_EVENTLOG407_EVENT_DIAG_BUNDLE_OK = 28,
    JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR = 29,
    JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_OK = 30,
    JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR = 31,
    JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_OK = 32,
    JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR = 33,
    JR_EVENTLOG407_EVENT_USBMONITOR_RESET_OK = 34,
    JR_EVENTLOG407_EVENT_USBMONITOR_RESET_ERROR = 35,
    JR_EVENTLOG407_EVENT_DASHBOARD_FLAP = 36,
    JR_EVENTLOG407_EVENT_FRONT_FLAP = 37,
    JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK = 38,
    JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR = 39,
    JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_OK = 40,
    JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_ERROR = 41,
    JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_OK = 42,
    JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR = 43,
    JR_EVENTLOG407_EVENT_INSTALL_CHECK_OK = 44,
    JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR = 45,
    JR_EVENTLOG407_EVENT_INSTALL_INIT_OK = 46,
    JR_EVENTLOG407_EVENT_INSTALL_INIT_ERROR = 47,
    JR_EVENTLOG407_EVENT_INSTALL_LOAD_OK = 48,
    JR_EVENTLOG407_EVENT_INSTALL_LOAD_ERROR = 49,
    JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_OK = 50,
    JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_ERROR = 51,
    JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK = 52,
    JR_EVENTLOG407_EVENT_INSTALL_WRITE_ERROR = 53,
    JR_EVENTLOG407_EVENT_INSTALL_BOOT_OK = 54,
    JR_EVENTLOG407_EVENT_INSTALL_BOOT_ERROR = 55,
    JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_OK = 56,
    JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_ERROR = 57,
    JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK = 58,
    JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR = 59,
    JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK = 60,
    JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR = 61,
    JR_EVENTLOG407_EVENT_MAX = JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR
};

enum jr_eventlog407_dashboard_code {
    JR_EVENTLOG407_DASHBOARD_HEALTHY = 1,
    JR_EVENTLOG407_DASHBOARD_PENDING = 2,
    JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR = 3,
    JR_EVENTLOG407_DASHBOARD_MISMATCH = 4,
    JR_EVENTLOG407_DASHBOARD_NOT_READY = 5,
    JR_EVENTLOG407_DASHBOARD_IO_ERROR = 6,
    JR_EVENTLOG407_DASHBOARD_UNAVAILABLE = 7
};

struct jr_eventlog407_record {
    uint32_t sequence;
    uint32_t timestamp;
    int32_t code;
    uint8_t type;
    uint8_t flags;
    uint16_t repeat;
};

struct jr_eventlog407_ops {
    void *ctx;
    /* Persistent storage region. read returns 1 with *length (0 means no
     * stored log); write returns 1 after the complete blob is stored. */
    int (*read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    int (*write)(void *, const uint8_t *data, size_t length);
    /* Optional monotonic millisecond clock. NULL logs sequence only. */
    uint32_t (*time_ms)(void *);
    /* 1..JR_EVENTLOG407_MAX_RECORDS; zero selects the default 16. */
    unsigned max_records;
    /* Zero coalesces consecutive identical events regardless of time;
     * nonzero limits coalescing to events within this millisecond window
     * when a clock is available. */
    uint32_t dedup_ms;
};

struct jr_eventlog407 {
    const struct jr_eventlog407_ops *ops;
    int active, dirty;
    unsigned max_records, count;
    uint32_t next_sequence;
    uint8_t storage[JR_EVENTLOG407_HEADER_SIZE +
                    JR_EVENTLOG407_MAX_RECORDS *
                    JR_EVENTLOG407_RECORD_SIZE];
    unsigned writes, write_errors, load_errors, corrupt, suppressed;
    unsigned rotations;
};

int jr_eventlog407_init(struct jr_eventlog407 *,
                        const struct jr_eventlog407_ops *);
/* Record one event. Returns 1 when accepted (including a coalesced repeat),
 * 0 for invalid input/type or when persisting the new record failed; a
 * failed write keeps the event in memory with dirty set for a later flush. */
int jr_eventlog407_record(struct jr_eventlog407 *, unsigned type, int code);
/* Persist dirty in-memory changes (for example a coalesced repeat count). */
int jr_eventlog407_flush(struct jr_eventlog407 *);
/* Copy up to capacity records oldest to newest. Returns the number copied
 * (0..capacity), or -1 for invalid input. */
int jr_eventlog407_snapshot(const struct jr_eventlog407 *,
                            struct jr_eventlog407_record *out,
                            unsigned capacity);
unsigned jr_eventlog407_count(const struct jr_eventlog407 *);
/* Encode the current records as a versioned CRC32 export package with
 * header magic/version, record size, record count and checksum. Returns a
 * jr_eventlog407_package_result and stores the package length. */
int jr_eventlog407_export(const struct jr_eventlog407 *, uint8_t *out,
                          size_t cap, size_t *length);
/* Validate a package (size/magic/version/checksum/record bounds) and
 * transactionally replace the live log with its records. The current log is
 * kept when validation or persisting the imported storage fails. */
int jr_eventlog407_import(struct jr_eventlog407 *, const uint8_t *blob,
                          size_t length);
/* Persist an empty log with reset sequence and clear corruption state.
 * Returns 1 on success, 0 when the storage write fails (the current log is
 * preserved). */
int jr_eventlog407_clear(struct jr_eventlog407 *);
/* Remove only dashboard/front port event records, keep the other events in
 * order and persist the remaining log with a fresh checksum. Returns 1 on
 * success, 0 on storage write failure (the current log is preserved). */
int jr_eventlog407_clear_ports(struct jr_eventlog407 *);
/* Replace the dashboard/front port event records with the provided port
 * records, keeping all other events in order and persisting the merged log.
 * Records are kept ordered by sequence; when the merged log exceeds
 * max_records the newest records are kept. Returns a replace result; storage
 * failure leaves the current log unchanged. */
int jr_eventlog407_replace_ports(struct jr_eventlog407 *,
                                 const struct jr_eventlog407_record *,
                                 unsigned count);
#endif
