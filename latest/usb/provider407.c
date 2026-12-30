#include "provider407.h"

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct jr_provider407_rng_hw) == 24,
               "RNG platform ABI");
_Static_assert(offsetof(struct jr_provider407_rng_hw, read32) == 0x10,
               "RNG platform read32 slot");
_Static_assert(offsetof(struct jr_provider407_rng_hw, delay) == 0x14,
               "RNG platform delay slot");
_Static_assert(sizeof(struct jr_provider407_rng_driver) == 28,
               "RNG driver ABI");
_Static_assert(offsetof(struct jr_provider407_rng_driver, last) == 0x10,
               "RNG driver state");
#endif

/* Verified 4.07 services provided by the integrated provider object. */
extern int j407_platform_attach(j407_services *, void *, void *);
extern int j407_rng_entropy(void *, uint8_t *, size_t);
extern int j407_bind_sem_signal(void *, uint32_t *, const j407_native_gate *);

enum {
    JR_PROVIDER407_ALLOC_MAGIC = 0x4a52414du,
    JR_PROVIDER407_SEM_MAGIC = 0x0af1a323u,
    JR_PROVIDER407_TASK_STACK_OFFSET = 0xa0u,
    JR_PROVIDER407_TASK_MIN_STACK = 0x200u
};

struct jr_provider407_alloc_hdr {
    uint32_t size;
    uint32_t used;
    uint32_t magic;
    uint32_t pad;
};

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct jr_provider407_alloc_hdr) == 16,
               "allocator header ABI");
#endif

