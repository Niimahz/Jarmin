#include "usbguard407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int stream_receive(void *, uint8_t *, size_t, int, size_t *);
static int stream_send(void *, const uint8_t *, size_t, size_t *);

static int valid_ops(const struct jr_usbguard407_ops *ops)
{
    if (!ops || !ops->time_ms || !ops->count_phones || !ops->board ||
        !ops->session_close || !ops->session_open || !ops->session_ready)
        return 0;
    if (!ops->board->board.finish || !ops->board->board.acquire ||
        !ops->board->board.arm) return 0;
    if (ops->slot != 1 || !ops->generation) return 0;
    if (!ops->stall_ms || !ops->retry_ms || !ops->error_limit ||
        ops->error_limit > 32 || !ops->max_resets || ops->max_resets > 32)
        return 0;
    if ((ops->restart_ms || ops->max_restarts) &&
        (!ops->restart_ms || !ops->max_restarts ||
         ops->max_restarts > 32)) return 0;
    return 1;
}

int jr_usbguard407_init(struct jr_usbguard407 *g,
                        const struct jr_usbguard407_ops *ops)
{
    if (!g || !valid_ops(ops)) return -1;
    clear_bytes(g, sizeof *g);
    g->ops = ops;
    g->state = JR_USBGUARD407_IDLE;
    g->active = 1;
    return 0;
}

static void fence_links(struct jr_usbguard407 *g)
{
    int in_use = 0;
    for (unsigned i = 0; i < JR_USBGUARD407_LINKS; i++) {
        if (g->links[i].active) {
            g->links[i].active = 0;
            in_use = 1;
        }
    }
    if (in_use) g->link_faults++;
}

int jr_usbguard407_bind_stream(struct jr_usbguard407 *g,
                               struct jr_device_stream *stream)
{
    if (!g || !g->active || !g->ops || !stream || !stream->receive ||
        !stream->send) return 0;
    fence_links(g);
    unsigned index = g->next_link;
    g->next_link++;
    if (g->next_link >= JR_USBGUARD407_LINKS) g->next_link = 0;
    struct jr_usbguard407_link *l = &g->links[index];
    clear_bytes(l, sizeof *l);
    g->generation++;
    if (!g->generation) g->generation = 1;
    l->owner = g;
    l->orig_ctx = stream->ctx;
    l->orig_receive = stream->receive;
    l->orig_send = stream->send;
    l->generation = g->generation;
    l->active = 1;
    stream->ctx = l;
    stream->receive = stream_receive;
    stream->send = stream_send;
    g->links_opened++;
    if (g->state == JR_USBGUARD407_IDLE)
        g->state = JR_USBGUARD407_HEALTHY;
    return 1;
}

static void trigger_fault(struct jr_usbguard407 *g, int stall)
{
    if (stall) g->stalls++;
    fence_links(g);
    if (g->state == JR_USBGUARD407_HEALTHY ||
        g->state == JR_USBGUARD407_IDLE) {
        g->faults++;
        g->state = JR_USBGUARD407_FAULT;
    }
}

static int link_ready(struct jr_usbguard407_link *l)
{
    if (!l || !l->owner) return 0;
    struct jr_usbguard407 *g = l->owner;
    if (!g->active || !g->ops || !l->active) return 0;
    if (l->generation != g->generation) return 0;
    return g->state == JR_USBGUARD407_HEALTHY ? 1 : 0;
}

static int stream_receive(void *ctx, uint8_t *buf, size_t n, int timeout,
                          size_t *used)
{
    struct jr_usbguard407_link *l = ctx;
    if (!link_ready(l) || !l->orig_receive || !used) return -1;
    struct jr_usbguard407 *g = l->owner;
    const struct jr_usbguard407_ops *o = g->ops;
    uint32_t start = o->time_ms(o->ctx);
    size_t got = 0;
    int rc = l->orig_receive(l->orig_ctx, buf, n, timeout, &got);
    uint32_t end = o->time_ms(o->ctx);
    g->reads++;
    if ((uint32_t)(end - start) > o->stall_ms) {
        g->errors++;
        trigger_fault(g, 1);
        return -1;
    }
    if (rc != 0 || got > n) {
        g->errors++;
        g->consecutive_errors++;
        trigger_fault(g, 0);
        return -1;
    }
    g->consecutive_errors = 0;
    g->last_progress_ms = end;
    g->have_progress = 1;
    *used = got;
    return 0;
}

