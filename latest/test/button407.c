#include "../usb/button407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int raw, read_error, read_calls;
    int short_calls, long_calls;
};

static struct fake f;
static struct jr_button407 button;
static struct jr_button407_ops ops;

static int read_pressed(void *ctx)
{
    assert(ctx == &f);
    f.read_calls++;
    if (f.read_error) return -1;
    return f.raw;
}

static void short_press(void *ctx)
{
    assert(ctx == &f);
    f.short_calls++;
}

static void long_press(void *ctx)
{
    assert(ctx == &f);
    f.long_calls++;
}

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    memset(&ops, 0, sizeof ops);
    memset(&button, 0, sizeof button);
    ops.ctx = &f;
    ops.read_pressed = read_pressed;
    ops.short_press = short_press;
    ops.long_press = long_press;
    ops.debounce_ms = 20;
    ops.long_press_ms = 100;
    assert(jr_button407_init(&button, &ops) == 0);
}

static int feed(uint32_t now_ms, int raw)
{
    f.raw = raw;
    return jr_button407_update(&button, now_ms);
}

static void test_init(void)
{
    reset_env();
    assert(jr_button407_init(NULL, &ops) < 0);
    assert(jr_button407_init(&button, NULL) < 0);
    struct jr_button407_ops bad = ops;
    bad.read_pressed = NULL;
    assert(jr_button407_init(&button, &bad) < 0);
    bad = ops;
    bad.debounce_ms = 0;
    assert(jr_button407_init(&button, &bad) < 0);
    bad = ops;
    bad.long_press_ms = bad.debounce_ms;
    assert(jr_button407_init(&button, &bad) < 0);
    bad = ops;
    bad.long_press_ms = bad.debounce_ms - 1;
    assert(jr_button407_init(&button, &bad) < 0);
    assert(jr_button407_init(&button, &ops) == 0);
    assert(button.active && button.ops == &ops && !button.stable);
    struct jr_button407_event ev;
    assert(jr_button407_poll(NULL, &ev, 1) == -1);
    assert(jr_button407_poll(&button, NULL, 1) == -1);
    assert(jr_button407_poll(&button, NULL, 0) == 0);
    assert(jr_button407_update(NULL, 0) == -1);
}

static void test_short_and_debounce(void)
{
    reset_env();
    struct jr_button407_event ev[8];
    assert(feed(0, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(feed(100, 1) == 1);
    assert(feed(110, 1) == 1);
    assert(feed(115, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(button.presses == 0 && button.shorts == 0 &&
           button.longs == 0 && button.bounces >= 1);

    assert(feed(200, 1) == 1);
    assert(feed(219, 1) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(button.presses == 0);
    assert(feed(220, 1) == 1);
    assert(button.presses == 1);
    assert(jr_button407_poll(&button, ev, 8) == 1);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_DOWN &&
           ev[0].time_ms == 220);

    assert(feed(280, 0) == 1);
    assert(feed(299, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(f.short_calls == 0);
    assert(feed(300, 0) == 1);
    assert(button.releases == 1 && button.shorts == 1 &&
           f.short_calls == 1);
    assert(jr_button407_poll(&button, ev, 8) == 2);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_SHORT &&
           ev[0].time_ms == 300);
    assert(ev[1].code == JR_BUTTON407_CODE_OEM &&
           ev[1].phase == JR_BUTTON407_PHASE_UP &&
           ev[1].time_ms == 300);
}

static void test_long_and_repeat(void)
{
    reset_env();
    struct jr_button407_event ev[8];
    assert(feed(400, 1) == 1);
    assert(feed(419, 1) == 1);
    assert(feed(420, 1) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_DOWN && ev[0].time_ms == 420);
    assert(feed(430, 1) == 1);
    assert(feed(470, 1) == 1);
    assert(feed(499, 1) == 1);
    assert(feed(519, 1) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(button.longs == 0 && f.long_calls == 0);
    assert(feed(520, 1) == 1);
    assert(button.longs == 1 && f.long_calls == 1);
    assert(jr_button407_poll(&button, ev, 8) == 1);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_LONG &&
           ev[0].time_ms == 520);

    assert(feed(540, 1) == 1);
    assert(feed(600, 1) == 1);
    assert(feed(900, 1) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(button.longs == 1 && f.long_calls == 1 &&
           button.presses == 1);

    assert(feed(1000, 0) == 1);
    assert(feed(1019, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(feed(1020, 0) == 1);
    assert(button.releases == 1 && button.shorts == 0 &&
           f.short_calls == 0);
    assert(jr_button407_poll(&button, ev, 8) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_UP && ev[0].time_ms == 1020);
}

static void test_release_bounce_and_partial_poll(void)
{
    reset_env();
    struct jr_button407_event ev[8];
    assert(feed(1100, 1) == 1);
    assert(feed(1119, 1) == 1);
    assert(feed(1120, 1) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_DOWN);

    assert(feed(1200, 0) == 1);
    assert(feed(1210, 0) == 1);
    assert(feed(1215, 1) == 1);
    assert(feed(1220, 0) == 1);
    assert(feed(1239, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
    assert(button.releases == 0 && f.short_calls == 0 &&
           button.bounces >= 1);
    assert(feed(1240, 0) == 1);
    assert(button.releases == 1 && f.short_calls == 1);
    assert(jr_button407_poll(&button, ev, 8) == 2);
    assert(ev[0].phase == JR_BUTTON407_PHASE_SHORT &&
           ev[1].phase == JR_BUTTON407_PHASE_UP);

    assert(feed(1300, 1) == 1);
    assert(feed(1319, 1) == 1);
    assert(feed(1320, 1) == 1);
    assert(jr_button407_poll(&button, ev, 1) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_DOWN &&
           ev[0].time_ms == 1320);
    assert(feed(1400, 0) == 1);
    assert(feed(1419, 0) == 1);
    assert(feed(1420, 0) == 1);
    assert(jr_button407_poll(&button, ev, 1) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_SHORT &&
           ev[0].time_ms == 1420);
    assert(jr_button407_poll(&button, ev, 1) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_UP &&
           ev[0].time_ms == 1420);
    assert(jr_button407_poll(&button, ev, 1) == 0);
    assert(f.short_calls == 2);

    f.read_error = 1;
    assert(jr_button407_update(&button, 1500) == -1);
    assert(button.errors == 1);
    f.read_error = 0;
    assert(feed(1510, 0) == 1);
    assert(jr_button407_poll(&button, ev, 8) == 0);
}

int main(void)
{
    test_init();
    test_short_and_debounce();
    test_long_and_repeat();
    test_release_bounce_and_partial_poll();
    puts("PASS button407: debounced short/long press, bounce edges, "
         "one-shot hold and coded events");
    return 0;
}
