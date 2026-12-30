#ifndef JR_PROVIDER407_H
#define JR_PROVIDER407_H
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include "boot407.h"

/* Production Garmin 4.07 boot/RTOS/memory/entropy provider.
 *
 * Every platform callback is a real function in this module. Production
 * defaults bind the verified 4.07 services:
 *   - current task identity at 0x81135f18 (4.07 scheduler current task)
 *   - task creation descriptor entry at 0x801af711 (Thumb entry 0x801af710)
 *   - hardware tick getter at 0x801b06f1 (Thumb)
 *   - stock mutex take/acquire/release, semaphore init/take/close
 *   - RNG register window 0x480a0000 (data) / 0x480a0004 (status)
 * The existing integrated provider object remains responsible for the native
 * profile, scope, arena, runtime/platform/io validation and front runtime.
 * Boot call sites supply the measured reference tick interval; the frequency
 * is computed with j407_calibrate_ticks() instead of assuming 1000 Hz. */
enum {
    JR_PROVIDER407_TASKS = 4,
    JR_PROVIDER407_TASK_STACK = 0x2000,
    JR_PROVIDER407_ALLOC_ARENA = 0x800,
    JR_PROVIDER407_MUTEX_POOL = 16,
    JR_PROVIDER407_CV_POOL = 8,
    JR_PROVIDER407_SEM_WORDS = 8
};

enum jr_provider407_error {
    JR_PROVIDER407_OK = 0,
    JR_PROVIDER407_ERR_INPUT = -30,
    JR_PROVIDER407_ERR_STATE = -31,
    JR_PROVIDER407_ERR_CLOCK = -32,
    JR_PROVIDER407_ERR_ENTROPY = -33,
    JR_PROVIDER407_ERR_TASK = -34,
    JR_PROVIDER407_ERR_ALLOC = -35
};

enum {
    JR_PROVIDER407_RNG_DATA = 0x480a0000u,
    JR_PROVIDER407_RNG_STATUS = 0x480a0004u
};

struct jr_provider407_rng_hw {
    void *ctx;
    int (*check1)(void *);
    int (*check2)(void *);
    int (*check3)(void *);
    int (*read32)(void *, uint32_t, uint32_t *);
    void (*delay)(void *);
};

struct jr_provider407_rng_driver {
    void *ctx;
    int (*qualified)(void *);
    int (*read32)(void *, uint32_t, uint32_t *);
    void (*delay)(void *);
    uint32_t last;
    uint32_t have_last;
    uint32_t failed;
};

struct jr_provider407_task {
    int used;
    int finished;
    void *stack_base;
    uint32_t stack_words;
    uintptr_t handle;
    struct jr_provider407 *owner;
    uint32_t (*fn)(void *);
    void *arg;
    uint32_t semaphore[JR_PROVIDER407_SEM_WORDS];
    _Alignas(8) uint8_t stack[JR_PROVIDER407_TASK_STACK];
};

struct jr_provider407_mutex {
    j407_abi_mutex mutex;
    int used;
};

struct jr_provider407_cv {
    uint32_t semaphore[JR_PROVIDER407_SEM_WORDS];
    atomic_uint waiters;
    int used;
};

struct jr_provider407_boot_input {
    /* Tick delta observed over reference_ms using an independent reference. */
    uint32_t reference_ticks;
    uint32_t reference_ms;
    /* Optional overrides; NULL selects the verified 4.07 services. */
    uint32_t (*tick_getter)(void);
    uintptr_t (*current_task)(void);
    int (*create_task)(const uintptr_t descriptor[6], uintptr_t *handle);
};

struct jr_provider407 {
    struct jr_boot407_device device;
    struct jr_boot407_interface interface;
    struct jr_provider407_task tasks[JR_PROVIDER407_TASKS];
    struct jr_provider407_mutex mutexes[JR_PROVIDER407_MUTEX_POOL];
    struct jr_provider407_cv conditions[JR_PROVIDER407_CV_POOL];
    struct jr_provider407_rng_hw rng_hw;
    struct jr_provider407_rng_driver rng_driver;
    j407_native_time time;
    uint32_t tick_hz;
    uintptr_t boot_task;
    int active;
    int ready;
    int exited;
    volatile uint32_t *rng_data;
    volatile uint32_t *rng_status;
    atomic_uint alloc_lock;
    _Alignas(16) uint8_t alloc_arena[JR_PROVIDER407_ALLOC_ARENA];
    uint32_t (*tick_getter)(void);
    uintptr_t (*current_task)(void);
    int (*create_task_fn)(const uintptr_t descriptor[6], uintptr_t *handle);
    void (*sem_init_fn)(void *, uint32_t);
    int (*sem_take_fn)(void *, uint32_t);
    void (*sem_close_fn)(void *);
    int (*mutex_take_fn)(j407_abi_mutex *);
};

/* Bind the 4.07 services, allocator and boot interface without running the
 * receiver cold start. This lets assembly407 consume the same boot interface
 * instead of duplicating the provider setup. Returns 0 when ready or
 * JR_PROVIDER407_ERR_*. */
int jr_provider407_prepare(struct jr_provider407 *,
                           const struct jr_provider407_boot_input *,
                           struct jr_boot407_status *);
/* Boot interface built by jr_provider407_prepare; valid until shutdown. */
const struct jr_boot407_interface *jr_provider407_interface(
    const struct jr_provider407 *);
/* Firmware cold-start call site. The Garmin 4.07 boot hook calls this with the
 * real front carrier client/config and its measured reference interval. The
 * function zeroes the provider state, binds RNG and task services, calibrates
 * tick_hz, fills all three verified tables and runs jr_boot407_cold_start.
 * Returns 0 when ready, -10..-19 from startup, or JR_PROVIDER407_ERR_*. */
int jr_provider407_boot(struct jr_provider407 *,
                        const struct jr_provider407_boot_input *,
                        struct jr_front_client *,
                        const struct jr_front_config *,
                        struct jr_boot407_status *);
void jr_provider407_shutdown(struct jr_provider407 *);
int jr_provider407_ready(const struct jr_provider407 *);
uint32_t jr_provider407_tick_hz(const struct jr_provider407 *);
#endif
