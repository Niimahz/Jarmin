#include "native_time.h"
typedef uint32_t (*j407_tick_getter)(void);
int j407_clock_sample(j407_native_time *,j407_tick_getter,uint64_t *);

