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
/* Microphone capture processing configuration. Levels are linear 16-bit
 * amplitudes. Gains are Q8 (256 = unity). Attack/release times are in
 * milliseconds. */
struct jr_media407_mic_config {
    int32_t gate_threshold, target_level, limiter_threshold;
    uint16_t agc_attack_ms, agc_release_ms;
    uint16_t gate_attack_ms, gate_release_ms;
    uint16_t min_gain_q8, max_gain_q8;
    uint16_t highpass_hz;
};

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
    /* Optional microphone processing configuration provider. 1 supplies a
     * configuration that is validated by media407; 0 or an invalid
     * configuration falls back to safe defaults and increments the error
     * counter. */
    int (*mic_config)(void *, struct jr_media407_mic_config *config);
    /* Output stage mute/gain control. gain is per-mille (1..1000); muted
     * silences the DAC before the sink is stopped. 1 on success. */
    int (*output_control)(void *, int muted, unsigned gain);
    /* Optional platform audio-path reset used for stall recovery. */
    void (*reset_output)(void *);
    /* Optional PCM stall watchdog clock and bounds. */
    uint32_t (*time_ms)(void *);
    uint32_t audio_stall_ms;
    unsigned audio_recovery_limit;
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
    int output_muted, output_configured_muted;
    unsigned initial_gain, current_gain;
    unsigned mutes, unmutes, backend_errors;
    int audio_stall_enabled, audio_stall_watch, audio_stalled;
    uint32_t audio_last_ms, audio_stall_ms;
    unsigned audio_recovery_limit, audio_stall_attempts;
    unsigned audio_stalls, audio_recovery_attempts, audio_recoveries;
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
    int mic_processing;
    struct jr_media407_mic_config mic_cfg;
    unsigned mic_agc_gain_q8, mic_gate_gain_q8;
    unsigned mic_agc_attack_shift, mic_agc_release_shift;
    unsigned mic_gate_attack_shift, mic_gate_release_shift;
    unsigned mic_gated_frames, mic_limited_frames, mic_saturated_frames;
    unsigned mic_filtered_frames, mic_filter_clipped_frames;
    int mic_highpass_active;
    unsigned mic_highpass_hz;
    uint32_t mic_highpass_alpha_q14;
    int32_t mic_hp_x1[8], mic_hp_y1[8];
    unsigned mic_config_errors;
    uint8_t *scratch;
    size_t scratch_size;
};

int jr_media407_init(struct jr_media407 *,
                     const struct jr_media407_ops *);
/* Update PCM byte order and fallback format used when open gets 0/0. */
int jr_media407_configure(struct jr_media407 *, int big_endian,
                          unsigned default_rate, unsigned default_channels);
/* Validate and apply microphone AGC/gate/limiter settings. Returns 1 and keeps
 * the previous configuration when invalid (incrementing the error counter). */
int jr_media407_configure_mic(struct jr_media407 *,
                              const struct jr_media407_mic_config *);
/* Shape validation and safe defaults shared with persistent settings. */
int jr_media407_mic_config_valid(const struct jr_media407_mic_config *);
void jr_media407_default_mic_config(struct jr_media407_mic_config *);
/* Apply persistent output gain (per-mille 1..1000) and mute state. 1 ok. */
int jr_media407_set_output(struct jr_media407 *, unsigned gain, int muted);
/* Bridge media callbacks: open/write/stop PCM16 output. */
int jr_media407_open_pcm16(void *, int rate, int channels);
int jr_media407_write_pcm16(void *, const int16_t *, size_t frames,
                            uint32_t timestamp);
void jr_media407_stop_pcm(void *);
/* Fade down and mute/resume the open PCM output without closing the sink. */
void jr_media407_mute_output(void *);
int jr_media407_unmute_output(void *);
/* Check the open PCM path for a missing-frame stall and run bounded safe
 * reset/mute-unmute recovery. 1 when recovery ran, 0 otherwise, -1 inactive. */
int jr_media407_audio_stall_update(void *);
/* Microphone capture with its own RTP timestamp. */
int jr_media407_mic_start(void *, int rate, int channels, uint32_t timestamp);
int jr_media407_mic_read(void *, int16_t *, size_t cap_frames, size_t *frames,
                         uint32_t *timestamp);
void jr_media407_mic_stop(void *);
int jr_media407_pcm_big_endian(const struct jr_media407 *);
#endif
