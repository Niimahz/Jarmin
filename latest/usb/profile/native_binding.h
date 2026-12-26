#ifndef J407_NATIVE_BINDING_H
#define J407_NATIVE_BINDING_H
#include "abi.h"
#include "clock_getter.h"
/* Admission must be supplied by verified loader, not by an untrusted caller. */
typedef struct { int (*admit)(void *); void *ctx; } j407_native_gate;
int j407_bind_mutex(j407_abi_mutex *, const j407_native_gate *);
int j407_bind_try(j407_abi_mutex *, const j407_native_gate *);
int j407_bind_unlock(j407_abi_mutex *, const j407_native_gate *);
int j407_bind_clock(j407_native_time *,uint64_t *,const j407_native_gate *);
int j407_bind_wait_ticks(j407_abi_mutex *,uint32_t,const j407_native_gate *);
#endif

