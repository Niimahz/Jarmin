#include "install407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static uint16_t get_le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    return crc;
}

static uint32_t crc32_final(uint32_t crc)
{
    return crc ^ 0xffffffffu;
}

static uint32_t crc32_bytes(const uint8_t *p, size_t n)
{
    return crc32_final(crc32_update(0xffffffffu, p, n));
}

static int version_pair_valid(uint32_t garmin, uint32_t radio)
{
    return (garmin == JR_INSTALL407_GARMIN_407 &&
            radio == JR_INSTALL407_RADIO_500007) ||
        (garmin == JR_INSTALL407_GARMIN_511 &&
         radio == JR_INSTALL407_RADIO_500101);
}

static int range_ok(uint32_t offset, uint32_t size)
{
    return size && size <= 0xffffffffu - offset;
}

static int overlap(uint32_t a_off, uint32_t a_size, uint32_t b_off,
                   uint32_t b_size)
{
    return a_off < b_off + b_size && b_off < a_off + a_size;
}

static void serialize_header(const struct jr_install407_header *h,
                             uint8_t out[JR_INSTALL407_HEADER_SIZE])
{
    clear_bytes(out, JR_INSTALL407_HEADER_SIZE);
    put_le32(out, JR_INSTALL407_MAGIC);
    put_le16(out + 4, 1);
    put_le16(out + 6, JR_INSTALL407_HEADER_SIZE);
    put_le32(out + 8, h->hwid);
    put_le32(out + 12, h->garmin_version);
    put_le32(out + 16, h->radio_release);
    put_le32(out + 20, h->flags);
    put_le32(out + 24, h->jarmin_load_address);
    put_le32(out + 28, h->jarmin_entry);
    put_le32(out + 32, h->jarmin_size);
    put_le32(out + 36, h->jarmin_crc32);
    put_le32(out + 40, h->jarmin_offset);
    put_le32(out + 44, h->stock_cpu0_size);
    put_le32(out + 48, h->stock_cpu0_crc32);
    put_le32(out + 52, h->stock_cpu0_offset);
    put_le32(out + 56, h->stock_gcd_size);
    put_le32(out + 60, h->stock_gcd_crc32);
    put_le32(out + 64, h->stock_gcd_offset);
    put_le32(out + 68, h->package_size);
    put_le32(out + 72, h->header_crc32);
}

static int parse_header(const uint8_t in[JR_INSTALL407_HEADER_SIZE],
                        struct jr_install407_header *h)
{
    if (get_le32(in) != JR_INSTALL407_MAGIC ||
        get_le16(in + 4) != 1 ||
        get_le16(in + 6) != JR_INSTALL407_HEADER_SIZE) return 0;
    uint8_t copy[JR_INSTALL407_HEADER_SIZE];
    for (unsigned i = 0; i < sizeof copy; i++) copy[i] = in[i];
    put_le32(copy + 72, 0);
    uint32_t stored_crc = get_le32(in + 72);
    if (stored_crc != crc32_bytes(copy, sizeof copy)) return 0;
    clear_bytes(h, sizeof *h);
    h->hwid = get_le32(in + 8);
    h->garmin_version = get_le32(in + 12);
    h->radio_release = get_le32(in + 16);
    h->flags = get_le32(in + 20);
    h->jarmin_load_address = get_le32(in + 24);
    h->jarmin_entry = get_le32(in + 28);
    h->jarmin_size = get_le32(in + 32);
    h->jarmin_crc32 = get_le32(in + 36);
    h->jarmin_offset = get_le32(in + 40);
    h->stock_cpu0_size = get_le32(in + 44);
    h->stock_cpu0_crc32 = get_le32(in + 48);
    h->stock_cpu0_offset = get_le32(in + 52);
    h->stock_gcd_size = get_le32(in + 56);
    h->stock_gcd_crc32 = get_le32(in + 60);
    h->stock_gcd_offset = get_le32(in + 64);
    h->package_size = get_le32(in + 68);
    h->header_crc32 = stored_crc;
    return 1;
}

