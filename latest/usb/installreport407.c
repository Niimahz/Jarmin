#include "installreport407.h"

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

int jr_installreport407_path(const char *backup_path, char *out, size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".install";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_installreport407_init(struct jr_installreport407 *r,
                             const struct jr_installreport407_ops *ops)
{
    if (!r || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(r, sizeof *r);
    r->ops = ops;
    r->active = 1;
    r->result = JR_INSTALLREPORT407_OK;
    return 0;
}

int jr_installreport407_result(const struct jr_installreport407 *r)
{
    return r && r->active ? r->result : JR_INSTALLREPORT407_ERR_INPUT;
}

const char *jr_installreport407_result_name(int result)
{
    switch (result) {
    case JR_INSTALLREPORT407_OK: return "ok";
    case JR_INSTALLREPORT407_ERR_INPUT: return "invalid-input";
    case JR_INSTALLREPORT407_ERR_FILE: return "usb-file-error";
    default: return "unknown";
    }
}

static int fail(struct jr_installreport407 *r, int result)
{
    if (r) {
        r->result = result;
        r->errors++;
    }
    return result;
}

static void put_message(uint8_t *dst, const char *message)
{
    size_t n = 0;
    while (message && message[n] &&
           n + 1 < JR_INSTALLREPORT407_MESSAGE_MAX) {
        dst[n] = (uint8_t)message[n];
        n++;
    }
    dst[n] = 0;
}

int jr_installreport407_encode(const struct jr_installreport407_data *data,
                               uint8_t *out, size_t cap, size_t *length)
{
    if (length) *length = 0;
    if (!data || !out || !length ||
        cap < JR_INSTALLREPORT407_PACKAGE_SIZE)
        return JR_INSTALLREPORT407_ERR_INPUT;
    clear_bytes(out, JR_INSTALLREPORT407_PACKAGE_SIZE);
    out[0] = 'J';
    out[1] = 'I';
    out[2] = 'R';
    out[3] = '1';
    out[4] = JR_INSTALLREPORT407_VERSION;
    out[5] = JR_INSTALLREPORT407_MESSAGE_MAX;
    out[6] = (uint8_t)((data->check_have_time ? 1 : 0) |
                       (data->package_valid ? 2 : 0));
    out[7] = 0;
    put_u32(out + 8, data->check_ms);
    uint8_t *body = out + JR_INSTALLREPORT407_HEADER_SIZE;
    put_u32(body + 0, (uint32_t)data->check_result);
    put_u32(body + 4, data->check_ms);
    put_u16(body + 8, (uint16_t)((data->check_have_time ? 1 : 0) |
                                 (data->package_valid ? 2 : 0)));
    put_u32(body + 10, (uint32_t)data->event_count);
    put_u32(body + 14, data->hwid);
    put_u32(body + 18, data->garmin_version);
    put_u32(body + 22, data->radio_release);
    put_u32(body + 26, data->package_garmin);
    put_u32(body + 30, data->package_radio);
    put_u32(body + 34, data->package_crc32);
    put_u32(body + 38, data->package_size);
    put_message(body + 42, data->check_message);
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, out, 12);
    crc = crc32_update(crc, body, JR_INSTALLREPORT407_BODY_SIZE);
    put_u32(out + 12, crc ^ 0xffffffffu);
    *length = JR_INSTALLREPORT407_PACKAGE_SIZE;
    return JR_INSTALLREPORT407_OK;
}

int jr_installreport407_export(struct jr_installreport407 *r,
                               const struct jr_installreport407_data *data,
                               const char *path)
{
    if (!r || !r->active || !r->ops || !data || !text_present(path))
        return fail(r, JR_INSTALLREPORT407_ERR_INPUT);
    uint8_t blob[JR_INSTALLREPORT407_PACKAGE_SIZE];
    size_t length = 0;
    if (jr_installreport407_encode(data, blob, sizeof blob, &length) !=
        JR_INSTALLREPORT407_OK)
        return fail(r, JR_INSTALLREPORT407_ERR_INPUT);
    if (!r->ops->open_write(r->ops->ctx, path))
        return fail(r, JR_INSTALLREPORT407_ERR_FILE);
    int ok = r->ops->write(r->ops->ctx, blob, length) == 1;
    r->ops->close_write(r->ops->ctx);
    if (!ok) return fail(r, JR_INSTALLREPORT407_ERR_FILE);
    r->exports++;
    r->result = JR_INSTALLREPORT407_OK;
    return JR_INSTALLREPORT407_OK;
}
