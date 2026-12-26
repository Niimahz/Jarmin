#include "abi.h"
/* LAB only: caller supplies verified Thumb entry and stock task callback. */
typedef int (*j407_stock_wait_fn)(j407_stock_mutex*,uint32_t,void*,uint32_t);
int j407_native_zero(j407_abi_mutex*,j407_stock_wait_fn);

