#ifndef JR_OEM407_H
#define JR_OEM407_H
#include <stddef.h>
#include <stdint.h>

/* Production OEM state guard for factory Bluetooth, display and rear camera.
 * The initial factory Bluetooth and rear-camera selection are captured at
 * init. While CarPlay (or a disconnected/error fallback) is active, changes
 * to factory Bluetooth are pushed back to the initial state. Returning to
 * OEM restores Bluetooth, rear camera and display together. */
struct jr_oem407_bluetooth {
    int enabled, connected;
    unsigned profile;
};

struct jr_oem407_ops {
    void *ctx;
    int (*bluetooth_get)(void *, struct jr_oem407_bluetooth *);
    int (*bluetooth_set)(void *, const struct jr_oem407_bluetooth *);
    int (*rear_camera_get)(void *, int *);
    int (*rear_camera_set)(void *, int);
    void (*display_restore)(void *);
    /* Optional platform handoff back to the factory radio/Bluetooth audio
     * route. 1 on success, 0 on failure. */
    int (*audio_route_oem)(void *);
    /* Optional monotonic millisecond clock for timed audio-route retries.
     * When present, retry_interval_ms and retry_max must be configured. */
    uint32_t (*time_ms)(void *);
    uint32_t retry_interval_ms;
    unsigned retry_max;
};

enum jr_oem407_stage {
    JR_OEM407_OEM = 0,
    JR_OEM407_CARPLAY = 1,
    JR_OEM407_FALLBACK = 2
};

struct jr_oem407 {
    const struct jr_oem407_ops *ops;
    int active, stage;
    struct jr_oem407_bluetooth initial, current;
    int rear_initial;
    unsigned entries, guards, restores, errors;
    unsigned audio_routes, audio_route_errors;
    int audio_retry_pending, audio_retry_exhausted;
    uint32_t audio_retry_due_ms;
    unsigned audio_retry_attempts;
    unsigned audio_retries, audio_retry_failures, audio_retry_successes;
};

int jr_oem407_init(struct jr_oem407 *, const struct jr_oem407_ops *);
/* Enter CarPlay and enforce the preserved factory Bluetooth state. 1 ok. */
int jr_oem407_carplay(void *);
/* iPhone disconnect or application error: keep guarding Bluetooth while in
 * fallback and never leave it disabled. 1 guarded, 0 otherwise. */
int jr_oem407_disconnected(void *);
/* Re-check and restore factory Bluetooth during CarPlay or fallback. 1 ok,
 * 0 when idle, inactive or the provider failed. */
int jr_oem407_guard(void *);
/* Return to OEM: restore audio routing back to factory radio/BT, rear camera,
 * factory Bluetooth and display to initial. Rear camera and display are still
 * restored when the route or Bluetooth restore fails. */
int jr_oem407_return_oem(void *);
/* Advance the timed retry of the factory audio route after a failed return.
 * Returns 1 once OEM is restored, 0 while waiting/falling back, -1 if idle. */
int jr_oem407_audio_retry_update(void *);
int jr_oem407_stage(const struct jr_oem407 *);
#endif
