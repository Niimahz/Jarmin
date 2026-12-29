#ifndef JR_BOOT407_H
#define JR_BOOT407_H
#include <stddef.h>
#include <stdint.h>
#include "native407.h"

/* Production cold-start entry for the Garmin 4.07 receiver boot hook. The
 * verified 4.07 boot environment supplies the task/allocator ops, runtime/
 * platform/io vectors, admission gate, calibrated tick rate and hardware
 * entropy source. This module owns the aligned heap, valid table headers,
 * native profile preparation, jr_native407_start invocation and startup
 * result/stage reporting. */
enum { JR_BOOT407_HEAP_SIZE = 0x1800 };
enum { JR_BOOT407_RUNTIME_SLOTS = 8 };
enum { JR_BOOT407_PLATFORM_SLOTS = 13 };
enum { JR_BOOT407_IO_SLOTS = 9 };

struct jr_boot407_table40 {
    uint32_t version, size;
    uintptr_t slots[JR_BOOT407_RUNTIME_SLOTS];
};
struct jr_boot407_table60 {
    uint32_t version, size;
    uintptr_t slots[JR_BOOT407_PLATFORM_SLOTS];
};
struct jr_boot407_table44 {
    uint32_t version, size;
    uintptr_t slots[JR_BOOT407_IO_SLOTS];
};

struct jr_boot407_interface {
    struct jarmin_task_ops tasks;
    struct jarmin_alloc allocator;
    uintptr_t runtime_slots[JR_BOOT407_RUNTIME_SLOTS];
    uintptr_t platform_slots[JR_BOOT407_PLATFORM_SLOTS];
    uintptr_t io_slots[JR_BOOT407_IO_SLOTS];
    j407_native_gate gate;
    jr_native407_entropy entropy;
    void *entropy_ctx;
    uint32_t tick_hz;
    /* Published receiver bridge table handed to rhb_prepare_runtime. */
    const void *bridge;
};

struct jr_boot407_device {
    struct jr_native407 native;
    struct jr_runtime407 runtime;
    struct jr_boot407 boot;
    struct jarmin_task_ops tasks;
    struct jarmin_alloc allocator;
    struct jr_boot407_table40 runtime_table;
    struct jr_boot407_table60 platform_table;
    struct jr_boot407_table44 io_table;
    _Alignas(16) uint8_t heap[JR_BOOT407_HEAP_SIZE];
};

enum jr_boot407_stage {
    JR_BOOT407_STAGE_NONE = 0,
    JR_BOOT407_STAGE_INPUT,
    JR_BOOT407_STAGE_PROFILE,
    JR_BOOT407_STAGE_RUNTIME_PREPARE,
    JR_BOOT407_STAGE_FRONT_OPEN,
    JR_BOOT407_STAGE_BOOT_TABLES,
    JR_BOOT407_STAGE_HEAP,
    JR_BOOT407_STAGE_FRONT_CONFIG,
    JR_BOOT407_STAGE_TASKS,
    JR_BOOT407_STAGE_SCOPE,
    JR_BOOT407_STAGE_ALREADY_READY,
    JR_BOOT407_STAGE_READY,
    JR_BOOT407_STAGE_UNKNOWN
};

struct jr_boot407_status {
    int result;
    int stage;
    const char *stage_name;
};

/* Boot hook cold start. Zeroes the device, builds the aligned heap and boot
 * tables from the verified interface, prepares the native profile and calls
 * jr_native407_start. Returns the startup result (0 or negative -10..-19)
 * and fills status with the last startup stage when status is non-NULL. */
int jr_boot407_cold_start(struct jr_boot407_device *,
                          const struct jr_boot407_interface *,
                          struct jr_front_client *,
                          const struct jr_front_config *,
                          struct jr_boot407_status *);
const char *jr_boot407_stage_name(int stage);
#endif
