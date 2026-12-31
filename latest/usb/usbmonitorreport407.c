#include "usbmonitorreport407.h"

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

int jr_usbmonitorreport407_path(const char *backup_path, char *out,
                                size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".usbmonitor";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_usbmonitorreport407_init(struct jr_usbmonitorreport407 *r,
                                const struct jr_usbmonitorreport407_ops *ops)
{
    if (!r || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(r, sizeof *r);
    r->ops = ops;
    r->active = 1;
    r->result = JR_USBMONITORREPORT407_OK;
    return 0;
}

int jr_usbmonitorreport407_result(const struct jr_usbmonitorreport407 *r)
{
    return r && r->active ? r->result : JR_USBMONITORREPORT407_ERR_INPUT;
}

const char *jr_usbmonitorreport407_result_name(int result)
{
    switch (result) {
    case JR_USBMONITORREPORT407_OK: return "ok";
    case JR_USBMONITORREPORT407_ERR_INPUT: return "invalid-input";
    case JR_USBMONITORREPORT407_ERR_FILE: return "usb-file-error";
    default: return "unknown";
    }
}

static int fail(struct jr_usbmonitorreport407 *r, int result)
{
    if (r) {
        r->result = result;
        r->errors++;
    }
    return result;
}

static int valid_state(int state)
{
    return state >= 0 && state <= 7;
}

static int valid_port(int port)
{
    return port == 0 || port == 1;
}

int jr_usbmonitorreport407_encode(
    const struct jr_usbmonitorreport407_data *data, uint8_t *out,
    size_t cap, size_t *length)
{
    if (length) *length = 0;
    if (!data || !out || !length ||
        cap < JR_USBMONITORREPORT407_PACKAGE_SIZE)
        return JR_USBMONITORREPORT407_ERR_INPUT;
    if (data->event_count > JR_USBMONITORSCREEN407_MAX_EVENTS)
        return JR_USBMONITORREPORT407_ERR_INPUT;
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++)
        if (!valid_state(data->ports[slot].state))
            return JR_USBMONITORREPORT407_ERR_INPUT;
    for (unsigned i = 0; i < data->event_count; i++) {
        if (!valid_port(data->events[i].port) ||
            !valid_state(data->events[i].state) ||
            !data->events[i].repeat)
            return JR_USBMONITORREPORT407_ERR_INPUT;
    }
    clear_bytes(out, JR_USBMONITORREPORT407_PACKAGE_SIZE);
    out[0] = 'J';
    out[1] = 'U';
    out[2] = 'M';
    out[3] = '1';
    out[4] = JR_USBMONITORREPORT407_VERSION;
    out[5] = JR_USBMONITORSCREEN407_PORTS;
    out[6] = JR_USBMONITORSCREEN407_MAX_EVENTS;
    out[7] = (uint8_t)((data->monitor_enabled ? 0x01 : 0) |
                       (data->log_available ? 0x02 : 0) |
                       (data->log_corrupt ? 0x04 : 0) |
                       (data->have_time ? 0x08 : 0));
    put_u32(out + 8, data->checked_ms);
    uint8_t *body = out + JR_USBMONITORREPORT407_HEADER_SIZE;
    put_u32(body, (uint32_t)data->event_count);
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        const struct jr_usbmonitorscreen407_port *p = &data->ports[slot];
        uint8_t *entry = body + JR_USBMONITORREPORT407_EVENT_COUNT_SIZE +
            slot * JR_USBMONITORREPORT407_PORT_SIZE;
        entry[0] = (uint8_t)slot;
        entry[1] = p->have_sample ? 1 : 0;
        entry[2] = (uint8_t)p->state;
        put_u32(entry + 4, p->last_ms);
        put_u32(entry + 8, p->probes);
        put_u32(entry + 12, p->transitions);
        put_u32(entry + 16, p->errors);
    }
    uint8_t *events = body + JR_USBMONITORREPORT407_EVENT_COUNT_SIZE +
        JR_USBMONITORSCREEN407_PORTS * JR_USBMONITORREPORT407_PORT_SIZE;
    for (unsigned i = 0; i < data->event_count; i++) {
        const struct jr_usbmonitorscreen407_event *ev = &data->events[i];
        uint8_t *entry = events + i * JR_USBMONITORREPORT407_EVENT_SIZE;
        entry[0] = (uint8_t)ev->port;
        entry[1] = (uint8_t)ev->state;
        entry[2] = ev->have_time ? 1 : 0;
        put_u32(entry + 4, ev->timestamp);
        put_u32(entry + 8, ev->repeat);
    }
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, out, 12);
    crc = crc32_update(crc, body,
                       JR_USBMONITORREPORT407_PACKAGE_SIZE -
                       JR_USBMONITORREPORT407_HEADER_SIZE);
    put_u32(out + 12, crc ^ 0xffffffffu);
    *length = JR_USBMONITORREPORT407_PACKAGE_SIZE;
    return JR_USBMONITORREPORT407_OK;
}

int jr_usbmonitorreport407_export(struct jr_usbmonitorreport407 *r,
                                  const struct jr_usbmonitorreport407_data *data,
                                  const char *path)
{
    if (!r || !r->active || !r->ops || !data || !text_present(path))
        return fail(r, JR_USBMONITORREPORT407_ERR_INPUT);
    uint8_t blob[JR_USBMONITORREPORT407_PACKAGE_SIZE];
    size_t length = 0;
    if (jr_usbmonitorreport407_encode(data, blob, sizeof blob, &length) !=
        JR_USBMONITORREPORT407_OK)
        return fail(r, JR_USBMONITORREPORT407_ERR_INPUT);
    if (!r->ops->open_write(r->ops->ctx, path))
        return fail(r, JR_USBMONITORREPORT407_ERR_FILE);
    int ok = r->ops->write(r->ops->ctx, blob, length) == 1;
    r->ops->close_write(r->ops->ctx);
    if (!ok) return fail(r, JR_USBMONITORREPORT407_ERR_FILE);
    r->exports++;
    r->result = JR_USBMONITORREPORT407_OK;
    return JR_USBMONITORREPORT407_OK;
}
