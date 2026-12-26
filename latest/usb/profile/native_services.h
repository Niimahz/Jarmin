#ifndef J407_NATIVE_SERVICES_H
#define J407_NATIVE_SERVICES_H
#include "security.h"
#include "native_binding.h"
/* Loader-owned, immutable for lifetime. No inferred hardware capabilities. */
typedef struct {
 j407_native_gate gate;
 j407_services services;
 uint32_t tick_hz;
 int (*verify_scheduler)(void *);
 int (*verify_entropy)(void *);
} j407_native_profile;
int j407_register_profile(const j407_native_profile *);
int j407_calibrate_ticks(uint32_t delta,uint32_t reference_ms,uint32_t *hz);
#endif

