#ifndef JR_BULK_H
#define JR_BULK_H
#include "radio_io.h"
/* Synchronous provider. Completion or cancellation must be drained on return.
 * No DMA to caller storage. A failed batch requires a fresh attachment. */
/* ABI 2. A serialized adapter must capture the key with the submitted
 * descriptor, then recover it from the completed descriptor. Never stamp
 * an untagged result with the current key. Keep descriptors and staging
 * storage pinned until all callbacks/DMA stop. No generation reuse while
 * any old producer can still publish. */
struct jr_bulk_result {uint32_t generation,serial,endpoint,drained;};
typedef int (*jr_fifo_fn)(uint32_t,uint8_t,uint8_t*,size_t,int,size_t*,uint32_t,struct jr_bulk_result*);
struct jr_bulk {
    struct jr_lease *lease;
    uint32_t generation;
    jr_fifo_fn transfer;
    int busy,failed;
    uint32_t serial;
    _Alignas(4) uint8_t buf[JR_CHUNK];
};
int jr_bulk_write(void*,uint8_t,void*,size_t,size_t*);
int jr_bulk_read(void*,uint8_t,void*,size_t,int,size_t*);
/* Translate only the tested CPU0 bulk callback profile, after drain. */
int jr_bulk_completion(uint8_t,unsigned,uint32_t,uint32_t,size_t,size_t *);
#endif

