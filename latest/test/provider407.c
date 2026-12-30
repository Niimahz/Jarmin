#include "../usb/provider407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct jr_provider407 provider;
static struct jr_provider407 second;

static uintptr_t current_task_value = 0x20010000u;
static uintptr_t self_value = 0x20010000u;
static int attach_ok = 1;
static int attach_calls;
static int prepare_fail;
static int start_code;
static int prepare_calls, start_calls;
static uint32_t prepared_tick_hz;
static jr_native407_entropy prepared_entropy;
static void *prepared_entropy_ctx;
static int entropy_calls;
static int sem_signal_calls;
static int fake_take_rc;
static int fake_sem_init_calls, fake_sem_close_calls;
static int fake_create_calls, fake_create_fail;
static uintptr_t captured_desc[6];
static int user_fn_calls;
static void *user_fn_arg;

static int stub_rng_entropy(void *ctx, uint8_t *out, size_t n)
{
    (void)ctx;
    if (!out || !n) return 0;
    for (size_t i = 0; i < n; i++) out[i] = (uint8_t)(i + 0x41);
    entropy_calls++;
    return 1;
}

int j407_platform_attach(j407_services *services, void *driver, void *hw)
{
    assert(services && driver && hw);
    attach_calls++;
    return attach_ok;
}

int j407_rng_entropy(void *ctx, uint8_t *out, size_t n)
{
    return stub_rng_entropy(ctx, out, n);
}

int j407_calibrate_ticks(uint32_t delta, uint32_t reference_ms, uint32_t *hz)
{
    if (!delta || !reference_ms || !hz || delta > 0x7fffffffu) return 0;
    uint64_t value = (uint64_t)delta * 1000u / reference_ms;
    if (value > UINT32_MAX) return 0;
    *hz = (uint32_t)value;
    return 1;
}

int j407_time_update(j407_native_time *t, uint32_t tick, uint64_t *out)
{
    if (!t || !t->hz || !out) return 0;
    if (!t->initialized) {
        t->last = tick;
        t->ms = 0;
        t->rem = 0;
        t->initialized = 1;
        *out = 0;
        return 1;
    }
    if ((int32_t)(tick - t->last) < 0) return 0;
    uint32_t delta = tick - t->last;
    t->ms += (uint64_t)delta * 1000u / t->hz;
    t->last = tick;
    *out = t->ms;
    return 1;
}

uintptr_t j407_self(void)
{
    return self_value;
}

int j407_bind_mutex(j407_abi_mutex *mutex, const j407_native_gate *gate)
{
    if (!mutex) return 0;
    if (gate && gate->admit && gate->admit(gate->ctx) != 1) return 0;
    memset(mutex, 0, sizeof *mutex);
    mutex->ops = (const j407_stock_ops *)(uintptr_t)0x1u;
    return 1;
}

int j407_bind_unlock(j407_abi_mutex *mutex, const j407_native_gate *gate)
{
    (void)gate;
    if (!mutex || !mutex->ops) return 0;
    mutex->raw.words[2] = 0;
    return 1;
}

int j407_abi_try(j407_abi_mutex *mutex)
{
    if (!mutex || !mutex->ops) return 0;
    if (mutex->raw.words[2]) return 0;
    mutex->raw.words[2] = 1;
    return 1;
}

int j407_bind_sem_signal(void *sem, uint32_t *track,
                         const j407_native_gate *gate)
{
    (void)sem;
    (void)track;
    (void)gate;
    sem_signal_calls++;
    return 1;
}

int jr_native407_prepare(struct jr_native407 *native, j407_native_gate gate,
                         jr_native407_entropy entropy, void *ctx,
                         uint32_t tick_hz)
{
    prepare_calls++;
    assert(native && gate.admit && gate.ctx && entropy && ctx && tick_hz);
    prepared_tick_hz = tick_hz;
    prepared_entropy = entropy;
    prepared_entropy_ctx = ctx;
    if (prepare_fail) return -1;
    return 0;
}

static int table_complete(const void *table, uint32_t size)
{
    if (!table) return 0;
    const uint32_t *words = table;
    if (words[0] != 1 || words[1] != size) return 0;
    for (uint32_t off = 8; off < size; off += 4)
        if (!words[off / 4]) return 0;
    return 1;
}

