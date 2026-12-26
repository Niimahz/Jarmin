#ifndef JR_START407_H
#define JR_START407_H
#include "profile/native_services.h"
#include "front_client.h"
struct jarmin_task_ops {
 void *ctx;
 void *(*create)(void*,const char*,uint32_t(*)(void*),void*,uint8_t,uint32_t);
 int (*wait)(void*,void*,uint32_t*,uint32_t);
 void (*destroy_finished)(void*,void*);
 void *(*current)(void*);
};
struct jarmin_alloc {void *ctx;void *(*alloc)(void*,size_t);void (*free)(void*,void*);};
struct jr_runtime407 {
 uint32_t version,size;
 const void *runtime,*platform,*io;
 void *heap;
 size_t heap_size;
 const void *bridge;
};
struct jr_boot407 {
 uint32_t version,size;
 const struct jr_runtime407 *runtime;
 const struct jarmin_task_ops *tasks;
 const struct jarmin_alloc *allocator;
};
int jr_start407(const j407_native_profile *,const struct jr_boot407 *,struct jr_front_client *,const struct jr_front_config *);
#endif

