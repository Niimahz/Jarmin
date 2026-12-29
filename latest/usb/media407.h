#ifndef JR_MEDIA407_H
#define JR_MEDIA407_H
#include <stddef.h>
#include <stdint.h>

/* Production PCM output and microphone capture path for the receiver.
 * Audio output converts host-order 16-bit samples into the configured
 * hardware byte order before writing, tracks RTP timestamps across packets
 * and rejects late or duplicate packets. Microphone capture reads wire-order
 * samples, converts them to host order and advances an RTP timestamp by the
 * captured frames. */
struct jr_media407_ops {
    void *ctx;
    /* PCM output sink. sink_write receives converted wire-order bytes. */
    int (*sink_open)(void *, int rate, int channels, int big_endian);
    int (*sink_write)(void *, const uint8_t *, size_t frames,
                      uint32_t timestamp);
    void (*sink_close)(void *);
    /* Microphone source. mic_read returns 1 on success with *frames filled
     * from raw wire-order bytes, 0 on failure. */
    int (*mic_open)(void *, int rate, int channels, int big_endian);
    int (*mic_read)(void *, uint8_t *, size_t cap_frames, size_t *frames);
    void (*mic_close)(void *);
    /* Output stage mute/gain control. gain is per-mille (1..1000); muted
     * silences the DAC before the sink is stopped. 1 on success. */
    int (*output_control)(void *, int muted, unsigned gain);
    unsigned initial_gain;
    /* 1 when the hardware PCM path uses big-endian 16-bit samples. */
    int pcm_big_endian;
    uint8_t *pcm_scratch;
    size_t pcm_scratch_size;
};

struct jr_media407 {
    const struct jr_media407_ops *ops;
    int active, pcm_open, mic_open;
    int pcm_big_endian;
    int output_muted;
    unsigned initial_gain, current_gain;
    unsigned mutes, unmutes, backend_errors;
    unsigned default_rate, default_channels;
    unsigned rate, channels;
    uint32_t expected_ts;
    int have_ts;
    unsigned pcm_packets, pcm_frames;
    unsigned rtp_late, rtp_gaps;
    uint32_t rtp_gap_frames;
    unsigned pcm_errors;
    unsigned mic_rate, mic_channels;
    uint32_t mic_ts;
    unsigned mic_packets, mic_frames;
    unsigned mic_errors;
    uint8_t *scratch;
    size_t scratch_size;
};

int jr_media407_init(struct jr_media407 *,
                     const struct jr_media407_ops *);
/* Update PCM byte order and fallback format used when open gets 0/0. */
int jr_media407_configure(struct jr_media407 *, int big_endian,
                          unsigned default_rate, unsigned default_channels);
/* Bridge media callbacks: open/write/stop PCM16 output. */
int jr_media407_open_pcm16(void *, int rate, int channels);
int jr_media407_write_pcm16(void *, const int16_t *, size_t frames,
                            uint32_t timestamp);
void jr_media407_stop_pcm(void *);
/* Fade down and mute/resume the open PCM output without closing the sink. */
void jr_media407_mute_output(void *);
int jr_media407_unmute_output(void *);
/* Microphone capture with its own RTP timestamp. */
int jr_media407_mic_start(void *, int rate, int channels, uint32_t timestamp);
int jr_media407_mic_read(void *, int16_t *, size_t cap_frames, size_t *frames,
                         uint32_t *timestamp);
void jr_media407_mic_stop(void *);
int jr_media407_pcm_big_endian(const struct jr_media407 *);
#endif
