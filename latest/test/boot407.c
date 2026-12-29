#include "../usb/boot407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int prepare_fail;
    int start_code;
    int prepare_calls, start_calls;
    int entropy_calls;
    int checks;
    unsigned char entropy_sample[16];
    struct jr_boot407_device *prepared_device;
    struct jr_front_client *start_client;
    const struct jr_front_config *start_front;
};

static struct fake f;

static int entropy(void *ctx, uint8_t *out, size_t n)
{
    assert(ctx == &f && out && n > 0 && n <= sizeof f.entropy_sample);
    f.entropy_calls++;
    for (size_t i = 0; i < n; i++) out[i] = (uint8_t)(i * 7 + 3);
    return 1;
}

static int admit(void *ctx)
{
    assert(ctx == &f);
    return 1;
}

static void *task_create(void *ctx, const char *name, uint32_t(*fn)(void *),
                         void *arg, uint8_t prio, uint32_t stack)
{
    (void)ctx;
    (void)name;
    (void)fn;
    (void)arg;
    (void)prio;
    (void)stack;
    return NULL;
}

static int task_wait(void *ctx, void *task, uint32_t *reason, uint32_t timeout)
{
    (void)ctx;
    (void)task;
    (void)reason;
    (void)timeout;
    return 0;
}

static void task_destroy(void *ctx, void *task)
{
    (void)ctx;
    (void)task;
}

static void *task_current(void *ctx)
{
    (void)ctx;
    return NULL;
}

static void *alloc_mem(void *ctx, size_t size)
{
    (void)ctx;
    (void)size;
    return NULL;
}

static void free_mem(void *ctx, void *p)
{
    (void)ctx;
    (void)p;
}

static void fill_interface(struct jr_boot407_interface *itf)
{
    memset(itf, 0, sizeof *itf);
    itf->tasks.ctx = &f;
    itf->tasks.create = task_create;
    itf->tasks.wait = task_wait;
    itf->tasks.destroy_finished = task_destroy;
    itf->tasks.current = task_current;
    itf->allocator.ctx = &f;
    itf->allocator.alloc = alloc_mem;
    itf->allocator.free = free_mem;
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        itf->runtime_slots[i] = 0x2000u + i * 4u;
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        itf->platform_slots[i] = 0x2100u + i * 4u;
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        itf->io_slots[i] = 0x2200u + i * 4u;
    itf->gate.admit = admit;
    itf->gate.ctx = &f;
    itf->entropy = entropy;
    itf->entropy_ctx = &f;
    itf->tick_hz = 1000;
}

static int table_valid(const void *table, uint32_t size, unsigned slots)
{
    (void)slots;
    if (!table) return 0;
    if (size == 40) {
        const struct jr_boot407_table40 *t = table;
        if (t->version != 1 || t->size != 40) return 0;
        for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
            if (!t->slots[i]) return 0;
        return 1;
    }
    if (size == 60) {
        const struct jr_boot407_table60 *t = table;
        if (t->version != 1 || t->size != 60) return 0;
        for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
            if (!t->slots[i]) return 0;
        return 1;
    }
    if (size == 44) {
        const struct jr_boot407_table44 *t = table;
        if (t->version != 1 || t->size != 44) return 0;
        for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
            if (!t->slots[i]) return 0;
        return 1;
    }
    return 0;
}

int jr_native407_prepare(struct jr_native407 *native, j407_native_gate gate,
                         jr_native407_entropy entropy_fn, void *ctx,
                         uint32_t tick_hz)
{
    f.prepare_calls++;
    f.prepared_device = (struct jr_boot407_device *)((char *)native -
        offsetof(struct jr_boot407_device, native));
    assert(native && gate.admit == admit && gate.ctx == &f &&
           entropy_fn == entropy && ctx == &f && tick_hz == 1000);
    assert(entropy_fn(ctx, f.entropy_sample, sizeof f.entropy_sample) == 1);
    assert(f.entropy_sample[0] == 3 && f.entropy_sample[15] == (uint8_t)(15 * 7 + 3));
    if (f.prepare_fail) return -1;
    f.checks |= 1;
    return 0;
}

int jr_native407_start(struct jr_native407 *native,
                       const struct jr_boot407 *boot,
                       struct jr_front_client *client,
                       const struct jr_front_config *front)
{
    f.start_calls++;
    f.start_client = client;
    f.start_front = front;
    assert(native && boot && client && front);
    assert(boot->version == 1 && boot->size == sizeof *boot);
    assert(boot->runtime && boot->runtime->version == 1 &&
           boot->runtime->size == sizeof *boot->runtime);
    assert(boot->runtime->bridge == NULL);
    assert(boot->runtime->heap &&
           ((uintptr_t)boot->runtime->heap & 15u) == 0 &&
           boot->runtime->heap_size >= 4096u);
    assert(table_valid(boot->runtime->runtime, 40, 8));
    assert(table_valid(boot->runtime->platform, 60, 13));
    assert(table_valid(boot->runtime->io, 44, 9));
    assert(boot->tasks && boot->tasks->create == task_create &&
           boot->tasks->wait == task_wait &&
           boot->tasks->destroy_finished == task_destroy &&
           boot->tasks->current == task_current);
    assert(boot->allocator && boot->allocator->alloc == alloc_mem &&
           boot->allocator->free == free_mem);
    assert(front && client);
    f.checks |= 2;
    return f.start_code;
}

