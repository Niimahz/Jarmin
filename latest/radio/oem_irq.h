#ifndef JR_OEM_IRQ_H
#define JR_OEM_IRQ_H
#include "radio_io.h"
/* Candidate SH register contract from stock receive wrapper. Pin one
 * workspace per exclusive controller. All fields zero on first use.
 * No direct firmware addresses or unverified timing conversions. */
typedef int32_t (*jr_oem_receive)(uint32_t device,uint8_t *buffer,uint32_t *length);
enum jr_count_kind { JR_UNVERIFIED, JR_ACTUAL, JR_REMAINING };
enum jr_memory { JR_UNKNOWN_MEMORY, JR_FIFO_ONLY, JR_DMA_RX };
/* Dedicated pinned allocation. The provider validates mapping, cache
 * granularity, barriers and exclusive use. Reclaim must be retry-safe. */
struct jr_dma_rx {
    uint8_t *buffer;
    size_t span;
    int (*prepare)(void *,uint8_t *,size_t);
    int (*reclaim)(void *,uint8_t *,size_t);
};
struct jr_oem_irq {
    enum jr_memory memory;
    struct jr_dma_rx dma;
    unsigned device_owns;
    jr_oem_receive receive;
    uint32_t generation,device,timeout_ms,length;
    unsigned endpoint,packet;
    enum jr_count_kind kind;
    /* Local only. Zero means controller, DMA and pending notifications
     * for this generation have all been quiesced. Never infer from timeout. */
    int (*confirm_idle)(void *,uint32_t generation,uint32_t device,unsigned endpoint);
    void *controller;
    int blocked;
    int32_t status;
    uint8_t data[JR_CHUNK];
};
/* timeout_ms must describe an already configured and verified OEM wait.
 * On blocked state keep memory pinned until OEM cancellation/drain. */
int jr_oem_irq_read(void *,uint8_t,uint8_t *,size_t,int,size_t *);
int jr_attach_irq(struct jr_lease *,struct jr_oem_irq *);
#endif

