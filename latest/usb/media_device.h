#ifndef RHB_MEDIA_DEVICE_H
#define RHB_MEDIA_DEVICE_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed synchronous buffers. The device must atomically check ownership at
 * presentation, discard queued data on restore/stop, and implement RTP timing. */
struct rhb_media_device {
    void *ctx;
    int (*present_rgb565)(void *,const uint8_t *,unsigned,unsigned);
    int (*open_pcm16)(void *,int rate,int channels);
    int (*write_pcm16)(void *,const int16_t *,size_t frames,uint32_t timestamp);
    void (*stop_pcm)(void *);
    int pcm_big_endian; /* 0 LE, 1 BE. Set only for a confirmed 16-bit source. */
};
#endif

