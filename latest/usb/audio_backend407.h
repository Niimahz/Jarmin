#ifndef JR_AUDIO_BACKEND407_H
#define JR_AUDIO_BACKEND407_H
#include <stddef.h>
#include <stdint.h>
#include "media407.h"
#include "oem407.h"

/* Production RHB audio, microphone, factory Bluetooth and rear-camera
 * backend. Hardware addresses/register layouts are supplied by the board
 * provider; this module implements PCM/microphone sequencing, output register
 * gain/mute with pop-free open/close and OEM routing, register-based factory
 * Bluetooth/rear-camera state preservation and restore, and timing/error
 * counters. No hardware address or codec is guessed. */
struct jr_audio_backend407_config {
    void *ctx;
    int (*read32)(void *, uint32_t address, uint32_t *value);
    int (*write32)(void *, uint32_t address, uint32_t value);
    uint32_t (*time_ms)(void *);
    /* Board PCM/microphone hooks. PCM bytes are wire-order after media407. */
    int (*pcm_start)(void *, int rate, int channels, int big_endian);
    int (*pcm_write)(void *, const uint8_t *bytes, size_t length);
    void (*pcm_stop)(void *);
    int (*mic_start)(void *, int rate, int channels, int big_endian);
    int (*mic_read)(void *, uint8_t *bytes, size_t cap_frames,
                    size_t *frames);
    void (*mic_stop)(void *);
    void (*reset_device)(void *);
    void (*display_restore)(void *);
    /* Output gain/mute register fields. */
    uint32_t output_reg, output_gain_mask;
    unsigned output_gain_shift;
    uint32_t output_gain_max;
    uint32_t output_mute_mask, output_mute_value;
    /* Audio route register field (CarPlay vs factory OEM route). */
    uint32_t route_reg, route_mask;
    uint32_t route_carplay_value, route_oem_value;
    /* Factory Bluetooth state register fields. */
    uint32_t bt_enabled_reg, bt_enabled_mask;
    uint32_t bt_connected_reg, bt_connected_mask;
    uint32_t bt_profile_reg, bt_profile_mask;
    unsigned bt_profile_shift;
    /* Rear camera selection register field. */
    uint32_t rear_reg, rear_mask;
    uint32_t rear_active_value, rear_inactive_value;
    /* Media configuration. */
    unsigned initial_gain;
    int pcm_big_endian;
    uint8_t *pcm_scratch;
    size_t pcm_scratch_size;
    int mic_config_configured;
    struct jr_media407_mic_config mic_config;
    uint32_t audio_stall_ms;
    unsigned audio_recovery_limit;
    uint32_t oem_retry_interval_ms;
    unsigned oem_retry_max;
};

struct jr_audio_backend407_stats {
    uint32_t pcm_opens, pcm_closes, pcm_packets, pcm_bytes, pcm_errors;
    uint32_t pcm_start_errors, pcm_write_errors;
    uint32_t output_writes, output_errors;
    uint32_t route_switches, route_errors;
    uint32_t audio_routes;
    uint32_t mic_opens, mic_closes, mic_reads, mic_frames, mic_errors;
    uint32_t bt_reads, bt_writes, bt_errors;
    uint32_t rear_reads, rear_writes, rear_errors;
    uint32_t resets, display_restores;
    uint32_t last_pcm_write_ms, max_pcm_write_ms, total_pcm_write_ms;
};

struct jr_audio_backend407 {
    struct jr_audio_backend407_config cfg;
    struct jr_media407_ops media_ops;
    struct jr_oem407_ops oem_ops;
    int initialized, active;
    int pcm_open, mic_open, pcm_muted;
    int route_carplay, route_oem;
    unsigned pcm_rate, pcm_channels;
    unsigned mic_rate, mic_channels;
    unsigned current_gain;
    struct jr_audio_backend407_stats stats;
};

int jr_audio_backend407_init(struct jr_audio_backend407 *,
                             const struct jr_audio_backend407_config *);
const struct jr_media407_ops *jr_audio_backend407_media_ops(
    struct jr_audio_backend407 *);
const struct jr_oem407_ops *jr_audio_backend407_oem_ops(
    struct jr_audio_backend407 *);
const struct jr_audio_backend407_stats *jr_audio_backend407_stats(
    const struct jr_audio_backend407 *);
int jr_audio_backend407_active(const struct jr_audio_backend407 *);
/* Mute and stop any open PCM/microphone path and reject later callbacks. */
void jr_audio_backend407_shutdown(struct jr_audio_backend407 *);
#endif