int jr_native407_start(struct jr_native407 *native,
                       const struct jr_boot407 *boot,
                       struct jr_front_client *client,
                       const struct jr_front_config *front)
{
    start_calls++;
    assert(native && boot && client && front);
    assert(boot->runtime && boot->runtime->heap &&
           ((uintptr_t)boot->runtime->heap & 15u) == 0 &&
           boot->runtime->heap_size >= 4096u);
    assert(table_complete(boot->runtime->runtime, 40));
    assert(table_complete(boot->runtime->platform, 60));
    assert(table_complete(boot->runtime->io, 44));
    assert(boot->tasks && boot->tasks->create && boot->tasks->wait &&
           boot->tasks->destroy_finished && boot->tasks->current);
    assert(boot->allocator && boot->allocator->alloc &&
           boot->allocator->free);
    return start_code;
}

static uintptr_t test_current_task(void)
{
    return current_task_value;
}

static uint32_t test_tick_value;
static uint32_t test_tick_getter(void)
{
    return test_tick_value;
}

static void fake_sem_init(void *sem, uint32_t count)
{
    uint32_t *words = sem;
    fake_sem_init_calls++;
    memset(words, 0, 8 * sizeof(uint32_t));
    words[6] = 0x0af1a323u;
    words[7] = count;
}

static void fake_sem_close(void *sem)
{
    (void)sem;
    fake_sem_close_calls++;
}

static int fake_sem_take(void *sem, uint32_t ticks)
{
    (void)sem;
    (void)ticks;
    return fake_take_rc;
}

static int fake_create_task(const uintptr_t descriptor[6],
                            uintptr_t *handle)
{
    fake_create_calls++;
    for (unsigned i = 0; i < 6; i++) captured_desc[i] = descriptor[i];
    if (fake_create_fail) return 0;
    uintptr_t top = descriptor[2];
    if (!top || !handle) return 0;
    *handle = (top - 0xa0u) & ~(uintptr_t)7u;
    return 1;
}

static int fake_mutex_take(j407_abi_mutex *mutex)
{
    if (!mutex || !mutex->ops || mutex->raw.words[2]) return 16;
    mutex->raw.words[2] = current_task_value;
    return 0;
}

static uint32_t user_fn(void *arg)
{
    user_fn_calls++;
    user_fn_arg = arg;
    return 7;
}

static void reset_stubs(void)
{
    current_task_value = 0x20010000u;
    self_value = 0x20010000u;
    attach_ok = 1;
    attach_calls = 0;
    prepare_fail = 0;
    start_code = 0;
    prepare_calls = start_calls = 0;
    prepared_tick_hz = 0;
    prepared_entropy = NULL;
    prepared_entropy_ctx = NULL;
    entropy_calls = 0;
    sem_signal_calls = 0;
    fake_take_rc = 0;
    fake_sem_init_calls = fake_sem_close_calls = 0;
    fake_create_calls = fake_create_fail = 0;
    memset(captured_desc, 0, sizeof captured_desc);
    user_fn_calls = 0;
    user_fn_arg = NULL;
    test_tick_value = 0;
}

static void fill_input(struct jr_provider407_boot_input *input)
{
    memset(input, 0, sizeof *input);
    input->reference_ticks = 2000;
    input->reference_ms = 1000;
    input->tick_getter = test_tick_getter;
    input->current_task = test_current_task;
    input->create_task = fake_create_task;
}

static void boot_provider(void)
{
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_boot407_status status;
    struct jr_provider407_boot_input input;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(&status, 0, sizeof status);
    fill_input(&input);
    reset_stubs();
    assert(jr_provider407_boot(&provider, &input, &client, &front,
                               &status) == 0);
    assert(status.result == 0 && status.stage == JR_BOOT407_STAGE_READY);
    assert(jr_provider407_ready(&provider) == 1);
    assert(jr_provider407_tick_hz(&provider) == 2000);
    assert(prepared_tick_hz == 2000 && prepare_calls == 1 &&
           start_calls == 1);
    assert(attach_calls == 1);
    assert(prepared_entropy == j407_rng_entropy);
    assert(prepared_entropy_ctx == &provider);
    assert(provider.tick_hz == 2000 && provider.time.hz == 2000);
    provider.sem_init_fn = fake_sem_init;
    provider.sem_close_fn = fake_sem_close;
    provider.sem_take_fn = fake_sem_take;
    provider.create_task_fn = fake_create_task;
}

