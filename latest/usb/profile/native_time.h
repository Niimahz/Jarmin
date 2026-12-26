#include <stdint.h>
/* Explicit calibration required; never assume ticks are milliseconds. */
typedef struct { uint32_t last,hz; uint64_t ms,rem; int initialized; } j407_native_time;
int j407_time_update(j407_native_time *,uint32_t,uint64_t *);

