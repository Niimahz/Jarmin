#include "usbdiagreport407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xff);
    p[1] = (uint8_t)((v >> 8) & 0xff);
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

int jr_usbdiagreport407_path(const char *backup_path, char *out, size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".usbdiag";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_usbdiagreport407_init(struct jr_usbdiagreport407 *r,
                             const struct jr_usbdiagreport407_ops *ops)
{
    if (!r || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(r, sizeof *r);
    r->ops = ops;
    r->active = 1;
    r->result = JR_USBDIAGREPORT407_OK;
    return 0;
}

int jr_usbdiagreport407_result(const struct jr_usbdiagreport407 *r)
{
    return r && r->active ? r->result : JR_USBDIAGREPORT407_ERR_INPUT;
}

const char *jr_usbdiagreport407_result_name(int result)
{
    switch (result) {
    case JR_USBDIAGREPORT407_OK: return "ok";
    case JR_USBDIAGREPORT407_ERR_INPUT: return "invalid-input";
    case JR_USBDIAGREPORT407_ERR_FILE: return "usb-file-error";
    default: return "unknown";
    }
}

static int fail(struct jr_usbdiagreport407 *r, int result)
{
    if (r) {
        r->result = result;
        r->errors++;
    }
    return result;
}

static int valid_level(int level)
{
    return level >= JR_USBDIAG407_UNKNOWN &&
        level <= JR_USBDIAG407_ERROR;
}

static int valid_route(int route)
{
    return route >= JR_USBDIAG407_ROUTE_UNKNOWN &&
        route <= JR_USBDIAG407_ROUTE_ERROR;
}

static int valid_guard_state(int state)
{
    return state >= -1 && state <= JR_USBGUARD407_DETACHED;
}

static void put_text(uint8_t *dst, const char *src, size_t cap)
{
    size_t n = 0;
    while (src && src[n] && n + 1 < cap) {
        dst[n] = (uint8_t)src[n];
        n++;
    }
    dst[n] = 0;
}

int jr_usbdiagreport407_encode(const struct jr_usbdiagreport407_data *data,
                               uint8_t *out, size_t cap, size_t *length)
{
    if (length) *length = 0;
    if (!data || !out || !length || cap < JR_USBDIAGREPORT407_PACKAGE_SIZE)
        return JR_USBDIAGREPORT407_ERR_INPUT;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const struct jr_usbdiag407_port *p = &data->ports[slot];
        if (!valid_level(p->level) || !valid_route(p->route) ||
            !valid_guard_state(p->guard_state) ||
            p->slot >= JR_USBDIAGSCREEN407_PORTS)
            return JR_USBDIAGREPORT407_ERR_INPUT;
    }
    clear_bytes(out, JR_USBDIAGREPORT407_PACKAGE_SIZE);
    out[0] = 'J';
    out[1] = 'U';
    out[2] = 'D';
    out[3] = '1';
    out[4] = JR_USBDIAGREPORT407_VERSION;
    out[5] = JR_USBDIAGSCREEN407_PORTS;
    out[6] = JR_USBDIAGSCREEN407_NAME_MAX;
    out[7] = data->have_time ? 1 : 0;
    put_u32(out + 8, data->checked_ms);
    uint8_t *body = out + JR_USBDIAGREPORT407_HEADER_SIZE;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const struct jr_usbdiag407_port *p = &data->ports[slot];
        uint8_t *entry = body + slot * JR_USBDIAGREPORT407_PORT_SIZE;
        entry[0] = (uint8_t)p->slot;
        entry[1] = p->available ? 1 : 0;
        entry[2] = (uint8_t)p->level;
        entry[3] = (uint8_t)p->route;
        entry[4] = p->ready ? 1 : 0;
        entry[5] = p->have_cfg ? 1 : 0;
        entry[6] = p->guard_enabled ? 1 : 0;
        entry[7] = (uint8_t)(int8_t)p->guard_state;
        put_u16(entry + 8, p->cfg);
        put_u32(entry + 10, p->generation);
        put_u32(entry + 14, p->guard_errors);
        put_u32(entry + 18, p->guard_resets);
        put_u32(entry + 22, p->guard_faults);
        put_text(entry + 26, p->guard_name,
                 JR_USBDIAGSCREEN407_NAME_MAX);
        put_text(entry + 26 + JR_USBDIAGSCREEN407_NAME_MAX, p->last_error,
                 JR_USBDIAGSCREEN407_TEXT_MAX);
    }
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, out, 12);
    crc = crc32_update(crc, body,
                       JR_USBDIAGREPORT407_PACKAGE_SIZE -
                       JR_USBDIAGREPORT407_HEADER_SIZE);
    put_u32(out + 12, crc ^ 0xffffffffu);
    *length = JR_USBDIAGREPORT407_PACKAGE_SIZE;
    return JR_USBDIAGREPORT407_OK;
}

int jr_usbdiagreport407_export(struct jr_usbdiagreport407 *r,
                               const struct jr_usbdiagreport407_data *data,
                               const char *path)
{
    if (!r || !r->active || !r->ops || !data || !text_present(path))
        return fail(r, JR_USBDIAGREPORT407_ERR_INPUT);
    uint8_t blob[JR_USBDIAGREPORT407_PACKAGE_SIZE];
    size_t length = 0;
    if (jr_usbdiagreport407_encode(data, blob, sizeof blob, &length) !=
        JR_USBDIAGREPORT407_OK)
        return fail(r, JR_USBDIAGREPORT407_ERR_INPUT);
    if (!r->ops->open_write(r->ops->ctx, path))
        return fail(r, JR_USBDIAGREPORT407_ERR_FILE);
    int ok = r->ops->write(r->ops->ctx, blob, length) == 1;
    r->ops->close_write(r->ops->ctx);
    if (!ok) return fail(r, JR_USBDIAGREPORT407_ERR_FILE);
    r->exports++;
    r->result = JR_USBDIAGREPORT407_OK;
    return JR_USBDIAGREPORT407_OK;
}