static void check_slots(void)
{
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        assert(provider.interface.runtime_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        assert(provider.interface.platform_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        assert(provider.interface.io_slots[i]);
    assert(provider.device.boot.runtime);
    assert(provider.device.boot.tasks);
    assert(provider.device.boot.allocator);
    assert(((uintptr_t)provider.device.heap & 15u) == 0 &&
           sizeof provider.device.heap >= 4096u);
}

static void test_gate_and_runtime(void)
{
    assert(provider.interface.gate.admit(&provider) == 1);
    current_task_value = 0x20010008u;
    assert(provider.interface.gate.admit(&provider) == 0);
    current_task_value = provider.boot_task;
    assert(provider.interface.gate.admit(&provider) == 1);
    assert(provider.interface.gate.admit(NULL) == 0);
    self_value = 0x12345678u;
    uintptr_t (*runtime_self_fn)(void) =
        (uintptr_t (*)(void))(uintptr_t)provider.interface.runtime_slots[0];
    assert(runtime_self_fn() == self_value);
    uint32_t (*monotonic_fn)(void) =
        (uint32_t (*)(void))(uintptr_t)provider.interface.platform_slots[9];
    test_tick_value = 1000;
    assert(monotonic_fn() == 0);
    test_tick_value = 3000;
    assert(monotonic_fn() == 1000);
    test_tick_value = 4000;
    assert(monotonic_fn() == 1500);
    uint8_t sample[8];
    assert(provider.interface.entropy(provider.interface.entropy_ctx,
                                      sample, sizeof sample) == 1);
    for (unsigned i = 0; i < sizeof sample; i++)
        assert(sample[i] == (uint8_t)(i + 0x41));
    assert(entropy_calls == 1);
    int (*getpid_fn)(void) =
        (int (*)(void))(uintptr_t)provider.interface.runtime_slots[3];
    assert(getpid_fn() == 1);
    unsigned (*getid_fn)(int) =
        (unsigned (*)(int))(uintptr_t)provider.interface.runtime_slots[4];
    assert(getid_fn(0) == 0 && getid_fn(3) == 0);
    int (*open_fn)(const char *, int, int) =
        (int (*)(const char *, int, int))(uintptr_t)
        provider.interface.io_slots[0];
    assert(open_fn("x", 0, 0) == -1);
    int (*isatty_fn)(int) =
        (int (*)(int))(uintptr_t)provider.interface.io_slots[7];
    assert(isatty_fn(0) == 0);

    void *(*mutex_create_fn)(void) =
        (void *(*)(void))(uintptr_t)provider.interface.platform_slots[0];
    int (*mutex_destroy_fn)(void *) =
        (int (*)(void *))(uintptr_t)provider.interface.platform_slots[1];
    int (*mutex_lock_fn)(void *) =
        (int (*)(void *))(uintptr_t)provider.interface.platform_slots[2];
    int (*mutex_unlock_fn)(void *) =
        (int (*)(void *))(uintptr_t)provider.interface.platform_slots[3];
    int (*mutex_trylock_fn)(void *) =
        (int (*)(void *))(uintptr_t)provider.interface.platform_slots[4];
    provider.mutex_take_fn = fake_mutex_take;
    void *mutex = mutex_create_fn();
    assert(mutex);
    assert(mutex_trylock_fn(mutex) == 0);
    assert(mutex_unlock_fn(mutex) == 0);
    assert(mutex_lock_fn(mutex) == 0);
    assert(mutex_unlock_fn(mutex) == 0);
    assert(mutex_destroy_fn(mutex) == 0);
    assert(mutex_destroy_fn(mutex) == 22);
    void *(*cv_create_fn)(void) =
        (void *(*)(void))(uintptr_t)provider.interface.platform_slots[5];
    int (*cv_destroy_fn)(void *) =
        (int (*)(void *))(uintptr_t)provider.interface.platform_slots[6];
    int (*cv_notify_fn)(void *, int) =
        (int (*)(void *, int))(uintptr_t)provider.interface.platform_slots[7];
    void *cv = cv_create_fn();
    assert(cv);
    assert(cv_notify_fn(cv, 0) == 0);
    assert(cv_destroy_fn(cv) == 0);
}

static void test_allocator(void)
{
    struct jarmin_alloc *a = &provider.interface.allocator;
    void *p1 = a->alloc(a->ctx, 24);
    void *p2 = a->alloc(a->ctx, 40);
    assert(p1 && p2 && p1 != p2);
    assert(((uintptr_t)p1 & 15u) == 0 && ((uintptr_t)p2 & 15u) == 0);
    memset(p1, 0x11, 24);
    memset(p2, 0x22, 40);
    a->free(a->ctx, p1);
    void *p3 = a->alloc(a->ctx, 16);
    assert(p3 == p1);
    assert(((uintptr_t)p3 & 15u) == 0);
    a->free(a->ctx, p2);
    a->free(a->ctx, p3);
    a->free(a->ctx, NULL);
    a->free(a->ctx, (void *)0x10u);
    assert(a->alloc(a->ctx, 0) == NULL);
    assert(a->alloc(a->ctx, JR_PROVIDER407_ALLOC_ARENA) == NULL);
    void *blocks[64];
    unsigned count = 0;
    for (;;) {
        void *p = a->alloc(a->ctx, 32);
        if (!p) break;
        assert(((uintptr_t)p & 15u) == 0);
        blocks[count++] = p;
        if (count == 64) break;
    }
    assert(count > 0 && count < 64);
    for (unsigned i = 0; i < count; i++) a->free(a->ctx, blocks[i]);
    void *large = a->alloc(a->ctx, JR_PROVIDER407_ALLOC_ARENA - 16u);
    assert(large && ((uintptr_t)large & 15u) == 0);
    a->free(a->ctx, large);
}

static void test_tasks(void)
{
    struct jarmin_task_ops *t = &provider.interface.tasks;
    provider.sem_init_fn = fake_sem_init;
    provider.sem_close_fn = fake_sem_close;
    provider.sem_take_fn = fake_sem_take;
    provider.create_task_fn = fake_create_task;
    fake_create_calls = 0;
    fake_sem_init_calls = 0;
    fake_sem_close_calls = 0;
    void *handle = t->create(t->ctx, "worker", user_fn, &provider, 7,
                             0x800);
    assert(handle && fake_create_calls == 1);
    uintptr_t expected = ((uintptr_t)provider.tasks[0].stack + 0x800u);
    expected = ((expected - 0xa0u) & ~(uintptr_t)7u);
    assert((uintptr_t)handle == expected);
    assert(captured_desc[0] != 0);
    assert(captured_desc[1] == 0);
    assert(captured_desc[2] == (uintptr_t)expected + 0xa0u);
    assert(captured_desc[3] == (7u << 16));
    assert(captured_desc[4] == 0);
    struct jr_provider407_task *slot =
        (struct jr_provider407_task *)captured_desc[5];
    assert(slot == &provider.tasks[0] && slot->used && !slot->finished);
    assert(slot->stack_base == slot->stack);
    assert(slot->stack_words == 0x800u / 4u);
    assert(slot->semaphore[6] == 0x0af1a323u);
    assert(fake_sem_init_calls == 1);
    uint32_t (*entry)(void *) =
        (uint32_t (*)(void *))captured_desc[0];
    assert(entry((void *)captured_desc[5]) == 0);
    assert(user_fn_calls == 1 && user_fn_arg == &provider);
    assert(slot->finished == 1 && sem_signal_calls == 1);
    uint32_t reason = 9;
    assert(t->wait(t->ctx, handle, &reason, 100) == 0);
    assert(reason == 0);
    fake_take_rc = 2;
    slot->finished = 0;
    reason = 0;
    assert(t->wait(t->ctx, handle, &reason, 100) == -1);
    assert(reason == 1);
    assert(t->create(t->ctx, "too-small", user_fn, NULL, 1, 0x100) == NULL);
    assert(t->create(t->ctx, "too-large", user_fn, NULL, 1,
                     JR_PROVIDER407_TASK_STACK + 1) == NULL);
    fake_create_fail = 1;
    assert(t->create(t->ctx, "fail", user_fn, NULL, 1, 0x400) == NULL);
    fake_create_fail = 0;
    assert(fake_sem_close_calls == 1);
    slot->finished = 1;
    t->destroy_finished(t->ctx, handle);
    assert(!provider.tasks[0].used);
    assert(fake_sem_close_calls == 2);
    assert(t->wait(t->ctx, handle, &reason, 100) == -1);
    assert(t->current(t->ctx) == (void *)current_task_value);
}

static void test_prepare_interface(void)
{
    struct jr_provider407_boot_input input;
    struct jr_boot407_status status;
    memset(&status, 0, sizeof status);
    reset_stubs();
    fill_input(&input);
    assert(jr_provider407_prepare(NULL, &input, &status) ==
           JR_PROVIDER407_ERR_INPUT);
    assert(jr_provider407_prepare(&second, NULL, &status) ==
           JR_PROVIDER407_ERR_INPUT);
    assert(jr_provider407_interface(&second) == NULL);
    assert(jr_provider407_prepare(&second, &input, &status) == 0);
    assert(jr_provider407_ready(&second) == 1);
    assert(prepare_calls == 1 && start_calls == 0 && attach_calls == 1);
    const struct jr_boot407_interface *itf =
        jr_provider407_interface(&second);
    assert(itf == &second.interface);
    assert(itf->tasks.create && itf->allocator.alloc &&
           itf->gate.admit && itf->entropy && itf->tick_hz == 2000);
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        assert(itf->runtime_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        assert(itf->platform_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        assert(itf->io_slots[i]);
    jr_provider407_shutdown(&second);
    assert(jr_provider407_interface(&second) == NULL);
}

static void test_errors(void)
{
    struct jr_front_client client;
    struct jr_front_config front;
    struct jr_boot407_status status;
    struct jr_provider407_boot_input input;
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    memset(&status, 0, sizeof status);
    fill_input(&input);
    assert(jr_provider407_boot(NULL, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_INPUT);
    assert(jr_provider407_boot(&second, NULL, &client, &front, &status) ==
           JR_PROVIDER407_ERR_INPUT);
    fill_input(&input);
    input.reference_ms = 0;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_CLOCK);
    assert(status.stage_name && !strcmp(status.stage_name, "provider-clock"));
    fill_input(&input);
    input.reference_ticks = 0;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_CLOCK);
    fill_input(&input);
    input.reference_ticks = 0x80000000u;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_CLOCK);
    reset_stubs();
    fill_input(&input);
    current_task_value = 0;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_STATE);
    reset_stubs();
    fill_input(&input);
    attach_ok = 0;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           JR_PROVIDER407_ERR_ENTROPY);
    assert(status.stage_name && !strcmp(status.stage_name,
                                        "provider-entropy"));
    assert(jr_provider407_ready(&second) == 0);
    reset_stubs();
    fill_input(&input);
    prepare_fail = 1;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           -12);
    assert(status.stage == JR_BOOT407_STAGE_PROFILE);
    reset_stubs();
    fill_input(&input);
    start_code = -14;
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           -14);
    assert(status.stage == JR_BOOT407_STAGE_FRONT_OPEN);
    assert(jr_provider407_ready(&second) == 0);
    reset_stubs();
    fill_input(&input);
    assert(jr_provider407_boot(&second, &input, &client, &front, &status) ==
           0);
    assert(jr_provider407_ready(&second) == 1);
    jr_provider407_shutdown(&second);
    assert(jr_provider407_ready(&second) == 0);
    assert(second.interface.gate.admit(&second) == 0);
    jr_provider407_shutdown(NULL);
    assert(jr_provider407_ready(NULL) == 0);
    assert(jr_provider407_tick_hz(NULL) == 0);
}

int main(void)
{
    boot_provider();
    check_slots();
    test_gate_and_runtime();
    test_allocator();
    test_tasks();
    jr_provider407_shutdown(&provider);
    assert(jr_provider407_ready(&provider) == 0);
    test_prepare_interface();
    test_errors();
    puts("PASS provider407: calibrated tick via 4.07 calibrator, real "
         "boot/RTOS/memory/entropy wiring, aligned tables, gate, allocator, "
         "4.07 task descriptor create/wait/destroy and error stages");
    return 0;
}