int main(void)
{
    memset(&f, 0, sizeof f);
    struct jr_front_client client;
    memset(&client, 0, sizeof client);
    struct jr_front_config front;
    memset(&front, 0, sizeof front);
    struct jr_boot407_interface itf;
    fill_interface(&itf);
    struct jr_boot407_device dev;
    memset(&dev, 0, sizeof dev);
    struct jr_boot407_status status;

    assert(jr_boot407_cold_start(NULL, &itf, &client, &front, &status) == -10);
    assert(status.result == -10 && status.stage == JR_BOOT407_STAGE_INPUT &&
           !strcmp(status.stage_name, "front-client"));
    assert(jr_boot407_cold_start(&dev, NULL, &client, &front, &status) == -10);
    assert(jr_boot407_cold_start(&dev, &itf, NULL, &front, &status) == -10);
    assert(jr_boot407_cold_start(&dev, &itf, &client, NULL, &status) == -10);

    struct jr_boot407_interface bad = itf;
    bad.platform_slots[4] = 0;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -15);
    assert(status.stage == JR_BOOT407_STAGE_BOOT_TABLES &&
           !strcmp(status.stage_name, "boot-tables"));
    bad = itf;
    bad.io_slots[8] = 0;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -15);
    bad = itf;
    bad.tasks.current = NULL;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -18);
    assert(status.stage == JR_BOOT407_STAGE_TASKS &&
           !strcmp(status.stage_name, "tasks-allocator"));
    bad = itf;
    bad.allocator.free = NULL;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -18);
    bad = itf;
    bad.gate.admit = NULL;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -12);
    assert(status.stage == JR_BOOT407_STAGE_PROFILE &&
           !strcmp(status.stage_name, "profile"));
    bad = itf;
    bad.entropy = NULL;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -12);
    bad = itf;
    bad.tick_hz = 0;
    assert(jr_boot407_cold_start(&dev, &bad, &client, &front, &status) == -12);
    assert(f.prepare_calls == 0 && f.start_calls == 0);

    f.prepare_fail = 1;
    assert(jr_boot407_cold_start(&dev, &itf, &client, &front, &status) == -12);
    assert(status.stage == JR_BOOT407_STAGE_PROFILE && f.prepare_calls == 1 &&
           f.start_calls == 0);
    f.prepare_fail = 0;

    f.start_code = 0;
    f.checks = 0;
    int r = jr_boot407_cold_start(&dev, &itf, &client, &front, &status);
    assert(r == 0 && status.result == 0 &&
           status.stage == JR_BOOT407_STAGE_READY &&
           !strcmp(status.stage_name, "ready"));
    assert(f.checks == 3 && f.prepare_calls == 2 && f.start_calls == 1);
    assert(f.start_client == &client && f.start_front == &front);
    assert(((uintptr_t)dev.heap & 15u) == 0 && sizeof dev.heap >= 4096u);
    assert(dev.runtime.heap == dev.heap &&
           dev.runtime.heap_size == sizeof dev.heap);
    assert(dev.boot.runtime == &dev.runtime);
    assert(dev.boot.tasks == &dev.tasks && dev.boot.allocator == &dev.allocator);
    assert(dev.tasks.create == task_create && dev.tasks.ctx == &f);
    assert(dev.allocator.alloc == alloc_mem && dev.allocator.ctx == &f);
    assert(dev.runtime_table.version == 1 && dev.runtime_table.size == 40);
    assert(dev.platform_table.version == 1 && dev.platform_table.size == 60);
    assert(dev.io_table.version == 1 && dev.io_table.size == 44);
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        assert(dev.runtime_table.slots[i] == itf.runtime_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        assert(dev.platform_table.slots[i] == itf.platform_slots[i]);
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        assert(dev.io_table.slots[i] == itf.io_slots[i]);

    const struct { int code; const char *name; } cases[] = {
        {-10, "front-client"}, {-11, "already-ready"}, {-12, "profile"},
        {-13, "runtime-prepare"}, {-14, "front-open"}, {-15, "boot-tables"},
        {-16, "heap"}, {-17, "front-config"}, {-18, "tasks-allocator"},
        {-19, "scope"}, {0, "ready"}, {-99, "unknown"}
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        f.start_code = cases[i].code;
        r = jr_boot407_cold_start(&dev, &itf, &client, &front, &status);
        assert(r == cases[i].code && status.result == cases[i].code);
        assert(status.stage_name && !strcmp(status.stage_name, cases[i].name));
        assert(!strcmp(jr_boot407_stage_name(status.stage), cases[i].name));
    }
    f.start_code = -14;
    assert(jr_boot407_cold_start(&dev, &itf, &client, &front, NULL) == -14);

    puts("PASS boot407: aligned heap, verified 4.07 tables/tasks/allocator, "
         "entropy wiring, native cold start and -10..-19 stage reporting");
    return 0;
}
