#include "selftestreport407.h"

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

int jr_selftestreport407_path(const char *backup_path, char *out, size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".selftest";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_selftestreport407_init(struct jr_selftestreport407 *r,
                              const struct jr_selftestreport407_ops *ops)
{
    if (!r || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(r, sizeof *r);
    r->ops = ops;
    r->active = 1;
    r->result = JR_SELFTESTREPORT407_OK;
    return 0;
}

int jr_selftestreport407_result(const struct jr_selftestreport407 *r)
{
    return r && r->active ? r->result : JR_SELFTESTREPORT407_ERR_INPUT;
}

const char *jr_selftestreport407_result_name(int result)
{
    switch (result) {
    case JR_SELFTESTREPORT407_OK: return "ok";
    case JR_SELFTESTREPORT407_ERR_INPUT: return "invalid-input";
    case JR_SELFTESTREPORT407_ERR_FILE: return "usb-file-error";
    default: return "unknown";
    }
}

static int fail(struct jr_selftestreport407 *r, int result)
{
    if (r) {
        r->result = result;
        r->errors++;
    }
    return result;
}

static int valid_status(int status)
{
    return status >= JR_SELFTEST407_UNKNOWN &&
        status <= JR_SELFTEST407_FAIL;
}

static void put_reason(uint8_t *dst, const char *reason)
{
    size_t n = 0;
    while (reason && reason[n] && n + 1 < JR_SELFTEST407_REASON_MAX) {
        dst[n] = (uint8_t)reason[n];
        n++;
    }
    dst[n] = 0;
}

int jr_selftestreport407_export(struct jr_selftestreport407 *r,
                                const struct jr_selftestreport407_data *data,
                                const char *path)
{
    if (!r || !r->active || !r->ops || !data || !text_present(path))
        return fail(r, JR_SELFTESTREPORT407_ERR_INPUT);
    if (!valid_status(data->overall) ||
        !valid_status(data->dashboard_status))
        return fail(r, JR_SELFTESTREPORT407_ERR_INPUT);
    for (unsigned i = 0; i < JR_SELFTEST407_ROWS; i++)
        if (!valid_status(data->row_status[i]))
            return fail(r, JR_SELFTESTREPORT407_ERR_INPUT);
    uint8_t blob[JR_SELFTESTREPORT407_PACKAGE_SIZE];
    clear_bytes(blob, sizeof blob);
    blob[0] = 'J';
    blob[1] = 'S';
    blob[2] = 'T';
    blob[3] = '1';
    blob[4] = JR_SELFTESTREPORT407_VERSION;
    blob[5] = JR_SELFTEST407_ROWS;
    blob[6] = JR_SELFTEST407_REASON_MAX;
    blob[7] = data->have_time ? 1 : 0;
    put_u32(blob + 8, data->updated_ms);
    uint8_t *body = blob + JR_SELFTESTREPORT407_HEADER_SIZE;
    body[0] = (uint8_t)data->overall;
    put_u32(body + 1, (uint32_t)data->error_count);
    body[5] = (uint8_t)data->dashboard_status;
    put_reason(body + 6, data->dashboard_reason);
    uint8_t *rows = body + JR_SELFTESTREPORT407_BODY_FIXED_SIZE;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        uint8_t *entry = rows + row * JR_SELFTESTREPORT407_ROW_SIZE;
        entry[0] = (uint8_t)data->row_status[row];
        put_u32(entry + 1, data->row_checked_ms[row]);
        put_reason(entry + 5, data->row_reason[row]);
    }
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, blob, 12);
    crc = crc32_update(crc, body,
                       JR_SELFTESTREPORT407_PACKAGE_SIZE -
                       JR_SELFTESTREPORT407_HEADER_SIZE);
    put_u32(blob + 12, crc ^ 0xffffffffu);
    if (!r->ops->open_write(r->ops->ctx, path))
        return fail(r, JR_SELFTESTREPORT407_ERR_FILE);
    int ok = r->ops->write(r->ops->ctx, blob, sizeof blob) == 1;
    r->ops->close_write(r->ops->ctx);
    if (!ok) return fail(r, JR_SELFTESTREPORT407_ERR_FILE);
    r->exports++;
    r->result = JR_SELFTESTREPORT407_OK;
    return JR_SELFTESTREPORT407_OK;
}
