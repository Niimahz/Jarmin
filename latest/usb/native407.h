#ifndef JR_NATIVE407_H
#define JR_NATIVE407_H
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include "profile/native_services.h"
#include "start407.h"

/* Production Garmin 4.07 native RTOS bindings. The receiver profile is backed
 * by the stock 4.07 scheduler primitives used by the recovered native binding
 * layer (task identity, mutex init/try/unlock/take and counting semaphores).
 * The loader supplies the admission gate, calibrated tick rate and a genuine
 * hardware entropy source; no timer or PRNG fallback is allowed here. */
enum { JR_NATIVE407_MUTEX_POOL=16, JR_NATIVE407_CV_POOL=8 };
typedef int (*jr_native407_entropy)(void *, uint8_t *, size_t);

struct jr_native407_mutex {
    j407_abi_mutex mutex;
    int used;
};

struct jr_native407_cv {
    uint32_t semaphore[8];
    atomic_uint waiters;
    int used;
};

struct jr_native407 {
    j407_native_profile profile;
    j407_native_gate gate;
    jr_native407_entropy entropy;
    void *entropy_ctx;
    int prepared;
    j407_abi_mutex anchor;
    struct jr_native407_mutex mutexes[JR_NATIVE407_MUTEX_POOL];
    struct jr_native407_cv conditions[JR_NATIVE407_CV_POOL];
};

/* Serialized cold start. Builds the 4.07 service table and binds the anchor
 * mutex/task identity. Returns 0 on success, negative on invalid inputs or a
 * failed stock scheduling round trip. */
int jr_native407_prepare(struct jr_native407 *, j407_native_gate,
                         jr_native407_entropy, void *, uint32_t tick_hz);
/* Hands the prepared profile to jr_start407, which installs it with the
 * provider and opens the pinned front carrier. Returns jr_start407's result. */
int jr_native407_start(struct jr_native407 *, const struct jr_boot407 *,
                       struct jr_front_client *, const struct jr_front_config *);
#endif
