#ifndef J407_ABI_H
#define J407_ABI_H
#include <stdint.h>
#include <stddef.h>
typedef struct { uint32_t words[6]; } j407_stock_mutex;
typedef struct { void (*init)(j407_stock_mutex*); int (*try_lock)(j407_stock_mutex*); void (*unlock)(j407_stock_mutex*); uintptr_t (*task)(void); } j407_stock_ops;
typedef struct { j407_stock_mutex raw; const j407_stock_ops *ops; } j407_abi_mutex;
int j407_abi_init(j407_abi_mutex*,const j407_stock_ops*);
int j407_abi_try(j407_abi_mutex*);
int j407_abi_unlock(j407_abi_mutex*);
int j407_abi_wait(j407_abi_mutex*,unsigned,void (*)(void*),void*);
#endif

