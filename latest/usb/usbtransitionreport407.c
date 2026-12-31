#include "usbtransitionreport407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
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

int jr_usbtransitionreport407_path(const char *backup_path, char *out,
                                   size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".usbtransitions";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_usbtransitionreport407_init(
    struct jr_usbtransitionreport407 *r,
    const struct jr_usbtransitionreport407_ops *ops)
{
    if (!r || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(r, sizeof *r);
    r->ops = ops;
    r->active = 1;
    r->result = JR_USBTRANSITIONREPORT407_OK;
    return 0;
}

int jr_usbtransitionreport407_result(
    const struct jr_usbtransitionreport407 *r)
{
    return r && r->active ? r->result :
        JR_USBTRANSITIONREPORT407_ERR_INPUT;
}

const char *jr_usbtransitionreport407_result_name(int result)
{
    switch (result) {
    case JR_USBTRANSITIONREPORT407_OK: return "ok";
    case JR_USBTRANSITIONREPORT407_ERR_INPUT: return "invalid-input";
    case JR_USBTRANSITIONREPORT407_ERR_FILE: return "usb-file-error";
    case JR_USBTRANSITIONREPORT407_ERR_SIZE: return "transition-size-error";
    case JR_USBTRANSITIONREPORT407_ERR_MAGIC:
        return "transition-magic-mismatch";
    case JR_USBTRANSITIONREPORT407_ERR_VERSION:
        return "transition-version-mismatch";
    case JR_USBTRANSITIONREPORT407_ERR_CHECKSUM:
        return "transition-checksum-mismatch";
    case JR_USBTRANSITIONREPORT407_ERR_RANGE:
        return "transition-out-of-range";
    case JR_USBTRANSITIONREPORT407_ERR_STORAGE:
        return "transition-storage-error";
    default: return "unknown";
    }
}

static int fail(struct jr_usbtransitionreport407 *r, int result)
{
    if (r) {
        r->result = result;
        r->errors++;
    }
    return result;
}

static int port_event_type(unsigned type)
{
    return type == (unsigned)JR_EVENTLOG407_EVENT_DASHBOARD_PORT ||
        type == (unsigned)JR_EVENTLOG407_EVENT_FRONT_PORT;
}

int jr_usbtransitionreport407_encode(
    const struct jr_usbtransitionreport407_data *data, uint8_t *out,
    size_t cap, size_t *length)
{
    if (length) *length = 0;
    if (!data || !out || !length ||
        cap < JR_USBTRANSITIONREPORT407_PACKAGE_SIZE)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    if (data->filter < JR_USBTRANSITIONSCREEN407_FILTER_ALL ||
        data->filter >= JR_USBTRANSITIONSCREEN407_FILTER_COUNT)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    if (data->event_count > JR_USBTRANSITIONSCREEN407_MAX_RECORDS)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    for (unsigned i = 0; i < data->event_count; i++) {
        if (!port_event_type(data->events[i].type) ||
            !data->events[i].repeat)
            return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    }
    clear_bytes(out, JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    out[0] = 'J';
    out[1] = 'U';
    out[2] = 'T';
    out[3] = '1';
    out[4] = JR_USBTRANSITIONREPORT407_VERSION;
    out[5] = (uint8_t)data->filter;
    out[6] = JR_USBTRANSITIONSCREEN407_MAX_RECORDS;
    out[7] = data->have_time ? 0x01 : 0;
    put_u32(out + 8, data->checked_ms);
    uint8_t *body = out + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    put_u32(body, (uint32_t)data->event_count);
    uint8_t *events = body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    for (unsigned i = 0; i < data->event_count; i++) {
        const struct jr_usbtransitionreport407_event *ev =
            &data->events[i];
        uint8_t *entry = events + i * JR_USBTRANSITIONREPORT407_EVENT_SIZE;
        put_u32(entry, ev->sequence);
        put_u32(entry + 4, ev->timestamp);
        entry[8] = ev->have_time ? 0x01 : 0;
        entry[9] = (uint8_t)ev->type;
        put_u32(entry + 10, (uint32_t)ev->code);
        put_u32(entry + 14, ev->repeat);
    }
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, out, 12);
    crc = crc32_update(crc, body,
                       JR_USBTRANSITIONREPORT407_PACKAGE_SIZE -
                       JR_USBTRANSITIONREPORT407_HEADER_SIZE);
    put_u32(out + 12, crc ^ 0xffffffffu);
    *length = JR_USBTRANSITIONREPORT407_PACKAGE_SIZE;
    return JR_USBTRANSITIONREPORT407_OK;
}

int jr_usbtransitionreport407_decode(
    const uint8_t *blob, size_t length,
    struct jr_usbtransitionreport407_data *out)
{
    if (!blob || !out) return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    clear_bytes(out, sizeof *out);
    if (length != JR_USBTRANSITIONREPORT407_PACKAGE_SIZE)
        return JR_USBTRANSITIONREPORT407_ERR_SIZE;
    if (blob[0] != 'J' || blob[1] != 'U' || blob[2] != 'T' ||
        blob[3] != '1')
        return JR_USBTRANSITIONREPORT407_ERR_MAGIC;
    if (blob[4] != JR_USBTRANSITIONREPORT407_VERSION)
        return JR_USBTRANSITIONREPORT407_ERR_VERSION;
    if (blob[6] != JR_USBTRANSITIONSCREEN407_MAX_RECORDS)
        return JR_USBTRANSITIONREPORT407_ERR_SIZE;
    if (blob[7] & ~0x01u) return JR_USBTRANSITIONREPORT407_ERR_RANGE;
    const uint8_t *body =
        blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, blob, 12);
    crc = crc32_update(crc, body,
                       JR_USBTRANSITIONREPORT407_PACKAGE_SIZE -
                       JR_USBTRANSITIONREPORT407_HEADER_SIZE);
    if (get_u32(blob + 12) != (crc ^ 0xffffffffu))
        return JR_USBTRANSITIONREPORT407_ERR_CHECKSUM;
    if (blob[5] >= JR_USBTRANSITIONSCREEN407_FILTER_COUNT)
        return JR_USBTRANSITIONREPORT407_ERR_RANGE;
    out->filter = blob[5];
    out->have_time = blob[7] & 0x01;
    out->checked_ms = get_u32(blob + 8);
    unsigned count = get_u32(body);
    if (count > JR_USBTRANSITIONSCREEN407_MAX_RECORDS)
        return JR_USBTRANSITIONREPORT407_ERR_RANGE;
    const uint8_t *events =
        body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *entry =
            events + i * JR_USBTRANSITIONREPORT407_EVENT_SIZE;
        struct jr_usbtransitionreport407_event *ev = &out->events[i];
        ev->sequence = get_u32(entry);
        ev->timestamp = get_u32(entry + 4);
        ev->have_time = entry[8] == 1 ? 1 : 0;
        ev->type = entry[9];
        ev->code = (int)get_u32(entry + 10);
        ev->repeat = get_u32(entry + 14);
        if (entry[8] > 1 || !port_event_type(ev->type) ||
            !ev->sequence || !ev->repeat || ev->repeat > 0xffffu)
            return JR_USBTRANSITIONREPORT407_ERR_RANGE;
        if (!ev->have_time) ev->timestamp = 0;
    }
    out->event_count = count;
    return JR_USBTRANSITIONREPORT407_OK;
}

int jr_usbtransitionreport407_export(
    struct jr_usbtransitionreport407 *r,
    const struct jr_usbtransitionreport407_data *data, const char *path)
{
    if (!r || !r->active || !r->ops || !data || !text_present(path))
        return fail(r, JR_USBTRANSITIONREPORT407_ERR_INPUT);
    uint8_t blob[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t length = 0;
    if (jr_usbtransitionreport407_encode(data, blob, sizeof blob,
                                         &length) !=
        JR_USBTRANSITIONREPORT407_OK)
        return fail(r, JR_USBTRANSITIONREPORT407_ERR_INPUT);
    if (!r->ops->open_write(r->ops->ctx, path))
        return fail(r, JR_USBTRANSITIONREPORT407_ERR_FILE);
    int ok = r->ops->write(r->ops->ctx, blob, length) == 1;
    r->ops->close_write(r->ops->ctx);
    if (!ok) return fail(r, JR_USBTRANSITIONREPORT407_ERR_FILE);
    r->exports++;
    r->result = JR_USBTRANSITIONREPORT407_OK;
    return JR_USBTRANSITIONREPORT407_OK;
}