static void serialize_record(const struct jr_install407_record *r,
                             uint8_t out[JR_INSTALL407_RECORD_SIZE])
{
    clear_bytes(out, JR_INSTALL407_RECORD_SIZE);
    put_le32(out, JR_INSTALL407_RECORD_MAGIC);
    put_le16(out + 4, 1);
    put_le16(out + 6, JR_INSTALL407_RECORD_SIZE);
    put_le32(out + 8, r->active_slot);
    put_le32(out + 12, r->state);
    put_le32(out + 16, r->boot_attempts);
    put_le32(out + 20, r->boot_limit);
    put_le32(out + 24, r->jarmin_crc32);
    put_le32(out + 28, r->jarmin_size);
    put_le32(out + 32, r->garmin_version);
    put_le32(out + 36, r->radio_release);
    put_le32(out + 40, r->package_crc32);
    uint32_t crc = crc32_bytes(out, JR_INSTALL407_RECORD_SIZE);
    put_le32(out + 60, crc);
}

static int parse_record(const uint8_t in[JR_INSTALL407_RECORD_SIZE],
                        struct jr_install407_record *r)
{
    if (get_le32(in) != JR_INSTALL407_RECORD_MAGIC ||
        get_le16(in + 4) != 1 ||
        get_le16(in + 6) != JR_INSTALL407_RECORD_SIZE) return 0;
    uint8_t copy[JR_INSTALL407_RECORD_SIZE];
    for (unsigned i = 0; i < sizeof copy; i++) copy[i] = in[i];
    put_le32(copy + 60, 0);
    uint32_t stored_crc = get_le32(in + 60);
    if (stored_crc != crc32_bytes(copy, sizeof copy)) return 0;
    clear_bytes(r, sizeof *r);
    r->active_slot = get_le32(in + 8);
    r->state = get_le32(in + 12);
    r->boot_attempts = get_le32(in + 16);
    r->boot_limit = get_le32(in + 20);
    r->jarmin_crc32 = get_le32(in + 24);
    r->jarmin_size = get_le32(in + 28);
    r->garmin_version = get_le32(in + 32);
    r->radio_release = get_le32(in + 36);
    r->package_crc32 = get_le32(in + 40);
    return 1;
}

int jr_install407_record_valid(const struct jr_install407_record *r)
{
    if (!r) return 0;
    if (r->active_slot != JR_INSTALL407_SLOT_STOCK &&
        r->active_slot != JR_INSTALL407_SLOT_JARMIN) return 0;
    if (r->state != JR_INSTALL407_STATE_STOCK &&
        r->state != JR_INSTALL407_STATE_TRIAL &&
        r->state != JR_INSTALL407_STATE_CONFIRMED) return 0;
    if (!r->boot_limit || r->boot_limit > 32 ||
        r->boot_attempts > r->boot_limit) return 0;
    if (!version_pair_valid(r->garmin_version, r->radio_release))
        return 0;
    if (r->active_slot == JR_INSTALL407_SLOT_JARMIN ||
        r->state != JR_INSTALL407_STATE_STOCK) {
        if (!r->jarmin_crc32 || !r->jarmin_size) return 0;
    }
    if (r->state == JR_INSTALL407_STATE_STOCK &&
        r->active_slot != JR_INSTALL407_SLOT_STOCK) return 0;
    if (r->state == JR_INSTALL407_STATE_CONFIRMED &&
        r->active_slot != JR_INSTALL407_SLOT_JARMIN) return 0;
    return 1;
}

static int layout_valid(const struct jr_install407_layout *l)
{
    if (!l) return 0;
    if (!range_ok(l->jarmin_slot_offset, l->jarmin_slot_size) ||
        !range_ok(l->boot_record_offset, l->boot_record_size) ||
        !range_ok(l->stock_cpu0_offset, l->stock_cpu0_size) ||
        !range_ok(l->stock_gcd_offset, l->stock_gcd_size))
        return 0;
    if (l->boot_record_size < JR_INSTALL407_RECORD_SIZE) return 0;
    if (overlap(l->jarmin_slot_offset, l->jarmin_slot_size,
                l->boot_record_offset, l->boot_record_size) ||
        overlap(l->jarmin_slot_offset, l->jarmin_slot_size,
                l->stock_cpu0_offset, l->stock_cpu0_size) ||
        overlap(l->jarmin_slot_offset, l->jarmin_slot_size,
                l->stock_gcd_offset, l->stock_gcd_size) ||
        overlap(l->boot_record_offset, l->boot_record_size,
                l->stock_cpu0_offset, l->stock_cpu0_size) ||
        overlap(l->boot_record_offset, l->boot_record_size,
                l->stock_gcd_offset, l->stock_gcd_size) ||
        overlap(l->stock_cpu0_offset, l->stock_cpu0_size,
                l->stock_gcd_offset, l->stock_gcd_size)) return 0;
    return 1;
}

