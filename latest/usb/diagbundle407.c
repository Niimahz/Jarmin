#include "diagbundle407.h"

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

static uint32_t package_crc(const uint8_t *blob, size_t length)
{
    static const uint8_t zero_crc[4] = {0, 0, 0, 0};
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, blob, 12);
    crc = crc32_update(crc, zero_crc, sizeof zero_crc);
    if (length > JR_DIAGBUNDLE407_HEADER_SIZE)
        crc = crc32_update(crc, blob + JR_DIAGBUNDLE407_HEADER_SIZE,
                           length - JR_DIAGBUNDLE407_HEADER_SIZE);
    return crc ^ 0xffffffffu;
}

static int valid_section_type(unsigned type)
{
    return type >= JR_DIAGBUNDLE407_SECTION_STATUS &&
        type <= JR_DIAGBUNDLE407_SECTION_TRANSITIONS;
}

int jr_diagbundle407_path(const char *backup_path, char *out, size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 6) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".diag";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

int jr_diagbundle407_init(struct jr_diagbundle407 *b,
                          const struct jr_diagbundle407_ops *ops)
{
    if (!b || !ops || !ops->open_write || !ops->write ||
        !ops->close_write) return -1;
    clear_bytes(b, sizeof *b);
    b->ops = ops;
    b->active = 1;
    b->result = JR_DIAGBUNDLE407_OK;
    return 0;
}

int jr_diagbundle407_result(const struct jr_diagbundle407 *b)
{
    return b && b->active ? b->result : JR_DIAGBUNDLE407_ERR_INPUT;
}

const char *jr_diagbundle407_result_name(int result)
{
    switch (result) {
    case JR_DIAGBUNDLE407_OK: return "ok";
    case JR_DIAGBUNDLE407_ERR_INPUT: return "invalid-input";
    case JR_DIAGBUNDLE407_ERR_FILE: return "usb-file-error";
    case JR_DIAGBUNDLE407_ERR_SECTION: return "missing-section";
    case JR_DIAGBUNDLE407_ERR_SIZE: return "bundle-size-error";
    case JR_DIAGBUNDLE407_ERR_MAGIC: return "bundle-magic-mismatch";
    case JR_DIAGBUNDLE407_ERR_VERSION: return "bundle-version-mismatch";
    case JR_DIAGBUNDLE407_ERR_CHECKSUM:
        return "bundle-checksum-mismatch";
    default: return "unknown";
    }
}

static int fail(struct jr_diagbundle407 *b, int result)
{
    if (b) {
        b->result = result;
        b->errors++;
    }
    return result;
}

int jr_diagbundle407_encode(const struct jr_diagbundle407_section *sections,
                            unsigned count, uint32_t created_ms,
                            int have_time, uint8_t *out, size_t cap,
                            size_t *length)
{
    if (length) *length = 0;
    if (!length || !sections) return JR_DIAGBUNDLE407_ERR_INPUT;
    if (count != JR_DIAGBUNDLE407_SECTIONS)
        return JR_DIAGBUNDLE407_ERR_SECTION;
    unsigned seen = 0;
    size_t total = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
    for (unsigned i = 0; i < count; i++) {
        unsigned type = sections[i].type;
        if (!valid_section_type(type)) return JR_DIAGBUNDLE407_ERR_SECTION;
        unsigned bit = 1u << (type - 1);
        if (seen & bit) return JR_DIAGBUNDLE407_ERR_SECTION;
        seen |= bit;
        if (!sections[i].data || !sections[i].length ||
            sections[i].length > 0xffffffffu)
            return JR_DIAGBUNDLE407_ERR_SECTION;
        if (sections[i].length > SIZE_MAX - total)
            return JR_DIAGBUNDLE407_ERR_SIZE;
        total += sections[i].length;
    }
    if (seen != (1u << JR_DIAGBUNDLE407_SECTIONS) - 1u)
        return JR_DIAGBUNDLE407_ERR_SECTION;
    if (!out) return JR_DIAGBUNDLE407_ERR_INPUT;
    if (cap < total) return JR_DIAGBUNDLE407_ERR_SIZE;
    clear_bytes(out, total);
    out[0] = 'J';
    out[1] = 'D';
    out[2] = 'B';
    out[3] = '1';
    out[4] = JR_DIAGBUNDLE407_VERSION;
    out[5] = JR_DIAGBUNDLE407_SECTIONS;
    out[6] = JR_DIAGBUNDLE407_HEADER_SIZE;
    out[7] = have_time ? 1 : 0;
    put_u32(out + 8, created_ms);
    size_t offset = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
    for (unsigned i = 0; i < count; i++) {
        uint8_t *desc = out + JR_DIAGBUNDLE407_HEADER_SIZE +
            i * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
        desc[0] = (uint8_t)sections[i].type;
        desc[1] = 0;
        desc[2] = 0;
        desc[3] = 0;
        put_u32(desc + 4, (uint32_t)sections[i].length);
        for (size_t j = 0; j < sections[i].length; j++)
            out[offset + j] = sections[i].data[j];
        offset += sections[i].length;
    }
    put_u32(out + 12, package_crc(out, total));
    *length = total;
    return JR_DIAGBUNDLE407_OK;
}

