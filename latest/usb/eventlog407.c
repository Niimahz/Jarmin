#include "eventlog407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++) {
            uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return crc;
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
    p[2] = (uint8_t)((v >> 16) & 0xff);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static size_t blob_size(unsigned max_records)
{
    return JR_EVENTLOG407_HEADER_SIZE +
        (size_t)max_records * JR_EVENTLOG407_RECORD_SIZE;
}

static void write_header(struct jr_eventlog407 *log)
{
    uint8_t *h = log->storage;
    h[0] = 'J';
    h[1] = 'E';
    h[2] = 'L';
    h[3] = '1';
    h[4] = JR_EVENTLOG407_VERSION;
    h[5] = JR_EVENTLOG407_RECORD_SIZE;
    put_u16(h + 6, (uint16_t)log->max_records);
    put_u16(h + 8, (uint16_t)log->count);
    put_u16(h + 10, 0);
    static const uint8_t zero_crc[4] = {0, 0, 0, 0};
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, h, 12);
    crc = crc32_update(crc, zero_crc, sizeof zero_crc);
    if (log->count)
        crc = crc32_update(crc, h + JR_EVENTLOG407_HEADER_SIZE,
                            (size_t)log->count *
                            JR_EVENTLOG407_RECORD_SIZE);
    put_u32(h + 12, crc ^ 0xffffffffu);
}

static void encode_record(uint8_t *out,
                          const struct jr_eventlog407_record *r)
{
    put_u32(out + 0, r->sequence);
    put_u32(out + 4, r->timestamp);
    put_u32(out + 8, (uint32_t)r->code);
    out[12] = r->type;
    out[13] = r->flags;
    put_u16(out + 14, r->repeat);
}

static void decode_record(const uint8_t *in,
                          struct jr_eventlog407_record *r)
{
    r->sequence = get_u32(in + 0);
    r->timestamp = get_u32(in + 4);
    r->code = (int32_t)get_u32(in + 8);
    r->type = in[12];
    r->flags = in[13];
    r->repeat = get_u16(in + 14);
}

static uint8_t *record_at(struct jr_eventlog407 *log, unsigned index)
{
    return log->storage + JR_EVENTLOG407_HEADER_SIZE +
        (size_t)index * JR_EVENTLOG407_RECORD_SIZE;
}

static const uint8_t *record_at_const(const struct jr_eventlog407 *log,
                                      unsigned index)
{
    return log->storage + JR_EVENTLOG407_HEADER_SIZE +
        (size_t)index * JR_EVENTLOG407_RECORD_SIZE;
}

static void reset_empty(struct jr_eventlog407 *log)
{
    clear_bytes(log->storage, sizeof log->storage);
    log->count = 0;
    log->next_sequence = 1;
    log->dirty = 0;
    write_header(log);
}

static int valid_record(const struct jr_eventlog407_record *r)
{
    return r->type >= JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
        r->type <= JR_EVENTLOG407_EVENT_MAX && r->repeat >= 1 &&
        r->sequence != 0;
}

static void load(struct jr_eventlog407 *log)
{
    size_t len = 0;
    size_t size = blob_size(log->max_records);
    clear_bytes(log->storage, sizeof log->storage);
    if (!log->ops->read(log->ops->ctx, log->storage, size, &len)) {
        log->load_errors++;
        log->corrupt++;
        reset_empty(log);
        return;
    }
    if (len == 0) {
        reset_empty(log);
        return;
    }
    if (len != size ||
        log->storage[0] != 'J' || log->storage[1] != 'E' ||
        log->storage[2] != 'L' || log->storage[3] != '1' ||
        log->storage[4] != JR_EVENTLOG407_VERSION ||
        log->storage[5] != JR_EVENTLOG407_RECORD_SIZE ||
        get_u16(log->storage + 6) != log->max_records) {
        log->load_errors++;
        log->corrupt++;
        reset_empty(log);
        return;
    }
    unsigned count = get_u16(log->storage + 8);
    if (count > log->max_records) {
        log->load_errors++;
        log->corrupt++;
        reset_empty(log);
        return;
    }
    static const uint8_t zero_crc[4] = {0, 0, 0, 0};
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, log->storage, 12);
    crc = crc32_update(crc, zero_crc, sizeof zero_crc);
    if (count)
        crc = crc32_update(crc, log->storage + JR_EVENTLOG407_HEADER_SIZE,
                            (size_t)count * JR_EVENTLOG407_RECORD_SIZE);
    if (get_u32(log->storage + 12) != (crc ^ 0xffffffffu)) {
        log->load_errors++;
        log->corrupt++;
        reset_empty(log);
        return;
    }
    for (unsigned i = 0; i < count; i++) {
        struct jr_eventlog407_record r;
        decode_record(record_at_const(log, i), &r);
        if (!valid_record(&r)) {
            log->load_errors++;
            log->corrupt++;
            reset_empty(log);
            return;
        }
    }
    log->count = count;
    if (count) {
        struct jr_eventlog407_record last;
        decode_record(record_at_const(log, count - 1), &last);
        log->next_sequence = last.sequence + 1u;
        if (!log->next_sequence) log->next_sequence = 1u;
    } else {
        log->next_sequence = 1;
    }
    log->dirty = 0;
}

