#ifndef J407_NATIVE_WAIT_H
#define J407_NATIVE_WAIT_H
#include "native_zero.h"
/* Experimental finite relative stock ticks; no assumed tick frequency.
 * Caller must verify scheduler admission, task context and timeout ABI. */
int j407_native_wait_ticks(j407_abi_mutex *,j407_stock_wait_fn,uint32_t);
#endif