int jr_diagbundle407_validate(const uint8_t *blob, size_t length)
{
    size_t table_end = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
    if (!blob) return JR_DIAGBUNDLE407_ERR_INPUT;
    if (length < table_end) return JR_DIAGBUNDLE407_ERR_SIZE;
    if (blob[0] != 'J' || blob[1] != 'D' || blob[2] != 'B' ||
        blob[3] != '1')
        return JR_DIAGBUNDLE407_ERR_MAGIC;
    if (blob[4] != JR_DIAGBUNDLE407_VERSION)
        return JR_DIAGBUNDLE407_ERR_VERSION;
    if (blob[6] != JR_DIAGBUNDLE407_HEADER_SIZE || blob[7] > 1)
        return JR_DIAGBUNDLE407_ERR_SIZE;
    if (blob[5] != JR_DIAGBUNDLE407_SECTIONS)
        return JR_DIAGBUNDLE407_ERR_SECTION;
    unsigned seen = 0;
    size_t offset = table_end;
    for (unsigned i = 0; i < JR_DIAGBUNDLE407_SECTIONS; i++) {
        const uint8_t *desc = blob + JR_DIAGBUNDLE407_HEADER_SIZE +
            i * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
        unsigned type = desc[0];
        if (!valid_section_type(type)) return JR_DIAGBUNDLE407_ERR_SECTION;
        unsigned bit = 1u << (type - 1);
        if (seen & bit) return JR_DIAGBUNDLE407_ERR_SECTION;
        seen |= bit;
        uint32_t section_length = get_u32(desc + 4);
        if (!section_length) return JR_DIAGBUNDLE407_ERR_SECTION;
        if ((size_t)section_length > SIZE_MAX - offset)
            return JR_DIAGBUNDLE407_ERR_SIZE;
        offset += section_length;
    }
    if (seen != (1u << JR_DIAGBUNDLE407_SECTIONS) - 1u)
        return JR_DIAGBUNDLE407_ERR_SECTION;
    if (offset != length) return JR_DIAGBUNDLE407_ERR_SIZE;
    if (get_u32(blob + 12) != package_crc(blob, length))
        return JR_DIAGBUNDLE407_ERR_CHECKSUM;
    return JR_DIAGBUNDLE407_OK;
}

int jr_diagbundle407_export(struct jr_diagbundle407 *b,
                            const struct jr_diagbundle407_section *sections,
                            unsigned count, uint32_t created_ms,
                            int have_time, const char *path)
{
    if (!b || !b->active || !b->ops || !sections || !text_present(path))
        return fail(b, JR_DIAGBUNDLE407_ERR_INPUT);
    uint8_t blob[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE];
    size_t length = 0;
    int result = jr_diagbundle407_encode(sections, count, created_ms,
                                         have_time, blob, sizeof blob,
                                         &length);
    if (result != JR_DIAGBUNDLE407_OK) return fail(b, result);
    if (!b->ops->open_write(b->ops->ctx, path))
        return fail(b, JR_DIAGBUNDLE407_ERR_FILE);
    int ok = b->ops->write(b->ops->ctx, blob, length) == 1;
    b->ops->close_write(b->ops->ctx);
    if (!ok) return fail(b, JR_DIAGBUNDLE407_ERR_FILE);
    b->exports++;
    b->result = JR_DIAGBUNDLE407_OK;
    return JR_DIAGBUNDLE407_OK;
}
