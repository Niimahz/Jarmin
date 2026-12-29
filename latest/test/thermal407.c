#include "../usb/thermal407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int32_t temp;
    int temp_fail;
    uint32_t now;
    int read_calls, time_calls, critical_calls, shutdown_calls;
    int critical_result;
};

static struct fake f;
static struct jr_thermal407 thermal;
static struct jr_thermal407_ops ops;

static int read_temperature(void *ctx, int32_t *millic)
{
    assert(ctx == &f && millic);
    f.read_calls++;
    if (f.temp_fail) return 0;
    *millic = f.temp;
    return 1;
}

static uint32_t read_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.time_calls++;
    return f.now;
}

static int on_critical(void *ctx)
{
    assert(ctx == &f);
    f.critical_calls++;
    return f.critical_result;
}

static void safe_shutdown(void *ctx)
{
    assert(ctx == &f);
    f.shutdown_calls++;
}

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    memset(&ops, 0, sizeof ops);
    ops.ctx = &f;
    ops.read_temperature = read_temperature;
    ops.read_time_ms = read_time_ms;
    ops.on_critical = on_critical;
    ops.safe_shutdown = safe_shutdown;
    ops.warning_millic = 40000;
    ops.critical_millic = 70000;
    ops.hysteresis_millic = 5000;
    ops.confirm_samples = 2;
    ops.sample_interval_ms = 0;
    f.critical_result = 1;
}

static int update_at(int32_t temp, uint32_t now)
{
    f.temp = temp;
    f.now = now;
    return jr_thermal407_update(&thermal);
}

static void test_init_and_validation(void)
{
    reset_env();
    assert(jr_thermal407_init(NULL, &ops) == JR_THERMAL407_ERR_INPUT);
    assert(jr_thermal407_init(&thermal, NULL) == JR_THERMAL407_ERR_INPUT);
    struct jr_thermal407_ops bad = ops;
    bad.read_temperature = NULL;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.read_time_ms = NULL;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.on_critical = NULL;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.safe_shutdown = NULL;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.warning_millic = 0;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.critical_millic = bad.warning_millic;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.hysteresis_millic = 0;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.hysteresis_millic = 30000;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.confirm_samples = 0;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);
    bad = ops;
    bad.confirm_samples = 33;
    assert(jr_thermal407_init(&thermal, &bad) == JR_THERMAL407_ERR_INPUT);

    assert(jr_thermal407_init(&thermal, &ops) == JR_THERMAL407_OK);
    assert(jr_thermal407_state(NULL) == JR_THERMAL407_NORMAL);
    assert(jr_thermal407_fault(NULL) == 0);
    int32_t out = 0;
    assert(jr_thermal407_temperature(NULL, &out) == 0);
    assert(jr_thermal407_temperature(&thermal, &out) == 0);
    assert(jr_thermal407_update(NULL) == JR_THERMAL407_ERR_INPUT);
}

