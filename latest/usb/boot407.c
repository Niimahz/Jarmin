#include "boot407.h"

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct jr_boot407_table40) == 40, "runtime table ABI");
_Static_assert(sizeof(struct jr_boot407_table60) == 60, "platform table ABI");
_Static_assert(sizeof(struct jr_boot407_table44) == 44, "io table ABI");
#endif

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int slots_valid(const uintptr_t *slots, size_t count)
{
    if (!slots) return 0;
    for (size_t i = 0; i < count; i++)
        if (!slots[i]) return 0;
    return 1;
}

static int stage_for_result(int result)
{
    switch (result) {
    case 0: return JR_BOOT407_STAGE_READY;
    case -10: return JR_BOOT407_STAGE_INPUT;
    case -11: return JR_BOOT407_STAGE_ALREADY_READY;
    case -12: return JR_BOOT407_STAGE_PROFILE;
    case -13: return JR_BOOT407_STAGE_RUNTIME_PREPARE;
    case -14: return JR_BOOT407_STAGE_FRONT_OPEN;
    case -15: return JR_BOOT407_STAGE_BOOT_TABLES;
    case -16: return JR_BOOT407_STAGE_HEAP;
    case -17: return JR_BOOT407_STAGE_FRONT_CONFIG;
    case -18: return JR_BOOT407_STAGE_TASKS;
    case -19: return JR_BOOT407_STAGE_SCOPE;
    default: return JR_BOOT407_STAGE_UNKNOWN;
    }
}

const char *jr_boot407_stage_name(int stage)
{
    switch (stage) {
    case JR_BOOT407_STAGE_NONE: return "none";
    case JR_BOOT407_STAGE_INPUT: return "front-client";
    case JR_BOOT407_STAGE_PROFILE: return "profile";
    case JR_BOOT407_STAGE_RUNTIME_PREPARE: return "runtime-prepare";
    case JR_BOOT407_STAGE_FRONT_OPEN: return "front-open";
    case JR_BOOT407_STAGE_BOOT_TABLES: return "boot-tables";
    case JR_BOOT407_STAGE_HEAP: return "heap";
    case JR_BOOT407_STAGE_FRONT_CONFIG: return "front-config";
    case JR_BOOT407_STAGE_TASKS: return "tasks-allocator";
    case JR_BOOT407_STAGE_SCOPE: return "scope";
    case JR_BOOT407_STAGE_ALREADY_READY: return "already-ready";
    case JR_BOOT407_STAGE_READY: return "ready";
    default: return "unknown";
    }
}

static int finish(struct jr_boot407_status *status, int result, int stage)
{
    if (status) {
        status->result = result;
        status->stage = stage;
        status->stage_name = jr_boot407_stage_name(stage);
    }
    return result;
}

static void copy_tasks(struct jarmin_task_ops *dst,
                       const struct jarmin_task_ops *src)
{
    dst->ctx = src->ctx;
    dst->create = src->create;
    dst->wait = src->wait;
    dst->destroy_finished = src->destroy_finished;
    dst->current = src->current;
}

static void copy_allocator(struct jarmin_alloc *dst,
                           const struct jarmin_alloc *src)
{
    dst->ctx = src->ctx;
    dst->alloc = src->alloc;
    dst->free = src->free;
}

static void build_tables(struct jr_boot407_device *d,
                         const struct jr_boot407_interface *itf)
{
    d->runtime_table.version = 1;
    d->runtime_table.size = 40;
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        d->runtime_table.slots[i] = itf->runtime_slots[i];
    d->platform_table.version = 1;
    d->platform_table.size = 60;
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        d->platform_table.slots[i] = itf->platform_slots[i];
    d->io_table.version = 1;
    d->io_table.size = 44;
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        d->io_table.slots[i] = itf->io_slots[i];
}

int jr_boot407_cold_start(struct jr_boot407_device *d,
                          const struct jr_boot407_interface *itf,
                          struct jr_front_client *client,
                          const struct jr_front_config *front,
                          struct jr_boot407_status *status)
{
    if (!d || !itf || !client || !front)
        return finish(status, -10, JR_BOOT407_STAGE_INPUT);
    clear_bytes(d, sizeof *d);
    if (!slots_valid(itf->runtime_slots, JR_BOOT407_RUNTIME_SLOTS) ||
        !slots_valid(itf->platform_slots, JR_BOOT407_PLATFORM_SLOTS) ||
        !slots_valid(itf->io_slots, JR_BOOT407_IO_SLOTS))
        return finish(status, -15, JR_BOOT407_STAGE_BOOT_TABLES);
    if (!itf->tasks.create || !itf->tasks.wait ||
        !itf->tasks.destroy_finished || !itf->tasks.current ||
        !itf->allocator.alloc || !itf->allocator.free)
        return finish(status, -18, JR_BOOT407_STAGE_TASKS);
    if (!itf->gate.admit || !itf->entropy || !itf->tick_hz)
        return finish(status, -12, JR_BOOT407_STAGE_PROFILE);
    if (((uintptr_t)d->heap & 15u) || sizeof d->heap < 4096u)
        return finish(status, -16, JR_BOOT407_STAGE_HEAP);

    copy_tasks(&d->tasks, &itf->tasks);
    copy_allocator(&d->allocator, &itf->allocator);
    build_tables(d, itf);
    d->runtime.version = 1;
    d->runtime.size = (uint32_t)sizeof d->runtime;
    d->runtime.runtime = &d->runtime_table;
    d->runtime.platform = &d->platform_table;
    d->runtime.io = &d->io_table;
    d->runtime.heap = d->heap;
    d->runtime.heap_size = sizeof d->heap;
    d->runtime.bridge = itf->bridge;
    d->boot.version = 1;
    d->boot.size = (uint32_t)sizeof d->boot;
    d->boot.runtime = &d->runtime;
    d->boot.tasks = &d->tasks;
    d->boot.allocator = &d->allocator;

    if (jr_native407_prepare(&d->native, itf->gate, itf->entropy,
                             itf->entropy_ctx, itf->tick_hz) != 0)
        return finish(status, -12, JR_BOOT407_STAGE_PROFILE);
    int result = jr_native407_start(&d->native, &d->boot, client, front);
    return finish(status, result, stage_for_result(result));
}