int jr_eventlog407_init(struct jr_eventlog407 *log,
                        const struct jr_eventlog407_ops *ops)
{
    if (!log || !ops || !ops->read || !ops->write) return -1;
    unsigned max = ops->max_records;
    if (!max) max = JR_EVENTLOG407_DEFAULT_RECORDS;
    if (max > JR_EVENTLOG407_MAX_RECORDS) return -1;
    clear_bytes(log, sizeof *log);
    log->ops = ops;
    log->max_records = max;
    log->active = 1;
    load(log);
    return 0;
}

int jr_eventlog407_flush(struct jr_eventlog407 *log)
{
    if (!log || !log->active || !log->ops || !log->ops->write) return 0;
    if (!log->dirty) return 1;
    if (!log->ops->write(log->ops->ctx, log->storage,
                         blob_size(log->max_records))) {
        log->write_errors++;
        return 0;
    }
    log->writes++;
    log->dirty = 0;
    return 1;
}

static int coalesce_or_append(struct jr_eventlog407 *log,
                              struct jr_eventlog407_record *next,
                              uint32_t now, int have_time)
{
    if (log->count) {
        struct jr_eventlog407_record last;
        decode_record(record_at_const(log, log->count - 1), &last);
        int same = last.type == next->type && last.code == next->code;
        int within = 0;
        if (have_time && log->ops->dedup_ms &&
            (last.flags & JR_EVENTLOG407_FLAG_TIME)) {
            uint32_t elapsed = now - last.timestamp;
            within = elapsed <= log->ops->dedup_ms;
        } else {
            within = 1;
        }
        if (same && within) {
            if (last.repeat < 0xffffu) last.repeat++;
            encode_record(record_at(log, log->count - 1), &last);
            write_header(log);
            log->dirty = 1;
            log->suppressed++;
            return 1;
        }
    }
    if (log->count == log->max_records) {
        size_t bytes = (size_t)(log->max_records - 1) *
            JR_EVENTLOG407_RECORD_SIZE;
        if (bytes) {
            uint8_t *base = log->storage + JR_EVENTLOG407_HEADER_SIZE;
            for (size_t i = 0; i < bytes; i++)
                base[i] = base[i + JR_EVENTLOG407_RECORD_SIZE];
        }
        log->count--;
        log->rotations++;
    }
    uint32_t sequence = log->next_sequence;
    if (!sequence) sequence = 1;
    log->next_sequence = sequence + 1u;
    if (!log->next_sequence) log->next_sequence = 1u;
    next->sequence = sequence;
    next->timestamp = have_time ? now : 0;
    next->flags = have_time ? JR_EVENTLOG407_FLAG_TIME : 0;
    next->repeat = 1;
    encode_record(record_at(log, log->count), next);
    log->count++;
    write_header(log);
    log->dirty = 1;
    if (!jr_eventlog407_flush(log)) return 0;
    return 1;
}

int jr_eventlog407_record(struct jr_eventlog407 *log, unsigned type,
                          int code)
{
    if (!log || !log->active || !log->ops) return 0;
    if (type < JR_EVENTLOG407_EVENT_IPHONE_CONNECT ||
        type > JR_EVENTLOG407_EVENT_MAX) return 0;
    int have_time = log->ops->time_ms != NULL;
    uint32_t now = have_time ? log->ops->time_ms(log->ops->ctx) : 0;
    struct jr_eventlog407_record next;
    clear_bytes(&next, sizeof next);
    next.type = (uint8_t)type;
    next.code = code;
    if (!coalesce_or_append(log, &next, now, have_time)) return 0;
    return 1;
}

int jr_eventlog407_snapshot(const struct jr_eventlog407 *log,
                            struct jr_eventlog407_record *out,
                            unsigned capacity)
{
    if (!log || !log->active) return -1;
    if (!out && capacity) return -1;
    unsigned n = log->count < capacity ? log->count : capacity;
    for (unsigned i = 0; i < n; i++)
        decode_record(record_at_const(log, i), &out[i]);
    return (int)n;
}

unsigned jr_eventlog407_count(const struct jr_eventlog407 *log)
{
    return log && log->active ? log->count : 0;
}
