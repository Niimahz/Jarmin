#include "native407.h"

/* Verified Garmin 4.07 stock RTOS entry points (see usb/stock407.c). The
 * native bindings own the raw mutex; the blocking take and counting semaphore
 * calls stay here so service callbacks do not depend on test fixtures. */
extern int j407_bind_sem_signal(void *, uint32_t *, const j407_native_gate *);
static struct jr_native407 *active;

static int stock_mutex_take(j407_abi_mutex *m)
{
    int (*take)(void *, uint32_t, void *, uint32_t) =
        (int (*)(void *, uint32_t, void *, uint32_t))(uintptr_t)0x801b02a5u;
    return take(m, UINT32_MAX, NULL, 1);
}

static void stock_sem_init(uint32_t *s, uint32_t count)
{
    void (*init)(void *, uint32_t) =
        (void (*)(void *, uint32_t))(uintptr_t)0x8028a005u;
    init(s, count);
}

static int stock_sem_take(uint32_t *s)
{
    int (*take)(void *, uint32_t *, uint32_t) =
        (int (*)(void *, uint32_t *, uint32_t))(uintptr_t)0x8028a985u;
    return take(s, NULL, UINT32_MAX);
}

static void stock_sem_close(uint32_t *s)
{
    void (*close)(void *) = (void (*)(void *))(uintptr_t)0x80289e19u;
    close(s);
}

static int live_mutex(struct jr_native407 *s, void *p)
{
    struct jr_native407_mutex *m = p;
    return s && m && m >= s->mutexes &&
        m < s->mutexes + JR_NATIVE407_MUTEX_POOL && m->used;
}

static int live_cv(struct jr_native407 *s, void *p)
{
    struct jr_native407_cv *v = p;
    return s && v && v >= s->conditions &&
        v < s->conditions + JR_NATIVE407_CV_POOL && v->used &&
        v->semaphore[6] == 0x0af1a323u;
}

static uintptr_t native_thread_id(void *ctx)
{
    struct jr_native407 *s = ctx;
    if (!s || !s->prepared || !s->anchor.ops || !s->anchor.ops->task)
        return 0;
    if (s->gate.admit && s->gate.admit(s->gate.ctx) != 1) return 0;
    return s->anchor.ops->task();
}

static void native_yield(void *ctx)
{
    (void)ctx;
#if defined(__arm__) || defined(__thumb__)
    __asm__ volatile("yield" ::: "memory");
#else
    __asm__ volatile("" ::: "memory");
#endif
}

static int native_entropy(void *ctx, uint8_t *out, size_t n)
{
    struct jr_native407 *s = ctx;
    if (!s || !s->entropy || !out || !n) return 0;
    return s->entropy(s->entropy_ctx, out, n) == 1 ? 1 : 0;
}

static void *native_mutex_new(void *ctx)
{
    struct jr_native407 *s = ctx;
    if (!s || !s->prepared) return NULL;
    for (unsigned i = 0; i < JR_NATIVE407_MUTEX_POOL; ++i) {
        struct jr_native407_mutex *m = &s->mutexes[i];
        if (m->used) continue;
        for (unsigned w = 0; w < 6; ++w) m->mutex.raw.words[w] = 0;
        m->mutex.ops = NULL;
        if (!j407_bind_mutex(&m->mutex, &s->gate)) return NULL;
        m->used = 1;
        return m;
    }
    return NULL;
}

static int native_mutex_free(void *ctx, void *p)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_mutex *m = p;
    if (!live_mutex(s, p)) return 22;
    if (m->mutex.raw.words[2]) return 16;
    m->mutex.ops = NULL;
    m->used = 0;
    return 0;
}

static int native_mutex_lock(void *ctx, void *p)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_mutex *m = p;
    if (!live_mutex(s, p)) return 22;
    uintptr_t tid = native_thread_id(s);
    if (!tid) return 22;
    if (m->mutex.raw.words[2] == tid) return 16;
    int rc = stock_mutex_take(&m->mutex);
    if (rc || m->mutex.raw.words[2] != tid) return 16;
    return 0;
}

static int native_mutex_unlock(void *ctx, void *p)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_mutex *m = p;
    if (!live_mutex(s, p)) return 22;
    return j407_bind_unlock(&m->mutex, &s->gate) ? 0 : 16;
}

static void *native_cv_new(void *ctx)
{
    struct jr_native407 *s = ctx;
    if (!s || !s->prepared) return NULL;
    for (unsigned i = 0; i < JR_NATIVE407_CV_POOL; ++i) {
        struct jr_native407_cv *v = &s->conditions[i];
        if (v->used) continue;
        for (unsigned w = 0; w < 8; ++w) v->semaphore[w] = 0;
        atomic_store(&v->waiters, 0);
        stock_sem_init(v->semaphore, 0);
        if (v->semaphore[6] != 0x0af1a323u) return NULL;
        v->used = 1;
        return v;
    }
    return NULL;
}

