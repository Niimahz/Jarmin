#ifndef JR_BRIDGE407_H
#define JR_BRIDGE407_H
#include <stddef.h>
#include <stdint.h>
#include "bridge.h"
#include "radio_io.h"

/* Production bridge builder for the 4.07 receiver engine. The platform
 * provider supplies physical USB, NCM/mDNS/identity, display and media
 * callbacks; this module owns the published rhb_bridge_v2 table, USB stream
 * fencing, display/audio ownership and clean shutdown/restore. */
struct jr_bridge407_ops {
    void *ctx;
    const char *state_dir;
    int width, height, fps;
    /* Physical phone stream. open_phone returns 1 on success and fills the
     * phone description and stream callbacks. stream.receive returns 0 on
     * success with *used bytes (0 on timeout) or -1 on failure; stream.send
     * returns 1 only after all bytes were accepted. */
    int (*open_phone)(void *, unsigned, int, struct rhb_phone *,
                      struct jr_device_stream *);
    void (*close_phone)(void *);
    int (*preflight)(void *);
    /* Network and accessory identity provider. */
    struct rhb_net net;
    struct rhb_identity identity;
    /* Video/display and audio/media provider. */
    int (*present_rgb565)(void *, const uint8_t *, unsigned, unsigned);
    int (*open_pcm16)(void *, int, int);
    int (*write_pcm16)(void *, const int16_t *, size_t, uint32_t);
    void (*stop_pcm)(void *);
    int pcm_big_endian;
    int (*ncm_prepare)(void *, const struct rhb_phone *, const char *,
                       struct rhb_ncm *);
    int (*network_mac)(void *, const char *, uint8_t [6]);
    int (*network_ipv6)(void *, const char *, char *, size_t);
    void *(*mdns_start)(void *, const char *, uint16_t,
                        const char *const *, size_t);
    void (*mdns_stop)(void *, void *);
    int (*display_allowed)(void *);
    void (*display_restore)(void *);
    int (*poll)(void *, struct rhb_event *, unsigned);
    void (*state)(void *, unsigned, const char *);
    int (*video_config)(void *, int, int, int, const uint8_t *, size_t);
    int (*video_frame)(void *, const uint8_t *, size_t);
    void (*video_reset)(void *);
    void (*video_flush)(void *);
    int (*audio_config)(void *, int, int, int);
    void (*audio_frame)(void *, const uint8_t *, size_t, uint32_t);
    void (*audio_reset)(void *);
};

struct jr_bridge407;
struct jr_bridge407_usb {
    struct jr_bridge407 *owner;
    struct rhb_phone phone;
    struct jr_device_stream stream;
    int used, fenced;
};

struct jr_bridge407 {
    struct rhb_bridge_v2 table;
    const struct jr_bridge407_ops *ops;
    int active, display_owned, audio_open, media_pcm_open;
    unsigned video_width, video_height, video_fps;
    unsigned audio_rate, audio_channels;
    unsigned media_rate, media_channels;
    unsigned long video_frames, audio_frames, media_frames;
    struct jr_bridge407_usb usb;
};

/* Zero-initialize, validate provider callbacks and publish the table.
 * Returns 0 on success, negative if required inputs are missing. */
int jr_bridge407_init(struct jr_bridge407 *, const struct jr_bridge407_ops *);
const struct rhb_bridge_v1 *jr_bridge407_bridge(const struct jr_bridge407 *);
/* Close any open phone stream, stop media/audio and restore the display.
 * Idempotent; callbacks reject work after shutdown. */
int jr_bridge407_shutdown(struct jr_bridge407 *);
int jr_bridge407_display_owned(const struct jr_bridge407 *);
int jr_bridge407_audio_open(const struct jr_bridge407 *);
int jr_bridge407_pcm_open(const struct jr_bridge407 *);
int jr_bridge407_usb_open(const struct jr_bridge407 *);
int jr_bridge407_usb_fenced(const struct jr_bridge407 *);
#endif