static void test_normal_warning_critical_hysteresis(void)
{
    reset_env();
    assert(jr_thermal407_init(&thermal, &ops) == JR_THERMAL407_OK);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);

    assert(update_at(30000, 100) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);
    int32_t temp = 0;
    assert(jr_thermal407_temperature(&thermal, &temp) == 1 && temp == 30000);
    assert(f.critical_calls == 0 && f.shutdown_calls == 0);

    /* Warning crossing needs two consecutive samples; a dip resets it. */
    assert(update_at(40000, 200) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);
    assert(update_at(39999, 300) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);
    assert(update_at(40000, 400) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);
    assert(update_at(45000, 500) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(thermal.warnings == 1 && thermal.criticals == 0);
    assert(f.critical_calls == 0 && f.shutdown_calls == 0);

    /* Critical crossing also needs confirmation and resets on a dip. */
    assert(update_at(70000, 600) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(update_at(69000, 700) == 1);
    assert(update_at(70000, 800) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(update_at(70000, 900) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(thermal.criticals == 1 && f.critical_calls == 1 &&
           f.shutdown_calls == 1 && thermal.shutdowns == 1);

    /* Hysteresis: at 66 C stays critical (above critical - 5 C). */
    assert(update_at(66000, 1000) == 1);
    assert(update_at(66000, 1100) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(thermal.recoveries == 0);
    /* Cooling to critical - hysteresis releases to warning after confirm. */
    assert(update_at(65000, 1200) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(update_at(65000, 1300) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(thermal.recoveries == 1);
    /* Between warning release and warning threshold stays in warning. */
    assert(update_at(39000, 1400) == 1);
    assert(update_at(39000, 1500) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(update_at(35000, 1600) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(update_at(35000, 1700) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);
    assert(thermal.recoveries == 2);
    assert(update_at(39999, 1800) == 1);
    assert(update_at(39999, 1900) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);

    /* Re-entering critical keeps the shutdown signal single-shot. */
    assert(update_at(70000, 2000) == 1);
    assert(update_at(70000, 2100) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(thermal.criticals == 2 && f.critical_calls == 1 &&
           f.shutdown_calls == 1 && thermal.shutdowns == 1);
}

static void test_interval_and_sensor_error(void)
{
    reset_env();
    ops.sample_interval_ms = 1000;
    assert(jr_thermal407_init(&thermal, &ops) == JR_THERMAL407_OK);
    assert(update_at(30000, 5000) == 1);
    assert(update_at(70000, 5500) == 0);
    assert(update_at(70000, 5999) == 0);
    assert(thermal.samples == 1 && f.critical_calls == 0);
    assert(update_at(70000, 6000) == 1);
    assert(thermal.samples == 2 && jr_thermal407_state(&thermal) ==
           JR_THERMAL407_NORMAL);
    assert(update_at(70000, 7000) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(f.critical_calls == 1 && f.shutdown_calls == 1);

    /* Sensor failure in normal: cautious warning, no shutdown, fault set. */
    reset_env();
    f.temp_fail = 1;
    assert(jr_thermal407_init(&thermal, &ops) == JR_THERMAL407_OK);
    assert(jr_thermal407_update(&thermal) == JR_THERMAL407_ERR_SENSOR);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(jr_thermal407_fault(&thermal) == 1);
    assert(thermal.sensor_errors == 1 && thermal.samples == 0);
    assert(f.critical_calls == 0 && f.shutdown_calls == 0);
    assert(jr_thermal407_update(&thermal) == JR_THERMAL407_ERR_SENSOR);
    assert(thermal.sensor_errors == 2 && jr_thermal407_state(&thermal) ==
           JR_THERMAL407_WARNING);
    f.temp_fail = 0;
    assert(update_at(30000, 10) == 1);
    assert(jr_thermal407_fault(&thermal) == 0);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_WARNING);
    assert(update_at(30000, 20) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_NORMAL);

    /* Sensor failure while critical keeps critical and never re-signals. */
    assert(update_at(70000, 30) == 1);
    assert(update_at(70000, 40) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(f.critical_calls == 1 && f.shutdown_calls == 1);
    f.temp_fail = 1;
    assert(jr_thermal407_update(&thermal) == JR_THERMAL407_ERR_SENSOR);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(jr_thermal407_fault(&thermal) == 1);
    assert(f.critical_calls == 1 && f.shutdown_calls == 1);

    /* A failed critical action still emits the safe-shutdown signal. */
    reset_env();
    f.critical_result = 0;
    assert(jr_thermal407_init(&thermal, &ops) == JR_THERMAL407_OK);
    assert(update_at(70000, 0) == 1);
    assert(update_at(70000, 1) == 1);
    assert(jr_thermal407_state(&thermal) == JR_THERMAL407_CRITICAL);
    assert(f.critical_calls == 1 && f.shutdown_calls == 1);
    assert(thermal.action_errors == 1 && thermal.shutdowns == 1);
}

int main(void)
{
    test_init_and_validation();
    test_normal_warning_critical_hysteresis();
    test_interval_and_sensor_error();
    puts("PASS thermal407: thresholds, confirmation, hysteresis, sensor fault "
         "conservatism and single safe-shutdown signal");
    return 0;
}
