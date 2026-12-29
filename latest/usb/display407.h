#ifndef JR_DISPLAY407_H
#define JR_DISPLAY407_H
#include <stddef.h>
#include <stdint.h>
#include "bridge.h"

/* Production video and touch path for the Garmin receiver. H.264 Annex-B
 * NAL units are parsed into access units, decoded to RGB565 and presented
 * only while display ownership is current; restore/flush discards pending
 * access-unit and touch queue data. Raw touch samples are calibrated into
 * normalized rhb_event coordinates and phase transitions. */
enum {
    JR_DISPLAY407_TOUCH_KIND = 1,
    JR_DISPLAY407_PHASE_DOWN = 1,
    JR_DISPLAY407_PHASE_MOVE = 2,
    JR_DISPLAY407_PHASE_UP = 3
};
enum { JR_DISPLAY407_TOUCH_QUEUE = 8 };
enum {
    JR_DISPLAY407_IDLE_AWAKE = 0,
    JR_DISPLAY407_IDLE_DIMMED = 1,
    JR_DISPLAY407_IDLE_OFF = 2
};

struct jr_display407_ops {
    void *ctx;
    int (*display_allowed)(void *);
    void (*display_restore)(void *);
    /* Decode one Annex-B access unit into a borrowed RGB565 buffer. 1 ok. */
    int (*decode)(void *, const uint8_t *, size_t, unsigned, unsigned,
                  const uint8_t **, unsigned *, unsigned *);
    int (*present_rgb565)(void *, const uint8_t *, unsigned, unsigned);
    /* 1 sample, 0 no sample, -1 error. */
    int (*touch_read)(void *, uint16_t *, uint16_t *, int *);
    uint16_t touch_x_min, touch_x_max;
    uint16_t touch_y_min, touch_y_max;
    int swap_xy, invert_x, invert_y;
    void (*reset)(void *);
    void (*flush)(void *);
    uint8_t *au_scratch;
    size_t au_scratch_size;
    /* Optional LCD idle sleep manager. Backlight levels are per-mille
     * (1..1000) and time_ms is the platform millisecond clock. */
    int (*backlight)(void *, unsigned level);
    uint32_t (*time_ms)(void *);
    unsigned backlight_normal, backlight_dim;
    uint32_t idle_dim_ms, idle_off_ms;
    /* Optional ambient light callback (0..1000) and automatic brightness
     * range in per-mille. */
    int (*ambient_read)(void *, unsigned *level);
    unsigned ambient_min, ambient_max;
    /* Optional video frame stall watchdog. Requires time_ms and a positive
     * video_stall_ms/video_recovery_limit pair; without time_ms it stays off. */
    uint32_t video_stall_ms;
    unsigned video_recovery_limit;
};

struct jr_display407 {
    const struct jr_display407_ops *ops;
    int active, display_owned;
    uint16_t touch_x_min, touch_x_max;
    uint16_t touch_y_min, touch_y_max;
    int swap_xy, invert_x, invert_y;
    unsigned width, height, fps;
    uint32_t generation;
    uint8_t *scratch;
    size_t scratch_capacity, pending_len;
    int pending_vcl;
    struct rhb_event touch_queue[JR_DISPLAY407_TOUCH_QUEUE];
    unsigned touch_head, touch_count;
    int touch_down;
    uint32_t touch_last_x, touch_last_y;
    unsigned frames_presented, frames_dropped, flush_count;
    unsigned touch_events, touches_dropped;
    int idle_enabled, idle_state, idle_inhibited;
    unsigned backlight_level, backlight_normal, backlight_dim;
    uint32_t last_activity_ms, idle_dim_ms, idle_off_ms;
    unsigned backlight_writes, backlight_errors;
    unsigned dim_count, off_count, wake_count;
    int ambient_enabled;
    unsigned ambient_min, ambient_max;
    unsigned ambient_reads, ambient_errors;
    int video_stall_enabled, video_stall_watch, video_stalled;
    uint32_t video_last_ms, video_stall_ms;
    unsigned video_recovery_limit, video_stall_attempts;
    unsigned video_stalls, video_recovery_attempts, video_recoveries;
};

int jr_display407_init(struct jr_display407 *,
                       const struct jr_display407_ops *);
int jr_display407_calibrate(struct jr_display407 *, uint16_t x_min,
                            uint16_t x_max, uint16_t y_min, uint16_t y_max,
                            int swap_xy, int invert_x, int invert_y);
int jr_display407_display_allowed(void *);
void jr_display407_display_restore(void *);
int jr_display407_video_config(void *, int, int, int, const uint8_t *,
                               size_t);
int jr_display407_video_frame(void *, const uint8_t *, size_t);
void jr_display407_video_reset(void *);
void jr_display407_video_flush(void *);
int jr_display407_poll(void *, struct rhb_event *, unsigned);
/* Advance LCD idle dimming/off timing, apply an inhibit for calibration and
 * wake immediately on touch/key/session activity. */
int jr_display407_idle_update(struct jr_display407 *);
int jr_display407_idle_state(const struct jr_display407 *);
int jr_display407_idle_inhibit(struct jr_display407 *, int inhibit);
int jr_display407_idle_wake(struct jr_display407 *);
/* Validate and apply LCD backlight, idle timing and ambient brightness range.
 * The new configuration is kept when valid; an owned, uninhibited display
 * refreshes its current backlight immediately. */
int jr_display407_configure_power(struct jr_display407 *, unsigned normal,
                                  unsigned dim, uint32_t idle_dim_ms,
                                  uint32_t idle_off_ms, unsigned ambient_min,
                                  unsigned ambient_max);
int jr_display407_idle_config_valid(unsigned normal, unsigned dim,
                                    uint32_t idle_dim_ms,
                                    uint32_t idle_off_ms);
int jr_display407_ambient_config_valid(unsigned ambient_min,
                                       unsigned ambient_max);
int jr_display407_set_ambient_range(struct jr_display407 *, unsigned min,
                                    unsigned max);
/* Check the CarPlay video stream for a missing-frame stall and run bounded
 * video reset/flush recovery attempts. Returns 1 when a recovery was run,
 * 0 when waiting/disabled/healthy or after the attempt cap, -1 if inactive. */
int jr_display407_video_stall_update(struct jr_display407 *);
#endif
