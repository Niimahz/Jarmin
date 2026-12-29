#ifndef JR_THERMAL407_H
#define JR_THERMAL407_H
#include <stddef.h>
#include <stdint.h>

/* Production thermal care for the receiver. Temperatures are millidegrees
 * Celsius. The platform supplies temperature and time reads plus the actions
 * for a critical event and the safe-shutdown signal. Warning and critical
 * crossings, and cooling releases with hysteresis, require a configured number
 * of consecutive valid samples. A sensor read failure is treated
 * conservatively as a warning (never as a critical shutdown) until valid
 * samples resume. */
enum jr_thermal407_state {
    JR_THERMAL407_NORMAL = 0,
    JR_THERMAL407_WARNING = 1,
    JR_THERMAL407_CRITICAL = 2
};

enum jr_thermal407_result {
    JR_THERMAL407_OK = 0,
    JR_THERMAL407_ERR_INPUT = -1,
    JR_THERMAL407_ERR_SENSOR = -2
};

struct jr_thermal407_ops {
    void *ctx;
    /* Temperature read: 1 on success with *millic filled, 0 on failure. */
    int (*read_temperature)(void *, int32_t *millic);
    /* Monotonic millisecond clock used to pace samples. */
    uint32_t (*read_time_ms)(void *);
    /* Critical action: fade/mute audio, end CarPlay, restore OEM state.
     * 1 on success. */
    int (*on_critical)(void *);
    /* Emitted once when the critical action has run. */
    void (*safe_shutdown)(void *);
    int32_t warning_millic, critical_millic, hysteresis_millic;
    unsigned confirm_samples;
    uint32_t sample_interval_ms;
};

struct jr_thermal407 {
    const struct jr_thermal407_ops *ops;
    int active, state, fault;
    int have_sample, have_time, shutdown_latched;
    int32_t last_millic;
    uint32_t last_ms;
    int pending_target;
    unsigned pending;
    unsigned samples, sensor_errors, warnings, criticals, recoveries;
    unsigned shutdowns, action_errors;
};

int jr_thermal407_init(struct jr_thermal407 *,
                       const struct jr_thermal407_ops *);
/* Read the clock and temperature once. Returns 1 on a processed sample,
 * 0 when the sample interval has not elapsed, JR_THERMAL407_ERR_SENSOR when
 * the temperature read failed, or JR_THERMAL407_ERR_INPUT when inactive. */
int jr_thermal407_update(struct jr_thermal407 *);
int jr_thermal407_state(const struct jr_thermal407 *);
int jr_thermal407_fault(const struct jr_thermal407 *);
int jr_thermal407_temperature(const struct jr_thermal407 *, int32_t *out);
#endif