int jr_install407_init(struct jr_install407 *d,
                       const struct jr_install407_ops *ops,
                       const struct jr_install407_layout *layout,
                       const struct jr_install407_device *device)
{
    if (!d || !ops || !ops->package_read || !ops->flash_read ||
        !ops->flash_erase || !ops->flash_write || !layout || !device)
        return JR_INSTALL407_ERR_INPUT;
    if (!layout_valid(layout)) return JR_INSTALL407_ERR_LAYOUT;
    if (device->hwid != JR_INSTALL407_HWID ||
        !version_pair_valid(device->garmin_version,
                            device->radio_release))
        return JR_INSTALL407_ERR_VERSION;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->layout = *layout;
    d->device = *device;
    d->active = 1;
    return JR_INSTALL407_OK;
}

static int package_crc(struct jr_install407 *d, uint32_t offset,
                       uint32_t size, uint32_t *out)
{
    if (!out) return JR_INSTALL407_ERR_INPUT;
    uint32_t crc = 0xffffffffu;
    uint32_t done = 0;
    uint8_t buf[256];
    while (done < size) {
        uint32_t left = size - done;
        size_t chunk = left > sizeof buf ? sizeof buf : (size_t)left;
        if (!d->ops->package_read(d->ops->ctx, offset + done, buf, chunk))
            return JR_INSTALL407_ERR_IO;
        crc = crc32_update(crc, buf, chunk);
        done += (uint32_t)chunk;
    }
    *out = crc32_final(crc);
    return JR_INSTALL407_OK;
}

static int flash_crc(struct jr_install407 *d, uint32_t offset,
                     uint32_t size, uint32_t *out)
{
    if (!out) return JR_INSTALL407_ERR_INPUT;
    uint32_t crc = 0xffffffffu;
    uint32_t done = 0;
    uint8_t buf[256];
    while (done < size) {
        uint32_t left = size - done;
        size_t chunk = left > sizeof buf ? sizeof buf : (size_t)left;
        if (!d->ops->flash_read(d->ops->ctx, offset + done, buf, chunk))
            return JR_INSTALL407_ERR_IO;
        crc = crc32_update(crc, buf, chunk);
        done += (uint32_t)chunk;
    }
    *out = crc32_final(crc);
    return JR_INSTALL407_OK;
}