static int stream_send(void *ctx, const uint8_t *data, size_t n, size_t *done)
{
    struct jr_usbguard407_link *l = ctx;
    if (!link_ready(l) || !l->orig_send || !done) return 0;
    struct jr_usbguard407 *g = l->owner;
    const struct jr_usbguard407_ops *o = g->ops;
    uint32_t start = o->time_ms(o->ctx);
    size_t sent = 0;
    int rc = l->orig_send(l->orig_ctx, data, n, &sent);
    uint32_t end = o->time_ms(o->ctx);
    g->writes++;
    if ((uint32_t)(end - start) > o->stall_ms) {
        g->errors++;
        trigger_fault(g, 1);
        return 0;
    }
    if (!rc || sent != n) {
        g->errors++;
        g->consecutive_errors++;
        trigger_fault(g, 0);
        return 0;
    }
    g->consecutive_errors = 0;
    g->last_progress_ms = end;
    g->have_progress = 1;
    *done = sent;
    return 1;
}

int jr_usbguard407_count(struct jr_usbguard407 *g, unsigned *count)
{
    if (!g || !g->active || !g->ops || !g->ops->count_phones || !count)
        return 0;
    if (g->state != JR_USBGUARD407_HEALTHY) return 0;
    const struct jr_usbguard407_ops *o = g->ops;
    uint32_t start = o->time_ms(o->ctx);
    unsigned found = 0;
    int ok = o->count_phones(o->ctx, &found) == 1;
    uint32_t end = o->time_ms(o->ctx);
    g->counts++;
    if ((uint32_t)(end - start) > o->stall_ms) {
        g->errors++;
        trigger_fault(g, 1);
        return 0;
    }
    if (!ok) {
        g->errors++;
        g->consecutive_errors++;
        if (g->consecutive_errors >= o->error_limit) trigger_fault(g, 0);
        return 0;
    }
    g->consecutive_errors = 0;
    g->last_progress_ms = end;
    g->have_progress = 1;
    *count = found;
    return 1;
}

static int reset_board(struct jr_usbguard407 *g)
{
    struct jr_r8_board_device *d = g->ops->board;
    if (d->owned) {
        if (!d->board.finish || d->board.finish(d) != 0) {
            g->board_failures++;
            return 0;
        }
    }
    if (!d->board.acquire ||
        d->board.acquire(d, g->ops->slot, g->ops->generation) != 0) {
        g->board_failures++;
        return 0;
    }
    if (!d->board.arm || d->board.arm(d) != 0) {
        g->board_failures++;
        return 0;
    }
    g->board_resets++;
    return 1;
}

static int preserve_and_close(struct jr_usbguard407 *g)
{
    const struct jr_usbguard407_ops *o = g->ops;
    if (o->oem_keep) {
        g->oem_keeps++;
        (void)o->oem_keep(o->ctx);
    }
    g->sessions_closed++;
    int closed = o->session_close(o->ctx) ? 1 : 0;
    if (o->oem_restore) {
        g->oem_restores++;
        (void)o->oem_restore(o->ctx);
    }
    return closed;
}

static uint32_t detach_timeout_ms(const struct jr_usbguard407_ops *o)
{
    uint32_t total = 0;
    for (unsigned i = 0; i < o->max_resets; i++) total += o->retry_ms;
    return total ? total : o->retry_ms;
}