static struct jr_provider407 *active_provider;

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void memory_barrier(void)
{
#if defined(__arm__) || defined(__thumb__)
    __asm__ volatile("dmb ish" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

static int provider_fail(struct jr_boot407_status *status, int error,
                         const char *name)
{
    if (status) {
        status->result = error;
        status->stage = JR_BOOT407_STAGE_NONE;
        status->stage_name = name;
    }
    return error;
}

/* Verified Garmin 4.07 native services. Host tests may replace the hooks
 * below to exercise the provider without mapped firmware memory. */
static uintptr_t default_current_task(void)
{
    return *(volatile uintptr_t *)(uintptr_t)0x81135f18u;
}

static uint32_t default_tick_getter(void)
{
    uint32_t (*get)(void) = (uint32_t (*)(void))(uintptr_t)0x801b06f1u;
    return get();
}

static int default_create_task(const uintptr_t descriptor[6],
                               uintptr_t *handle)
{
    typedef uintptr_t (*create_fn)(const void *);
    create_fn create = (create_fn)(uintptr_t)0x801af711u;
    uintptr_t result;
    if (!descriptor || !handle) return 0;
#if UINTPTR_MAX == UINT32_MAX
    result = create(descriptor);
#else
    uint32_t words[6];
    for (unsigned i = 0; i < 6; i++) words[i] = (uint32_t)descriptor[i];
    result = create(words);
#endif
    if (!result) return 0;
    *handle = result;
    return 1;
}

static void default_sem_init(void *sem, uint32_t count)
{
    void (*init)(void *, uint32_t) =
        (void (*)(void *, uint32_t))(uintptr_t)0x8028a005u;
    init(sem, count);
}

static int default_sem_take(void *sem, uint32_t ticks)
{
    int (*take)(void *, uint32_t *, uint32_t) =
        (int (*)(void *, uint32_t *, uint32_t))(uintptr_t)0x8028a985u;
    return take(sem, NULL, ticks);
}

static void default_sem_close(void *sem)
{
    void (*close)(void *) = (void (*)(void *))(uintptr_t)0x80289e19u;
    close(sem);
}

static int default_mutex_take(j407_abi_mutex *mutex)
{
    int (*take)(void *, uint32_t, void *, uint32_t) =
        (int (*)(void *, uint32_t, void *, uint32_t))(uintptr_t)0x801b02a5u;
    return take(mutex, UINT32_MAX, NULL, 1);
}

static struct jr_provider407_task *find_task(struct jr_provider407 *p,
                                             uintptr_t handle)
{
    if (!p || !handle) return NULL;
    for (unsigned i = 0; i < JR_PROVIDER407_TASKS; i++) {
        struct jr_provider407_task *t = &p->tasks[i];
        if (t->used && t->handle == handle) return t;
    }
    return NULL;
}

static int provider_gate_admit(void *ctx)
{
    struct jr_provider407 *p = ctx;
    uintptr_t current;
    if (!p || !p->active || p->exited || !p->current_task) return 0;
    current = p->current_task();
    if (!current) return 0;
    if (current == p->boot_task) return 1;
    for (unsigned i = 0; i < JR_PROVIDER407_TASKS; i++) {
        struct jr_provider407_task *t = &p->tasks[i];
        if (t->used && t->handle == current) return 1;
    }
    return 0;
}

/* Allocator over the provider arena. Allocations are 16-byte aligned and
 * coalesced on free; no libc allocation is used. */
static void allocator_init(struct jr_provider407 *p)
{
    struct jr_provider407_alloc_hdr *h =
        (struct jr_provider407_alloc_hdr *)(void *)p->alloc_arena;
    atomic_store_explicit(&p->alloc_lock, 0, memory_order_relaxed);
    h->size = JR_PROVIDER407_ALLOC_ARENA;
    h->used = 0;
    h->magic = JR_PROVIDER407_ALLOC_MAGIC;
    h->pad = 0;
}

static void *provider_alloc(void *ctx, size_t size)
{
    struct jr_provider407 *p = ctx;
    uint32_t need;
    unsigned guard = 0;
    if (!p || size == 0 || size > JR_PROVIDER407_ALLOC_ARENA - 16u)
        return NULL;
    need = (uint32_t)size;
    need = (need + 15u) & ~15u;
    if (need > JR_PROVIDER407_ALLOC_ARENA - 16u) return NULL;
    need += 16u;
    while (atomic_exchange_explicit(&p->alloc_lock, 1,
                                    memory_order_acquire)) {
        if (++guard > 1000000u) return NULL;
    }
    void *result = NULL;
    uint32_t offset = 0;
    while (offset + 16u <= JR_PROVIDER407_ALLOC_ARENA && guard < 4096u) {
        struct jr_provider407_alloc_hdr *h =
            (struct jr_provider407_alloc_hdr *)(void *)
            (p->alloc_arena + offset);
        if (h->magic != JR_PROVIDER407_ALLOC_MAGIC ||
            h->size < 16u || (h->size & 15u) ||
            h->size > JR_PROVIDER407_ALLOC_ARENA - offset) break;
        if (!h->used && h->size >= need) {
            if (h->size - need >= 32u) {
                uint32_t next = offset + need;
                struct jr_provider407_alloc_hdr *n =
                    (struct jr_provider407_alloc_hdr *)(void *)
                    (p->alloc_arena + next);
                n->size = h->size - need;
                n->used = 0;
                n->magic = JR_PROVIDER407_ALLOC_MAGIC;
                n->pad = 0;
                h->size = need;
            }
            h->used = 1;
            result = p->alloc_arena + offset + 16u;
            break;
        }
        offset += h->size;
        guard++;
    }
    atomic_store_explicit(&p->alloc_lock, 0, memory_order_release);
    return result;
}

static void provider_free(void *ctx, void *ptr)
{
    struct jr_provider407 *p = ctx;
    if (!p || !ptr) return;
    uintptr_t base = (uintptr_t)p->alloc_arena;
    uintptr_t end = base + JR_PROVIDER407_ALLOC_ARENA;
    uintptr_t addr = (uintptr_t)ptr;
    if (addr < base + 16u || addr > end || ((addr - base) & 15u))
        return;
    while (atomic_exchange_explicit(&p->alloc_lock, 1,
                                    memory_order_acquire)) {
    }
    uint32_t target = (uint32_t)(addr - base - 16u);
    uint32_t offset = 0;
    int found = 0;
    while (offset + 16u <= JR_PROVIDER407_ALLOC_ARENA) {
        struct jr_provider407_alloc_hdr *h =
            (struct jr_provider407_alloc_hdr *)(void *)
            (p->alloc_arena + offset);
        if (h->magic != JR_PROVIDER407_ALLOC_MAGIC ||
            h->size < 16u || (h->size & 15u) ||
            h->size > JR_PROVIDER407_ALLOC_ARENA - offset) break;
        if (offset == target) {
            if (!h->used) break;
            h->used = 0;
            found = 1;
            break;
        }
        offset += h->size;
    }
    if (found) {
        offset = 0;
        while (offset + 16u <= JR_PROVIDER407_ALLOC_ARENA) {
            struct jr_provider407_alloc_hdr *h =
                (struct jr_provider407_alloc_hdr *)(void *)
                (p->alloc_arena + offset);
            if (h->magic != JR_PROVIDER407_ALLOC_MAGIC ||
                h->size < 16u || (h->size & 15u) ||
                h->size > JR_PROVIDER407_ALLOC_ARENA - offset) break;
            if (!h->used && offset + h->size + 16u <=
                JR_PROVIDER407_ALLOC_ARENA) {
                uint32_t next = offset + h->size;
                struct jr_provider407_alloc_hdr *n =
                    (struct jr_provider407_alloc_hdr *)(void *)
                    (p->alloc_arena + next);
                if (n->magic == JR_PROVIDER407_ALLOC_MAGIC &&
                    !n->used && !(n->size & 15u) &&
                    n->size >= 16u &&
                    n->size <= JR_PROVIDER407_ALLOC_ARENA - next) {
                    h->size += n->size;
                    n->magic = 0;
                    continue;
                }
            }
            offset += h->size;
        }
    }
    atomic_store_explicit(&p->alloc_lock, 0, memory_order_release);
}

/* Hardware entropy source: Garmin 4.07 RNG register window. The integrated
 * provider polls 0x480a0004 until ready (zero) then reads 0x480a0000. */
static int rng_read_raw(struct jr_provider407 *p, uint32_t address,
                        uint32_t *value)
{
    if (!p || !value || !p->rng_data || !p->rng_status) return 0;
    if (address == (uint32_t)JR_PROVIDER407_RNG_DATA) {
        *value = *p->rng_data;
        memory_barrier();
        return 1;
    }
    if (address == (uint32_t)JR_PROVIDER407_RNG_STATUS) {
        *value = *p->rng_status;
        memory_barrier();
        return 1;
    }
    return 0;
}

static void rng_delay_raw(struct jr_provider407 *p)
{
    if (!p || !p->tick_getter) return;
    uint32_t start = p->tick_getter();
    for (volatile uint32_t i = 0; i < 100000u; i++) {
        if (p->tick_getter() != start) return;
#if defined(__arm__) || defined(__thumb__)
        __asm__ volatile("nop");
#endif
    }
}

static int rng_check1(void *ctx)
{
    struct jr_provider407 *p = ctx;
    return p && p->active && p->rng_data && p->rng_status;
}

static int rng_check2(void *ctx)
{
    struct jr_provider407 *p = ctx;
    uint32_t status;
    if (!rng_read_raw(p, JR_PROVIDER407_RNG_STATUS, &status)) return 0;
    return status != UINT32_MAX;
}

static int rng_check3(void *ctx)
{
    struct jr_provider407 *p = ctx;
    for (unsigned i = 0; i < 100u; i++) {
        uint32_t status;
        if (!rng_read_raw(p, JR_PROVIDER407_RNG_STATUS, &status)) return 0;
        if (!status) return 1;
        rng_delay_raw(p);
    }
    return 0;
}

static int rng_hw_read32(void *ctx, uint32_t address, uint32_t *value)
{
    return rng_read_raw(ctx, address, value);
}

static void rng_hw_delay(void *ctx)
{
    rng_delay_raw(ctx);
}

static void rng_init(struct jr_provider407 *p)
{
    clear_bytes(&p->rng_driver, sizeof p->rng_driver);
    p->rng_hw.ctx = p;
    p->rng_hw.check1 = rng_check1;
    p->rng_hw.check2 = rng_check2;
    p->rng_hw.check3 = rng_check3;
    p->rng_hw.read32 = rng_hw_read32;
    p->rng_hw.delay = rng_hw_delay;
    p->rng_data = (volatile uint32_t *)(uintptr_t)JR_PROVIDER407_RNG_DATA;
    p->rng_status =
        (volatile uint32_t *)(uintptr_t)JR_PROVIDER407_RNG_STATUS;
}

/* 4.07 task provider. Descriptor layout matches 0x801af710:
 *   +0x00 entry, +0x04 task field, +0x08 stack top,
 *   +0x0c byte0 flags / byte1 / byte2 priority, +0x10 field, +0x14 arg.
 * The task control block occupies the top 0xa0 bytes of the stack and the
 * saved initial context receives arg in r0. */
static uint32_t provider_task_entry(void *arg)
{
    struct jr_provider407_task *t = arg;
    struct jr_provider407 *p = t ? t->owner : NULL;
    if (!p || !t->used) return 0;
    if (t->fn) (void)t->fn(t->arg);
    memory_barrier();
    t->finished = 1;
    if (p->interface.gate.admit)
        (void)j407_bind_sem_signal(t->semaphore, NULL,
                                   &p->interface.gate);
    return 0;
}

static void *provider_task_create(void *ctx, const char *name,
                                  uint32_t (*fn)(void *), void *arg,
                                  uint8_t priority, uint32_t stack_size)
{
    struct jr_provider407 *p = ctx;
    struct jr_provider407_task *slot = NULL;
    (void)name;
    if (!p || !p->active || !p->ready || !fn || !p->create_task_fn ||
        !p->sem_init_fn || !p->sem_close_fn || !p->current_task)
        return NULL;
    if (stack_size < (uint32_t)JR_PROVIDER407_TASK_MIN_STACK ||
        stack_size > (uint32_t)JR_PROVIDER407_TASK_STACK)
        return NULL;
    for (unsigned i = 0; i < JR_PROVIDER407_TASKS; i++) {
        if (!p->tasks[i].used) {
            slot = &p->tasks[i];
            break;
        }
    }
    if (!slot) return NULL;
    clear_bytes(slot, sizeof *slot);
    slot->owner = p;
    slot->fn = fn;
    slot->arg = arg;
    slot->stack_base = slot->stack;
    slot->stack_words = stack_size / 4u;
    p->sem_init_fn(slot->semaphore, 0);
    if (slot->semaphore[6] != JR_PROVIDER407_SEM_MAGIC) {
        clear_bytes(slot, sizeof *slot);
        return NULL;
    }
    uintptr_t base = (uintptr_t)slot->stack;
    uintptr_t top = (base + (uintptr_t)stack_size) & ~(uintptr_t)7u;
    uintptr_t expected = (top - JR_PROVIDER407_TASK_STACK_OFFSET) &
                         ~(uintptr_t)7u;
    if (expected < base + JR_PROVIDER407_TASK_STACK_OFFSET ||
        expected >= top) {
        p->sem_close_fn(slot->semaphore);
        clear_bytes(slot, sizeof *slot);
        return NULL;
    }
    uintptr_t descriptor[6];
    descriptor[0] = (uintptr_t)&provider_task_entry;
    descriptor[1] = 0;
    descriptor[2] = top;
    descriptor[3] = ((uintptr_t)priority & 0xffu) << 16;
    descriptor[4] = 0;
    descriptor[5] = (uintptr_t)slot;
    slot->handle = expected;
    slot->used = 1;
    slot->finished = 0;
    uintptr_t handle = 0;
    if (!p->create_task_fn(descriptor, &handle) || handle != expected) {
        p->sem_close_fn(slot->semaphore);
        clear_bytes(slot, sizeof *slot);
        return NULL;
    }
    return (void *)handle;
}

static uint32_t timeout_to_ticks(struct jr_provider407 *p, uint32_t timeout)
{
    if (!timeout || timeout == UINT32_MAX) return UINT32_MAX;
    if (!p->tick_hz) return 0;
    uint64_t ticks = ((uint64_t)timeout * (uint64_t)p->tick_hz + 999u) /
                     1000u;
    if (ticks > UINT32_MAX) return UINT32_MAX;
    if (!ticks) ticks = 1;
    return (uint32_t)ticks;
}

static int provider_task_wait(void *ctx, void *task, uint32_t *reason,
                              uint32_t timeout)
{
    struct jr_provider407 *p = ctx;
    struct jr_provider407_task *slot =
        find_task(p, (uintptr_t)task);
    if (reason) *reason = 0;
    if (!p || !p->active || !slot || !p->sem_take_fn) return -1;
    uint32_t ticks = timeout_to_ticks(p, timeout);
    if (!ticks) return -1;
    int rc = p->sem_take_fn(slot->semaphore, ticks);
    if (rc == 0 && slot->finished) {
        if (reason) *reason = 0;
        return 0;
    }
    if (reason) *reason = rc == 2 ? 1 : 2;
    return -1;
}

static void provider_task_destroy(void *ctx, void *task)
{
    struct jr_provider407 *p = ctx;
    struct jr_provider407_task *slot =
        find_task(p, (uintptr_t)task);
    if (!p || !slot) return;
    if (p->sem_close_fn) p->sem_close_fn(slot->semaphore);
    clear_bytes(slot, offsetof(struct jr_provider407_task, stack));
}

static void *provider_task_current(void *ctx)
{
    struct jr_provider407 *p = ctx;
    if (!p || !p->active || !p->current_task) return NULL;
    return (void *)p->current_task();
}

/* Platform table (13 slots): mutexes, condition variables, clock, sleep and
 * thread adapter. */
static struct jr_provider407 *platform_provider(void)
{
    return active_provider && active_provider->active ?
        active_provider : NULL;
}

static void *platform_mutex_create(void)
{
    struct jr_provider407 *p = platform_provider();
    if (!p) return NULL;
    for (unsigned i = 0; i < JR_PROVIDER407_MUTEX_POOL; i++) {
        struct jr_provider407_mutex *m = &p->mutexes[i];
        if (m->used) continue;
        clear_bytes(m, sizeof *m);
        if (!j407_bind_mutex(&m->mutex, &p->interface.gate)) return NULL;
        m->used = 1;
        return m;
    }
    return NULL;
}

static int platform_mutex_destroy(void *handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_mutex *m = handle;
    if (!p || !m || !m->used) return 22;
    if (m->mutex.raw.words[2] || (m->mutex.raw.words[5] & 65535u))
        return 16;
    m->mutex.ops = NULL;
    m->used = 0;
    return 0;
}

static int platform_mutex_lock(void *handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_mutex *m = handle;
    if (!p || !m || !m->used || !p->mutex_take_fn) return 22;
    uintptr_t tid = p->current_task ? p->current_task() : 0;
    if (!tid) return 22;
    if (m->mutex.raw.words[2] == tid) return 16;
    int rc = p->mutex_take_fn(&m->mutex);
    if (rc) return rc;
    if (m->mutex.raw.words[2] != tid) return 16;
    return 0;
}

static int platform_mutex_unlock(void *handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_mutex *m = handle;
    if (!p || !m || !m->used) return 22;
    return j407_bind_unlock(&m->mutex, &p->interface.gate) ? 0 : 16;
}

static int platform_mutex_trylock(void *handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_mutex *m = handle;
    if (!p || !m || !m->used) return 22;
    return j407_abi_try(&m->mutex) ? 0 : 1;
}

static void *platform_cv_create(void)
{
    struct jr_provider407 *p = platform_provider();
    if (!p) return NULL;
    for (unsigned i = 0; i < JR_PROVIDER407_CV_POOL; i++) {
        struct jr_provider407_cv *v = &p->conditions[i];
        if (v->used) continue;
        clear_bytes(v, sizeof *v);
        p->sem_init_fn(v->semaphore, 0);
        if (v->semaphore[6] != JR_PROVIDER407_SEM_MAGIC) return NULL;
        v->used = 1;
        return v;
    }
    return NULL;
}

static int platform_cv_destroy(void *handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_cv *v = handle;
    if (!p || !v || !v->used) return 22;
    if (atomic_load(&v->waiters) || v->semaphore[3] || v->semaphore[7])
        return 16;
    p->sem_close_fn(v->semaphore);
    v->used = 0;
    return 0;
}

static int platform_cv_wait(void *cv_handle, void *mutex_handle)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_cv *v = cv_handle;
    struct jr_provider407_mutex *m = mutex_handle;
    if (!p || !v || !v->used || !m || !m->used) return 22;
    uintptr_t tid = p->current_task ? p->current_task() : 0;
    if (!tid || m->mutex.raw.words[2] != tid) return 22;
    atomic_fetch_add(&v->waiters, 1);
    if (platform_mutex_unlock(m)) {
        atomic_fetch_sub(&v->waiters, 1);
        return 22;
    }
    int wait = p->sem_take_fn(v->semaphore, UINT32_MAX);
    atomic_fetch_sub(&v->waiters, 1);
    int relock = platform_mutex_lock(m);
    return wait || relock ? 16 : 0;
}

static int platform_cv_notify(void *handle, int all)
{
    struct jr_provider407 *p = platform_provider();
    struct jr_provider407_cv *v = handle;
    if (!p || !v || !v->used) return 22;
    uint32_t waiters = atomic_load(&v->waiters);
    if (!waiters) return 0;
    if (!all) waiters = 1;
    for (uint32_t i = 0; i < waiters; i++)
        if (!j407_bind_sem_signal(v->semaphore, NULL,
                                  &p->interface.gate))
            return 16;
    return 0;
}

static uint32_t platform_monotonic_ms(void)
{
    struct jr_provider407 *p = platform_provider();
    if (!p || !p->tick_getter || !p->time.hz) return 0;
    uint64_t ms = 0;
    if (j407_time_update(&p->time, p->tick_getter(), &ms) != 1)
        return 0;
    return (uint32_t)ms;
}

static int platform_sleep_ms(uint32_t ms)
{
    struct jr_provider407 *p = platform_provider();
    if (!p) return -1;
    if (!ms) return 0;
    uint32_t ticks = timeout_to_ticks(p, ms);
    if (!ticks) return -1;
    _Alignas(8) uint32_t sem[JR_PROVIDER407_SEM_WORDS];
    clear_bytes(sem, sizeof sem);
    p->sem_init_fn(sem, 0);
    if (sem[6] != JR_PROVIDER407_SEM_MAGIC) return -1;
    int rc = p->sem_take_fn(sem, ticks);
    p->sem_close_fn(sem);
    return (rc == 0 || rc == 2) ? 0 : -1;
}

static void *platform_thread_create(uint32_t (*entry)(void *), void *arg,
                                    uint32_t stack_size)
{
    struct jr_provider407 *p = platform_provider();
    if (!p || !entry) return NULL;
    return provider_task_create(p, "thread", entry, arg, 0x42u, stack_size);
}

static int platform_thread_join(void *handle, uint32_t timeout)
{
    struct jr_provider407 *p = platform_provider();
    if (!p) return -1;
    uint32_t reason = 0;
    return provider_task_wait(p, handle, &reason, timeout);
}

/* Runtime table (8 slots): thread identity and newlib syscall hooks. */
static void *runtime_provider(void)
{
    return active_provider && active_provider->active ?
        active_provider : NULL;
}

static uintptr_t runtime_self(void)
{
    if (!runtime_provider()) return 0;
    return j407_self();
}

static int runtime_yield(void)
{
    if (!runtime_provider()) return -1;
#if defined(__arm__) || defined(__thumb__)
    __asm__ volatile("yield" ::: "memory");
#endif
    return 0;
}

static void runtime_exit(int status)
{
    (void)status;
    struct jr_provider407 *p = runtime_provider();
    if (p) {
        p->active = 0;
        p->ready = 0;
        p->exited = 1;
    }
    for (;;) {
#if defined(__arm__) || defined(__thumb__)
        __asm__ volatile("yield" ::: "memory");
#endif
    }
}

static int runtime_getpid(void)
{
    return runtime_provider() ? 1 : 0;
}

static unsigned runtime_getid(int which)
{
    (void)which;
    return 0;
}

static int runtime_link(const char *oldpath, const char *newpath)
{
    (void)oldpath;
    (void)newpath;
    return -1;
}

static int runtime_unlink(const char *path)
{
    (void)path;
    return -1;
}

static int runtime_truncate(const char *path, uint32_t length)
{
    (void)path;
    (void)length;
    return -1;
}

/* I/O table (9 slots): POSIX-style descriptor hooks. No filesystem or
 * storage driver is owned by the boot provider yet; unsupported operations
 * return -1 instead of pretending success. */
static int io_open(const char *path, int flags, int mode)
{
    (void)path;
    (void)flags;
    (void)mode;
    return -1;
}

static int io_close(int fd)
{
    (void)fd;
    return -1;
}

static int io_read(int fd, void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return -1;
}

static int io_write(int fd, const void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return -1;
}

static int io_seek(int fd, int offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    return -1;
}

static int io_stat(const char *path, void *status)
{
    (void)path;
    (void)status;
    return -1;
}

static int io_fstat(int fd, void *status)
{
    (void)fd;
    (void)status;
    return -1;
}

static int io_isatty(int fd)
{
    (void)fd;
    return 0;
}

static int io_time(int *out)
{
    if (!runtime_provider()) return 0;
    int seconds = (int)(platform_monotonic_ms() / 1000u);
    if (out) *out = seconds;
    return seconds;
}

static void build_interface(struct jr_provider407 *p)
{
    struct jr_boot407_interface *i = &p->interface;
    clear_bytes(i, sizeof *i);
    i->tasks.ctx = p;
    i->tasks.create = provider_task_create;
    i->tasks.wait = provider_task_wait;
    i->tasks.destroy_finished = provider_task_destroy;
    i->tasks.current = provider_task_current;
    i->allocator.ctx = p;
    i->allocator.alloc = provider_alloc;
    i->allocator.free = provider_free;
    i->gate.admit = provider_gate_admit;
    i->gate.ctx = p;
    i->entropy = j407_rng_entropy;
    i->entropy_ctx = p;
    i->tick_hz = p->tick_hz;
    i->runtime_slots[0] = (uintptr_t)runtime_self;
    i->runtime_slots[1] = (uintptr_t)runtime_yield;
    i->runtime_slots[2] = (uintptr_t)runtime_exit;
    i->runtime_slots[3] = (uintptr_t)runtime_getpid;
    i->runtime_slots[4] = (uintptr_t)runtime_getid;
    i->runtime_slots[5] = (uintptr_t)runtime_link;
    i->runtime_slots[6] = (uintptr_t)runtime_unlink;
    i->runtime_slots[7] = (uintptr_t)runtime_truncate;
    i->platform_slots[0] = (uintptr_t)platform_mutex_create;
    i->platform_slots[1] = (uintptr_t)platform_mutex_destroy;
    i->platform_slots[2] = (uintptr_t)platform_mutex_lock;
    i->platform_slots[3] = (uintptr_t)platform_mutex_unlock;
    i->platform_slots[4] = (uintptr_t)platform_mutex_trylock;
    i->platform_slots[5] = (uintptr_t)platform_cv_create;
    i->platform_slots[6] = (uintptr_t)platform_cv_destroy;
    i->platform_slots[7] = (uintptr_t)platform_cv_notify;
    i->platform_slots[8] = (uintptr_t)platform_cv_wait;
    i->platform_slots[9] = (uintptr_t)platform_monotonic_ms;
    i->platform_slots[10] = (uintptr_t)platform_sleep_ms;
    i->platform_slots[11] = (uintptr_t)platform_thread_create;
    i->platform_slots[12] = (uintptr_t)platform_thread_join;
    i->io_slots[0] = (uintptr_t)io_open;
    i->io_slots[1] = (uintptr_t)io_close;
    i->io_slots[2] = (uintptr_t)io_read;
    i->io_slots[3] = (uintptr_t)io_write;
    i->io_slots[4] = (uintptr_t)io_seek;
    i->io_slots[5] = (uintptr_t)io_stat;
    i->io_slots[6] = (uintptr_t)io_fstat;
    i->io_slots[7] = (uintptr_t)io_isatty;
    i->io_slots[8] = (uintptr_t)io_time;
}

int jr_provider407_prepare(struct jr_provider407 *p,
                           const struct jr_provider407_boot_input *input,
                           struct jr_boot407_status *status)
{
    if (!p || !input)
        return provider_fail(status, JR_PROVIDER407_ERR_INPUT,
                             "provider-input");
    clear_bytes(p, sizeof *p);
    p->tick_getter = input->tick_getter ? input->tick_getter :
        default_tick_getter;
    p->current_task = input->current_task ? input->current_task :
        default_current_task;
    p->create_task_fn = input->create_task ? input->create_task :
        default_create_task;
    p->sem_init_fn = default_sem_init;
    p->sem_take_fn = default_sem_take;
    p->sem_close_fn = default_sem_close;
    p->mutex_take_fn = default_mutex_take;
    uintptr_t boot_task = p->current_task();
    if (!boot_task)
        return provider_fail(status, JR_PROVIDER407_ERR_STATE,
                             "provider-task");
    p->boot_task = boot_task;
    if (!input->reference_ms || !input->reference_ticks ||
        input->reference_ticks > 0x7fffffffu)
        return provider_fail(status, JR_PROVIDER407_ERR_CLOCK,
                             "provider-clock");
    uint32_t hz = 0;
    if (!j407_calibrate_ticks(input->reference_ticks,
                              input->reference_ms, &hz) || !hz)
        return provider_fail(status, JR_PROVIDER407_ERR_CLOCK,
                             "provider-clock");
    p->tick_hz = hz;
    p->time.hz = hz;
    rng_init(p);
    allocator_init(p);
    p->active = 1;
    active_provider = p;
    if (!j407_platform_attach(&p->device.native.profile.services,
                              &p->rng_driver, &p->rng_hw)) {
        p->active = 0;
        if (active_provider == p) active_provider = NULL;
        return provider_fail(status, JR_PROVIDER407_ERR_ENTROPY,
                             "provider-entropy");
    }
    build_interface(p);
    p->ready = 1;
    return 0;
}

const struct jr_boot407_interface *jr_provider407_interface(
    const struct jr_provider407 *p)
{
    return p && p->active && p->ready ? &p->interface : NULL;
}

int jr_provider407_boot(struct jr_provider407 *p,
                        const struct jr_provider407_boot_input *input,
                        struct jr_front_client *client,
                        const struct jr_front_config *front,
                        struct jr_boot407_status *status)
{
    if (!p || !input || !client || !front)
        return provider_fail(status, JR_PROVIDER407_ERR_INPUT,
                             "provider-input");
    int prepared = jr_provider407_prepare(p, input, status);
    if (prepared) return prepared;
    int result = jr_boot407_cold_start(&p->device, &p->interface,
                                       client, front, status);
    if (result != 0) {
        p->active = 0;
        p->ready = 0;
        if (active_provider == p) active_provider = NULL;
        return result;
    }
    return 0;
}

void jr_provider407_shutdown(struct jr_provider407 *p)
{
    if (!p) return;
    p->active = 0;
    p->ready = 0;
    if (active_provider == p) active_provider = NULL;
}

int jr_provider407_ready(const struct jr_provider407 *p)
{
    return p && p->active && p->ready ? 1 : 0;
}

uint32_t jr_provider407_tick_hz(const struct jr_provider407 *p)
{
    return p ? p->tick_hz : 0;
}
