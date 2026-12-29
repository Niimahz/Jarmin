#include "../usb/volkey407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int mask;
    int read_error, invalid_mask;
    int get_fail, apply_fail;
    unsigned gain;
    int muted;
    int read_calls, get_calls, apply_calls;
    unsigned apply_gain;
    int apply_muted;
};

static struct fake f;
static struct jr_volkey407 keys;
static struct jr_volkey407_ops ops;

static int read_keys(void *ctx)
{
    assert(ctx == &f);
    f.read_calls++;
    if (f.read_error) return -1;
    if (f.invalid_mask) return 8;
    return f.mask;
}

static int get_output(void *ctx, unsigned *gain, int *muted)
{
    assert(ctx == &f && gain && muted);
    f.get_calls++;
    if (f.get_fail) return 0;
    *gain = f.gain;
    *muted = f.muted;
    return 1;
}

static int apply_output(void *ctx, unsigned gain, int muted)
{
    assert(ctx == &f);
    f.apply_calls++;
    if (f.apply_fail) return 0;
    f.gain = gain;
    f.muted = muted;
    f.apply_gain = gain;
    f.apply_muted = muted;
    return 1;
}

static void setup(void)
{
    memset(&f, 0, sizeof f);
    memset(&ops, 0, sizeof ops);
    memset(&keys, 0, sizeof keys);
    f.gain = 800;
    ops.ctx = &f;
    ops.read_keys = read_keys;
    ops.get_output = get_output;
    ops.apply_output = apply_output;
    ops.debounce_ms = 30;
    ops.step = 200;
    ops.min_gain = 100;
    ops.max_gain = 900;
    assert(jr_volkey407_init(&keys, &ops) == 0);
}

static int sample_time(int mask, uint32_t now)
{
    f.mask = mask;
    return jr_volkey407_update(&keys, now);
}

static void press(int mask, uint32_t at)
{
    assert(sample_time(0, at) == 1);
    assert(sample_time(mask, at + 10) == 1);
    assert(sample_time(mask, at + 39) == 1);
    assert(sample_time(mask, at + 40) == 1);
    assert(sample_time(0, at + 50) == 1);
    assert(sample_time(0, at + 79) == 1);
    assert(sample_time(0, at + 80) == 1);
}

static void test_init(void)
{
    setup();
    assert(jr_volkey407_init(NULL, &ops) < 0);
    assert(jr_volkey407_init(&keys, NULL) < 0);
    struct jr_volkey407_ops bad = ops;
    bad.read_keys = NULL;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.get_output = NULL;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.apply_output = NULL;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.debounce_ms = 0;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.step = 0;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.step = 1001;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.min_gain = 0;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.max_gain = 1001;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    bad = ops;
    bad.min_gain = 900;
    bad.max_gain = 100;
    assert(jr_volkey407_init(&keys, &bad) < 0);
    assert(jr_volkey407_last_gain(NULL) == 0);
    assert(jr_volkey407_last_muted(NULL) == 0);
    assert(jr_volkey407_update(NULL, 0) == -1);
}

static void test_volume_and_mute(void)
{
    setup();
    assert(sample_time(JR_VOLKEY407_UP, 100) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 129) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 130) == 1);
    assert(f.gain == 900 && f.apply_calls == 1 &&
           keys.applied == 1 && keys.actions[JR_VOLKEY407_KEY_UP] == 1 &&
           keys.last_gain == 900 && keys.last_muted == 0);
    assert(sample_time(JR_VOLKEY407_UP, 200) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 300) == 1);
    assert(f.apply_calls == 1 && keys.applied == 1 &&
           keys.actions[JR_VOLKEY407_KEY_UP] == 1);
    assert(sample_time(0, 310) == 1);
    assert(sample_time(0, 339) == 1);
    assert(sample_time(0, 340) == 1);
    press(JR_VOLKEY407_UP, 400);
    assert(f.gain == 900 && f.apply_calls == 1 && keys.clamped == 1 &&
           keys.applied == 1);

    press(JR_VOLKEY407_DOWN, 500);
    assert(f.gain == 700 && f.apply_calls == 2 && keys.applied == 2 &&
           keys.actions[JR_VOLKEY407_KEY_DOWN] == 1);
    f.gain = 100;
    press(JR_VOLKEY407_DOWN, 600);
    assert(f.gain == 100 && f.apply_calls == 2 && keys.clamped == 2 &&
           keys.applied == 2);

    setup();
    press(JR_VOLKEY407_MUTE, 100);
    assert(f.gain == 800 && f.muted == 1 && f.apply_calls == 1 &&
           keys.actions[JR_VOLKEY407_KEY_MUTE] == 1 &&
           keys.last_muted == 1);
    press(JR_VOLKEY407_MUTE, 200);
    assert(f.muted == 0 && f.apply_calls == 2 &&
           keys.actions[JR_VOLKEY407_KEY_MUTE] == 2 &&
           keys.last_muted == 0);
}

static void test_errors_and_bounces(void)
{
    setup();
    f.apply_fail = 1;
    press(JR_VOLKEY407_UP, 100);
    assert(f.gain == 800 && f.apply_calls == 1 && keys.errors == 1 &&
           keys.applied == 0 && keys.last_gain == 800);
    f.apply_fail = 0;
    press(JR_VOLKEY407_UP, 200);
    assert(f.gain == 900 && f.apply_calls == 2 && keys.errors == 1 &&
           keys.applied == 1);

    f.get_fail = 1;
    press(JR_VOLKEY407_DOWN, 300);
    assert(f.gain == 900 && f.apply_calls == 2 && keys.errors == 2);
    f.get_fail = 0;

    setup();
    f.read_error = 1;
    assert(sample_time(JR_VOLKEY407_UP, 100) == -1);
    assert(keys.errors == 1 && f.apply_calls == 0);
    f.read_error = 0;
    f.invalid_mask = 1;
    assert(sample_time(JR_VOLKEY407_UP, 110) == -1);
    assert(keys.errors == 2 && f.apply_calls == 0);
    f.invalid_mask = 0;
    assert(sample_time(JR_VOLKEY407_UP, 120) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 149) == 1);
    assert(f.apply_calls == 0);
    assert(sample_time(JR_VOLKEY407_UP, 150) == 1);
    assert(f.gain == 900 && f.apply_calls == 1 && keys.applied == 1);

    setup();
    assert(sample_time(JR_VOLKEY407_UP, 100) == 1);
    assert(sample_time(0, 110) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 120) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 149) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 150) == 1);
    assert(keys.bounces == 1 && keys.applied == 1 &&
           keys.actions[JR_VOLKEY407_KEY_UP] == 1);
    assert(sample_time(JR_VOLKEY407_UP, 200) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 300) == 1);
    assert(keys.applied == 1 && f.apply_calls == 1);
    assert(sample_time(0, 310) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 315) == 1);
    assert(sample_time(0, 320) == 1);
    assert(sample_time(0, 349) == 1);
    assert(sample_time(0, 350) == 1);
    assert(keys.bounces == 2 && keys.applied == 1);
    f.gain = 700;
    assert(sample_time(JR_VOLKEY407_UP, 400) == 1);
    assert(sample_time(JR_VOLKEY407_UP, 430) == 1);
    assert(keys.applied == 2 &&
           keys.actions[JR_VOLKEY407_KEY_UP] == 2);
}

int main(void)
{
    test_init();
    test_volume_and_mute();
    test_errors_and_bounces();
    puts("PASS volkey407: debounced volume/mute keys, bounded gain, "
         "single action per press and safe error handling");
    return 0;
}