static void start_detach(struct jr_usbguard407 *g, uint32_t now)
{
    fence_links(g);
    g->detaches++;
    if (!preserve_and_close(g)) g->errors++;
    g->detach_attempts = 0;
    g->detach_started_ms = now;
    g->retry_at_ms = now;
    g->state = JR_USBGUARD407_DETACHED;
}

static void clear_auto_restart_cycle(struct jr_usbguard407 *g)
{
    g->auto_restart_armed = 0;
    g->auto_restart_exhausted = 0;
    g->auto_restart_at_ms = 0;
    g->auto_restart_cycles = 0;
}

static void enter_failed(struct jr_usbguard407 *g, uint32_t now)
{
    g->state = JR_USBGUARD407_FAILED;
    if (!g->ops->restart_ms || !g->ops->max_restarts) {
        g->auto_restart_armed = 0;
        g->auto_restart_at_ms = 0;
        g->auto_restart_exhausted = 0;
        return;
    }
    if (g->auto_restart_cycles >= g->ops->max_restarts) {
        g->auto_restart_armed = 0;
        g->auto_restart_at_ms = 0;
        g->auto_restart_exhausted = 1;
        return;
    }
    g->auto_restart_armed = 1;
    g->auto_restart_exhausted = 0;
    g->auto_restart_at_ms = now + g->ops->restart_ms;
}

static int attempt_failed(struct jr_usbguard407 *g, uint32_t now)
{
    if (g->recovery_attempts >= g->ops->max_resets) {
        enter_failed(g, now);
        return 0;
    }
    g->state = JR_USBGUARD407_RETRY_WAIT;
    g->retry_at_ms = now;
    return 0;
}

static int start_attempt(struct jr_usbguard407 *g, uint32_t now)
{
    const struct jr_usbguard407_ops *o = g->ops;
    if (g->recovery_attempts >= o->max_resets) {
        enter_failed(g, now);
        return 0;
    }
    g->recovery_attempts++;
    fence_links(g);
    int closed = preserve_and_close(g);
    if (!closed) {
        g->reset_failures++;
        return attempt_failed(g, now);
    }
    if (!reset_board(g)) {
        g->reset_failures++;
        return attempt_failed(g, now);
    }
    g->resets++;
    g->state = JR_USBGUARD407_WAIT_READY;
    g->wait_started_ms = now;
    return 1;
}

static int poll_ready(struct jr_usbguard407 *g, uint32_t now)
{
    const struct jr_usbguard407_ops *o = g->ops;
    int ready = o->session_ready(o->ctx);
    if (ready == 1) {
        if (o->session_open(o->ctx)) {
            g->sessions_opened++;
            g->consecutive_errors = 0;
            clear_auto_restart_cycle(g);
            g->state = JR_USBGUARD407_HEALTHY;
            g->stabilizing = 1;
            g->recovered_ms = now;
            return 1;
        }
        g->open_failures++;
        return attempt_failed(g, now);
    }
    if (ready < 0) return attempt_failed(g, now);
    if ((uint32_t)(now - g->wait_started_ms) >= o->retry_ms)
        return attempt_failed(g, now);
    return 0;
}