static int verify_payloads(struct jr_install407 *d)
{
    uint32_t crc = 0;
    int rc;
    if ((rc = package_crc(d, d->header.jarmin_offset,
                          d->header.jarmin_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.jarmin_crc32) return JR_INSTALL407_ERR_CHECKSUM;
    if ((rc = package_crc(d, d->header.stock_cpu0_offset,
                          d->header.stock_cpu0_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_cpu0_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    if ((rc = package_crc(d, d->header.stock_gcd_offset,
                          d->header.stock_gcd_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_gcd_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    return JR_INSTALL407_OK;
}

int jr_install407_load_package(struct jr_install407 *d,
                               uint32_t package_limit)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    d->package_loaded = 0;
    uint8_t raw[JR_INSTALL407_HEADER_SIZE];
    if (!d->ops->package_read(d->ops->ctx, 0, raw, sizeof raw))
        return JR_INSTALL407_ERR_IO;
    struct jr_install407_header h;
    if (!parse_header(raw, &h)) return JR_INSTALL407_ERR_PACKAGE;
    if (h.flags != JR_INSTALL407_FLAG_REQUIRED)
        return JR_INSTALL407_ERR_PACKAGE;
    if (!version_pair_valid(h.garmin_version, h.radio_release) ||
        h.hwid != d->device.hwid ||
        h.garmin_version != d->device.garmin_version ||
        h.radio_release != d->device.radio_release)
        return JR_INSTALL407_ERR_VERSION;
    if (h.package_size < JR_INSTALL407_HEADER_SIZE ||
        h.package_size > package_limit) return JR_INSTALL407_ERR_PACKAGE;
    if (!range_ok(h.jarmin_offset, h.jarmin_size) ||
        !range_ok(h.stock_cpu0_offset, h.stock_cpu0_size) ||
        !range_ok(h.stock_gcd_offset, h.stock_gcd_size))
        return JR_INSTALL407_ERR_PACKAGE;
    if (h.jarmin_offset < JR_INSTALL407_HEADER_SIZE ||
        h.stock_cpu0_offset < JR_INSTALL407_HEADER_SIZE ||
        h.stock_gcd_offset < JR_INSTALL407_HEADER_SIZE ||
        (h.jarmin_offset & 3u) || (h.stock_cpu0_offset & 3u) ||
        (h.stock_gcd_offset & 3u)) return JR_INSTALL407_ERR_PACKAGE;
    if (h.jarmin_offset + h.jarmin_size > h.package_size ||
        h.stock_cpu0_offset + h.stock_cpu0_size > h.package_size ||
        h.stock_gcd_offset + h.stock_gcd_size > h.package_size)
        return JR_INSTALL407_ERR_PACKAGE;
    if (overlap(h.jarmin_offset, h.jarmin_size, h.stock_cpu0_offset,
                h.stock_cpu0_size) ||
        overlap(h.jarmin_offset, h.jarmin_size, h.stock_gcd_offset,
                h.stock_gcd_size) ||
        overlap(h.stock_cpu0_offset, h.stock_cpu0_size,
                h.stock_gcd_offset, h.stock_gcd_size))
        return JR_INSTALL407_ERR_PACKAGE;
    if (!h.jarmin_load_address || !h.jarmin_size ||
        h.jarmin_size > 0xffffffffu - h.jarmin_load_address ||
        h.jarmin_entry < h.jarmin_load_address ||
        h.jarmin_entry - h.jarmin_load_address >= h.jarmin_size)
        return JR_INSTALL407_ERR_PACKAGE;
    if (h.jarmin_size > d->layout.jarmin_slot_size ||
        h.stock_cpu0_size != d->layout.stock_cpu0_size ||
        h.stock_gcd_size != d->layout.stock_gcd_size)
        return JR_INSTALL407_ERR_LAYOUT;
    d->header = h;
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    d->package_loaded = 1;
    return JR_INSTALL407_OK;
}

int jr_install407_validate_stock(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    uint32_t crc = 0;
    int rc;
    if ((rc = flash_crc(d, d->layout.stock_cpu0_offset,
                        d->layout.stock_cpu0_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_cpu0_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    if ((rc = flash_crc(d, d->layout.stock_gcd_offset,
                        d->layout.stock_gcd_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_gcd_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    return JR_INSTALL407_OK;
}

static int read_record(struct jr_install407 *d,
                       struct jr_install407_record *out)
{
    if (!d || !out) return JR_INSTALL407_ERR_INPUT;
    uint8_t raw[JR_INSTALL407_RECORD_SIZE];
    if (!d->ops->flash_read(d->ops->ctx, d->layout.boot_record_offset,
                            raw, sizeof raw))
        return JR_INSTALL407_ERR_IO;
    struct jr_install407_record r;
    if (!parse_record(raw, &r) || !jr_install407_record_valid(&r))
        return JR_INSTALL407_ERR_CHECKSUM;
    *out = r;
    return JR_INSTALL407_OK;
}

static int write_record(struct jr_install407 *d,
                        const struct jr_install407_record *r)
{
    if (!d || !r) return JR_INSTALL407_ERR_INPUT;
    uint8_t raw[JR_INSTALL407_RECORD_SIZE];
    serialize_record(r, raw);
    if (!d->ops->flash_erase(d->ops->ctx, d->layout.boot_record_offset,
                             JR_INSTALL407_RECORD_SIZE))
        return JR_INSTALL407_ERR_IO;
    if (!d->ops->flash_write(d->ops->ctx, d->layout.boot_record_offset,
                             raw, sizeof raw))
        return JR_INSTALL407_ERR_IO;
    uint8_t check[JR_INSTALL407_RECORD_SIZE];
    if (!d->ops->flash_read(d->ops->ctx, d->layout.boot_record_offset,
                            check, sizeof check))
        return JR_INSTALL407_ERR_IO;
    for (unsigned i = 0; i < sizeof check; i++)
        if (check[i] != raw[i]) return JR_INSTALL407_ERR_VERIFY;
    return JR_INSTALL407_OK;
}

static int write_blob(struct jr_install407 *d, uint32_t package_offset,
                      uint32_t flash_offset, uint32_t size, uint32_t crc)
{
    if (!d->ops->flash_erase(d->ops->ctx, flash_offset, size))
        return JR_INSTALL407_ERR_IO;
    uint8_t buf[256];
    uint32_t done = 0;
    while (done < size) {
        uint32_t left = size - done;
        size_t chunk = left > sizeof buf ? sizeof buf : (size_t)left;
        if (!d->ops->package_read(d->ops->ctx, package_offset + done, buf,
                                  chunk)) return JR_INSTALL407_ERR_IO;
        if (!d->ops->flash_write(d->ops->ctx, flash_offset + done, buf,
                                 chunk)) return JR_INSTALL407_ERR_IO;
        done += (uint32_t)chunk;
    }
    uint32_t actual = 0;
    int rc = flash_crc(d, flash_offset, size, &actual);
    if (rc != JR_INSTALL407_OK) return rc;
    if (actual != crc) return JR_INSTALL407_ERR_VERIFY;
    return JR_INSTALL407_OK;
}

static void make_stock_record(const struct jr_install407 *d,
                              struct jr_install407_record *r)
{
    clear_bytes(r, sizeof *r);
    r->active_slot = JR_INSTALL407_SLOT_STOCK;
    r->state = JR_INSTALL407_STATE_STOCK;
    r->boot_attempts = 0;
    r->boot_limit = JR_INSTALL407_BOOT_LIMIT;
    r->garmin_version = d->device.garmin_version;
    r->radio_release = d->device.radio_release;
    r->package_crc32 = d->package_loaded ? d->header.header_crc32 : 0;
}

int jr_install407_install(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    rc = jr_install407_validate_stock(d);
    if (rc != JR_INSTALL407_OK) return rc;
    struct jr_install407_record previous;
    int had_previous = read_record(d, &previous) == JR_INSTALL407_OK;
    rc = write_blob(d, d->header.jarmin_offset,
                    d->layout.jarmin_slot_offset, d->header.jarmin_size,
                    d->header.jarmin_crc32);
    if (rc != JR_INSTALL407_OK) return rc;
    struct jr_install407_record rec;
    clear_bytes(&rec, sizeof rec);
    rec.active_slot = JR_INSTALL407_SLOT_JARMIN;
    rec.state = JR_INSTALL407_STATE_TRIAL;
    rec.boot_attempts = 0;
    rec.boot_limit = JR_INSTALL407_BOOT_LIMIT;
    rec.jarmin_crc32 = d->header.jarmin_crc32;
    rec.jarmin_size = d->header.jarmin_size;
    rec.garmin_version = d->device.garmin_version;
    rec.radio_release = d->device.radio_release;
    rec.package_crc32 = d->header.header_crc32;
    rc = write_record(d, &rec);
    if (rc != JR_INSTALL407_OK) {
        if (had_previous) (void)write_record(d, &previous);
        return rc;
    }
    d->record = rec;
    d->record_loaded = 1;
    return JR_INSTALL407_OK;
}

static void fallback_stock(struct jr_install407 *d,
                           const struct jr_install407_record *current)
{
    struct jr_install407_record stock;
    if (current) {
        stock = *current;
        stock.active_slot = JR_INSTALL407_SLOT_STOCK;
        stock.state = JR_INSTALL407_STATE_STOCK;
        stock.boot_attempts = 0;
        stock.jarmin_crc32 = 0;
        stock.jarmin_size = 0;
    } else {
        make_stock_record(d, &stock);
    }
    (void)write_record(d, &stock);
    d->record = stock;
    d->record_loaded = 1;
}

int jr_install407_boot_select(struct jr_install407 *d, uint32_t *slot)
{
    if (!d || !d->active || !slot) return JR_INSTALL407_ERR_INPUT;
    *slot = JR_INSTALL407_SLOT_STOCK;
    struct jr_install407_record rec;
    if (read_record(d, &rec) != JR_INSTALL407_OK) {
        d->record_loaded = 0;
        return JR_INSTALL407_OK;
    }
    d->record = rec;
    d->record_loaded = 1;
    if (rec.active_slot != JR_INSTALL407_SLOT_JARMIN ||
        rec.state == JR_INSTALL407_STATE_STOCK) return JR_INSTALL407_OK;
    if (rec.garmin_version != d->device.garmin_version ||
        rec.radio_release != d->device.radio_release ||
        rec.jarmin_size > d->layout.jarmin_slot_size) {
        fallback_stock(d, &rec);
        return JR_INSTALL407_OK;
    }
    uint32_t crc = 0;
    if (flash_crc(d, d->layout.jarmin_slot_offset, rec.jarmin_size,
                  &crc) != JR_INSTALL407_OK ||
        crc != rec.jarmin_crc32) {
        fallback_stock(d, &rec);
        return JR_INSTALL407_OK;
    }
    if (rec.state == JR_INSTALL407_STATE_TRIAL) {
        if (rec.boot_attempts >= rec.boot_limit) {
            fallback_stock(d, &rec);
            return JR_INSTALL407_OK;
        }
        rec.boot_attempts++;
        if (write_record(d, &rec) != JR_INSTALL407_OK) {
            *slot = JR_INSTALL407_SLOT_STOCK;
            return JR_INSTALL407_OK;
        }
        d->record = rec;
    }
    *slot = JR_INSTALL407_SLOT_JARMIN;
    return JR_INSTALL407_OK;
}

int jr_install407_confirm(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    struct jr_install407_record rec;
    int rc = read_record(d, &rec);
    if (rc != JR_INSTALL407_OK) return JR_INSTALL407_ERR_STATE;
    if (rec.active_slot != JR_INSTALL407_SLOT_JARMIN ||
        (rec.state != JR_INSTALL407_STATE_TRIAL &&
         rec.state != JR_INSTALL407_STATE_CONFIRMED))
        return JR_INSTALL407_ERR_STATE;
    if (rec.garmin_version != d->device.garmin_version ||
        rec.radio_release != d->device.radio_release)
        return JR_INSTALL407_ERR_VERSION;
    uint32_t crc = 0;
    if (flash_crc(d, d->layout.jarmin_slot_offset, rec.jarmin_size,
                  &crc) != JR_INSTALL407_OK ||
        crc != rec.jarmin_crc32) return JR_INSTALL407_ERR_VERIFY;
    if (rec.state == JR_INSTALL407_STATE_CONFIRMED) return JR_INSTALL407_OK;
    rec.state = JR_INSTALL407_STATE_CONFIRMED;
    rec.boot_attempts = 0;
    rc = write_record(d, &rec);
    if (rc != JR_INSTALL407_OK) return rc;
    d->record = rec;
    d->record_loaded = 1;
    return JR_INSTALL407_OK;
}

int jr_install407_recover_stock(struct jr_install407 *d, int restore_images)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    struct jr_install407_record stock;
    make_stock_record(d, &stock);
    rc = write_record(d, &stock);
    if (rc != JR_INSTALL407_OK) return JR_INSTALL407_ERR_RECOVERY;
    d->record = stock;
    d->record_loaded = 1;
    if (!restore_images) return jr_install407_validate_stock(d);
    if ((rc = write_blob(d, d->header.stock_cpu0_offset,
                         d->layout.stock_cpu0_offset,
                         d->header.stock_cpu0_size,
                         d->header.stock_cpu0_crc32)) !=
        JR_INSTALL407_OK) return rc;
    if ((rc = write_blob(d, d->header.stock_gcd_offset,
                         d->layout.stock_gcd_offset,
                         d->header.stock_gcd_size,
                         d->header.stock_gcd_crc32)) !=
        JR_INSTALL407_OK) return rc;
    return JR_INSTALL407_OK;
}
