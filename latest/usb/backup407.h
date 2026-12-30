#ifndef JR_BACKUP407_H
#define JR_BACKUP407_H
#include <stddef.h>
#include <stdint.h>
#include "settings407.h"

/* Production USB settings backup/restore. Writes the versioned CRC32
 * settings blob through the USB file callbacks, preserves the last valid
 * main backup as the previous backup before overwriting it, and restores
 * that previous backup when the main file is missing, incomplete or fails
 * validation (magic/version/checksum/range). The main backup is validated on
 * read with a specific result name and applied transactionally through the
 * platform callback so the current calibration/audio settings stay unchanged
 * on any error. */
enum jr_backup407_result {
    JR_BACKUP407_OK = 0,
    JR_BACKUP407_RESTORED_PREVIOUS = 1,
    JR_BACKUP407_ERR_INPUT = -1,
    JR_BACKUP407_ERR_FILE = -2,
    JR_BACKUP407_ERR_INCOMPLETE = -3,
    JR_BACKUP407_ERR_SIZE = -4,
    JR_BACKUP407_ERR_MAGIC = -5,
    JR_BACKUP407_ERR_VERSION = -6,
    JR_BACKUP407_ERR_CHECKSUM = -7,
    JR_BACKUP407_ERR_RANGE = -8,
    JR_BACKUP407_ERR_SAVE = -9
};

struct jr_backup407_ops {
    void *ctx;
    int (*open_write)(void *, const char *path);
    int (*write)(void *, const uint8_t *data, size_t length);
    void (*close_write)(void *);
    int (*open_read)(void *, const char *path, size_t *size);
    int (*read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    void (*close_read)(void *);
    int (*apply)(void *, const struct jr_settings407_data *data);
};

struct jr_backup407 {
    const struct jr_backup407_ops *ops;
    int active, result;
    unsigned backups, restores, errors;
    unsigned previous_writes, previous_errors, fallbacks;
};

int jr_backup407_init(struct jr_backup407 *,
                      const struct jr_backup407_ops *);
int jr_backup407_write(struct jr_backup407 *, const struct jr_settings407 *,
                       const char *path);
int jr_backup407_restore(struct jr_backup407 *, const char *path);
int jr_backup407_result(const struct jr_backup407 *);
const char *jr_backup407_result_name(int result);
#endif