int jr_usbguard407_update(struct jr_usbguard407 *g)
{
    if (!g || !g->active || !g->ops) return -1;
    const struct jr_usbguard407_ops *o = g->ops;
    uint32_t now = o->time_ms(o->ctx);
    if (g->state == JR_USBGUARD407_HEALTHY) {
        if (o->session_ready(o->ctx) != 1) {
            start_detach(g, now);
            return 0;
        }
        if (g->stabilizing &&
            (uint32_t)(now - g->recovered_ms) >= o->stall_ms) {
            g->stabilizing = 0;
            g->recovery_attempts = 0;
        }
        return 1;
    }
    if (g->state == JR_USBGUARD407_DETACHED) {
        if ((uint32_t)(now - g->detach_started_ms) >=
            detach_timeout_ms(o)) {
            g->detach_failures++;
            enter_failed(g, now);
            return 0;
        }
        if (o->session_ready(o->ctx) != 1) return 0;
        if (g->detach_attempts &&
            (uint32_t)(now - g->retry_at_ms) < o->retry_ms) return 0;
        if (o->session_open(o->ctx)) {
            g->sessions_opened++;
            g->reconnects++;
            g->detach_attempts = 0;
            g->recovery_attempts = 0;
            g->stabilizing = 0;
            g->consecutive_errors = 0;
            clear_auto_restart_cycle(g);
            g->state = JR_USBGUARD407_HEALTHY;
            return 1;
        }
        g->open_failures++;
        g->detach_attempts++;
        g->retry_at_ms = now;
        if (g->detach_attempts >= o->max_resets) {
            g->detach_failures++;
            enter_failed(g, now);
        }
        return 0;
    }
    if (g->state == JR_USBGUARD407_FAULT) {
        (void)start_attempt(g, now);
        return 0;
    }
    if (g->state == JR_USBGUARD407_RETRY_WAIT) {
        if ((uint32_t)(now - g->retry_at_ms) >= o->retry_ms)
            (void)start_attempt(g, now);
        return 0;
    }
    if (g->state == JR_USBGUARD407_WAIT_READY)
        return poll_ready(g, now);
    if (g->state == JR_USBGUARD407_FAILED) {
        if (g->auto_restart_armed && o->restart_ms && o->max_restarts &&
            (int32_t)(now - g->auto_restart_at_ms) >= 0) {
            if (g->auto_restart_cycles >= o->max_restarts) {
                g->auto_restart_armed = 0;
                g->auto_restart_at_ms = 0;
                g->auto_restart_exhausted = 1;
                return 0;
            }
            unsigned cycles = g->auto_restart_cycles + 1;
            unsigned total = g->auto_restarts + 1;
            if (jr_usbguard407_restart(g)) {
                g->auto_restart_cycles = cycles;
                g->auto_restarts = total;
            }
        }
        return 0;
    }
    return 0;
}

static int restart_prepare(struct jr_usbguard407 *g)
{
    if (!g || !g->active || !g->ops) return 0;
    if (g->state != JR_USBGUARD407_FAILED) return 0;
    fence_links(g);
    g->stabilizing = 0;
    g->have_progress = 0;
    g->consecutive_errors = 0;
    g->recovery_attempts = 0;
    g->retry_at_ms = 0;
    g->wait_started_ms = 0;
    g->recovered_ms = 0;
    g->detach_started_ms = 0;
    g->last_progress_ms = 0;
    g->detach_attempts = 0;
    g->detaches = 0;
    g->reconnects = 0;
    g->detach_failures = 0;
    g->links_opened = 0;
    g->link_faults = 0;
    g->reads = 0;
    g->writes = 0;
    g->counts = 0;
    g->errors = 0;
    g->stalls = 0;
    g->faults = 0;
    g->resets = 0;
    g->reset_failures = 0;
    g->board_resets = 0;
    g->board_failures = 0;
    g->sessions_closed = 0;
    g->sessions_opened = 0;
    g->open_failures = 0;
    g->oem_keeps = 0;
    g->oem_restores = 0;
    return 1;
}

int jr_usbguard407_restart(struct jr_usbguard407 *g)
{
    if (!restart_prepare(g)) return 0;
    clear_auto_restart_cycle(g);
    g->auto_restarts = 0;
    g->state = JR_USBGUARD407_FAULT;
    return 1;
}

int jr_usbguard407_state(const struct jr_usbguard407 *g)
{
    if (!g || !g->active) return JR_USBGUARD407_IDLE;
    return g->state;
}

int jr_usbguard407_healthy(const struct jr_usbguard407 *g)
{
    return jr_usbguard407_state(g) == JR_USBGUARD407_HEALTHY ? 1 : 0;
}

unsigned jr_usbguard407_generation(const struct jr_usbguard407 *g)
{
    return g && g->active ? g->generation : 0;
}