static int native_cv_free(void *ctx, void *p)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_cv *v = p;
    if (!live_cv(s, p)) return 22;
    if (atomic_load(&v->waiters) || v->semaphore[3] || v->semaphore[7])
        return 16;
    stock_sem_close(v->semaphore);
    v->used = 0;
    return 0;
}

static int native_cv_wait(void *ctx, void *cv, void *mutex)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_cv *v = cv;
    struct jr_native407_mutex *m = mutex;
    if (!live_cv(s, cv) || !live_mutex(s, mutex)) return 22;
    uintptr_t tid = native_thread_id(s);
    if (!tid || m->mutex.raw.words[2] != tid) return 22;
    atomic_fetch_add(&v->waiters, 1);
    if (native_mutex_unlock(s, mutex)) {
        atomic_fetch_sub(&v->waiters, 1);
        return 22;
    }
    int wait = stock_sem_take(v->semaphore);
    atomic_fetch_sub(&v->waiters, 1);
    int relock = native_mutex_lock(s, mutex);
    return wait || relock ? 16 : 0;
}

static int native_cv_notify(void *ctx, void *cv, int all)
{
    struct jr_native407 *s = ctx;
    struct jr_native407_cv *v = cv;
    if (!live_cv(s, cv)) return 22;
    uint32_t wake = atomic_load(&v->waiters);
    if (!wake) return 0;
    if (!all) wake = 1;
    for (uint32_t i = 0; i < wake; ++i)
        if (!j407_bind_sem_signal(v->semaphore, NULL, &s->gate)) return 16;
    return 0;
}

static int verify_scheduler(void *ctx)
{
    (void)ctx;
    struct jr_native407 *s = active;
    if (!s || !s->prepared || !native_thread_id(s)) return 0;
    void *m = native_mutex_new(s);
    if (!m) return 0;
    if (native_mutex_lock(s, m) || native_mutex_unlock(s, m) ||
        native_mutex_free(s, m)) return 0;
    void *cv = native_cv_new(s);
    if (!cv) return 0;
    if (native_cv_free(s, cv)) return 0;
    return 1;
}

static int verify_entropy(void *ctx)
{
    (void)ctx;
    struct jr_native407 *s = active;
    uint8_t sample[16];
    if (!s || !s->prepared) return 0;
    return native_entropy(s, sample, sizeof sample);
}

int jr_native407_prepare(struct jr_native407 *s, j407_native_gate gate,
                         jr_native407_entropy entropy, void *entropy_ctx,
                         uint32_t tick_hz)
{
    if (!s || !gate.admit || !entropy || !tick_hz || s->prepared || active)
        return -1;
    s->gate = gate;
    s->entropy = entropy;
    s->entropy_ctx = entropy_ctx;
    for (unsigned w = 0; w < 6; ++w) s->anchor.raw.words[w] = 0;
    s->anchor.ops = NULL;
    for (unsigned i = 0; i < JR_NATIVE407_MUTEX_POOL; ++i) {
        for (unsigned w = 0; w < 6; ++w) s->mutexes[i].mutex.raw.words[w] = 0;
        s->mutexes[i].mutex.ops = NULL;
        s->mutexes[i].used = 0;
    }
    for (unsigned i = 0; i < JR_NATIVE407_CV_POOL; ++i) {
        for (unsigned w = 0; w < 8; ++w) s->conditions[i].semaphore[w] = 0;
        atomic_store(&s->conditions[i].waiters, 0);
        s->conditions[i].used = 0;
    }
    if (!j407_bind_mutex(&s->anchor, &s->gate) || !s->anchor.ops ||
        !s->anchor.ops->task || !s->anchor.ops->task()) return -1;
    j407_services *v = &s->profile.services;
    v->version = 1;
    v->size = (uint32_t)sizeof *v;
    v->ctx = s;
    v->thread_id = native_thread_id;
    v->yield = native_yield;
    v->entropy = native_entropy;
    v->mutex_new = native_mutex_new;
    v->mutex_free = native_mutex_free;
    v->mutex_lock = native_mutex_lock;
    v->mutex_unlock = native_mutex_unlock;
    v->cv_new = native_cv_new;
    v->cv_free = native_cv_free;
    v->cv_wait = native_cv_wait;
    v->cv_notify = native_cv_notify;
    s->profile.gate = gate;
    s->profile.tick_hz = tick_hz;
    s->profile.verify_scheduler = verify_scheduler;
    s->profile.verify_entropy = verify_entropy;
    s->prepared = 1;
    active = s;
    return 0;
}

int jr_native407_start(struct jr_native407 *s, const struct jr_boot407 *boot,
                       struct jr_front_client *client,
                       const struct jr_front_config *front)
{
    if (!s || !s->prepared) return -10;
    return jr_start407(&s->profile, boot, client, front);
}
