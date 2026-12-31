#include "install407.h"
#include "target407.h"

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

static int power_of_two(uint32_t v)
{
    return v && !(v & (v - 1u));
}

static uint32_t align_up(uint32_t value, uint32_t alignment)
{
    if (!alignment || value > 0xffffffffu - (alignment - 1u)) return 0;
    return (value + alignment - 1u) & ~(alignment - 1u);
}

static int version_pair_valid(uint32_t garmin, uint32_t radio)
{
    return jr_target407_accepts(radio, garmin);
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
    put_le16(out + 4, JR_INSTALL407_RECORD_VERSION);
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
    put_le32(out + 44, r->jarmin_load_address);
    put_le32(out + 48, r->jarmin_entry);
    put_le32(out + 52, r->stock_cpu0_crc32);
    put_le32(out + 56, r->stock_cpu0_size);
    put_le32(out + 60, r->stock_gcd_crc32);
    put_le32(out + 64, r->stock_gcd_size);
    put_le32(out + 68, r->sequence);
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++) {
        out[72 + i] = r->installation_id[i];
        out[88 + i] = r->trial_id[i];
    }
    uint32_t crc = crc32_bytes(out, JR_INSTALL407_RECORD_SIZE);
    put_le32(out + 108, crc);
}

static int parse_record(const uint8_t in[JR_INSTALL407_RECORD_SIZE],
                        struct jr_install407_record *r)
{
    if (get_le32(in) != JR_INSTALL407_RECORD_MAGIC) return 0;
    uint16_t version = get_le16(in + 4);
    uint16_t size = get_le16(in + 6);
    size_t record_size = 0;
    size_t crc_offset = 0;
    if (version == JR_INSTALL407_RECORD_VERSION &&
        size == JR_INSTALL407_RECORD_SIZE) {
        record_size = JR_INSTALL407_RECORD_SIZE;
        crc_offset = 108;
    } else if (version == 2 && size == JR_INSTALL407_RECORD_V2_SIZE) {
        record_size = JR_INSTALL407_RECORD_V2_SIZE;
        crc_offset = 76;
    } else {
        return 0;
    }
    uint8_t copy[JR_INSTALL407_RECORD_SIZE];
    clear_bytes(copy, sizeof copy);
    for (size_t i = 0; i < record_size; i++) copy[i] = in[i];
    put_le32(copy + crc_offset, 0);
    uint32_t stored_crc = get_le32(in + crc_offset);
    if (stored_crc != crc32_bytes(copy, record_size)) return 0;
    clear_bytes(r, sizeof *r);
    r->version = version;
    r->active_slot = get_le32(in + 8);
    r->state = get_le32(in + 12);
    r->boot_attempts = get_le32(in + 16);
    r->boot_limit = get_le32(in + 20);
    r->jarmin_crc32 = get_le32(in + 24);
    r->jarmin_size = get_le32(in + 28);
    r->garmin_version = get_le32(in + 32);
    r->radio_release = get_le32(in + 36);
    r->package_crc32 = get_le32(in + 40);
    r->jarmin_load_address = get_le32(in + 44);
    r->jarmin_entry = get_le32(in + 48);
    r->stock_cpu0_crc32 = get_le32(in + 52);
    r->stock_cpu0_size = get_le32(in + 56);
    r->stock_gcd_crc32 = get_le32(in + 60);
    r->stock_gcd_size = get_le32(in + 64);
    r->sequence = get_le32(in + 68);
    if (version == JR_INSTALL407_RECORD_VERSION) {
        for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++) {
            r->installation_id[i] = in[72 + i];
            r->trial_id[i] = in[88 + i];
        }
    }
    return 1;
}

int jr_install407_record_valid(const struct jr_install407_record *r)
{
    if (!r) return 0;
    if (r->active_slot != JR_INSTALL407_SLOT_STOCK &&
        r->active_slot != JR_INSTALL407_SLOT_JARMIN) return 0;
    if (r->state != JR_INSTALL407_STATE_STOCK &&
        r->state != JR_INSTALL407_STATE_TRIAL &&
        r->state != JR_INSTALL407_STATE_CONFIRMED &&
        r->state != JR_INSTALL407_STATE_RESCUE) return 0;
    if (!r->boot_limit || r->boot_limit > 32 ||
        r->boot_attempts > r->boot_limit) return 0;
    if (!version_pair_valid(r->garmin_version, r->radio_release)) return 0;
    if (!r->stock_cpu0_size || !r->stock_gcd_size || !r->sequence) return 0;
    if (r->state == JR_INSTALL407_STATE_STOCK ||
        r->state == JR_INSTALL407_STATE_RESCUE) {
        if (r->active_slot != JR_INSTALL407_SLOT_STOCK) return 0;
        if (r->state == JR_INSTALL407_STATE_RESCUE &&
            !r->stock_cpu0_crc32 && !r->stock_gcd_crc32) return 0;
        return 1;
    }
    if (r->active_slot != JR_INSTALL407_SLOT_JARMIN) return 0;
    if (!r->jarmin_crc32 || !r->jarmin_size ||
        !r->jarmin_load_address) return 0;
    if (r->jarmin_size > 0xffffffffu - r->jarmin_load_address) return 0;
    if (r->jarmin_entry < r->jarmin_load_address ||
        r->jarmin_entry - r->jarmin_load_address >= r->jarmin_size) return 0;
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
    if (!power_of_two(l->erase_size) || !power_of_two(l->write_size))
        return 0;
    if (l->erase_size < JR_INSTALL407_RECORD_SIZE ||
        l->write_size > 256 || l->write_size > l->erase_size ||
        (l->erase_size % l->write_size)) return 0;
    uint32_t record_span = align_up(JR_INSTALL407_RECORD_SIZE,
                                    l->write_size);
    if (!record_span || record_span > l->erase_size) return 0;
    if (l->boot_record_size < 2u * l->erase_size) return 0;
    if ((l->jarmin_slot_offset % l->erase_size) ||
        (l->jarmin_slot_size % l->erase_size) ||
        (l->boot_record_offset % l->erase_size) ||
        (l->boot_record_size % l->erase_size) ||
        (l->stock_cpu0_offset % l->erase_size) ||
        (l->stock_cpu0_size % l->erase_size) ||
        (l->stock_gcd_offset % l->erase_size) ||
        (l->stock_gcd_size % l->erase_size)) return 0;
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

static int region_span_ok(const struct jr_install407_layout *l,
                          uint32_t region_size, uint32_t blob_size)
{
    uint32_t span = align_up(blob_size, l->erase_size);
    return blob_size && span && span <= region_size;
}

static void clear_runtime_evidence(struct jr_install407 *d)
{
    if (!d) return;
    clear_bytes(&d->runtime_evidence, sizeof d->runtime_evidence);
    d->runtime_valid = 0;
}

int jr_install407_load_package(struct jr_install407 *d,
                               uint32_t package_limit)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    d->package_loaded = 0;
    clear_runtime_evidence(d);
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
        h.package_size != package_limit) return JR_INSTALL407_ERR_PACKAGE;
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
    if (!region_span_ok(&d->layout, d->layout.jarmin_slot_size,
                        h.jarmin_size) ||
        !region_span_ok(&d->layout, d->layout.stock_cpu0_size,
                        h.stock_cpu0_size) ||
        !region_span_ok(&d->layout, d->layout.stock_gcd_size,
                        h.stock_gcd_size))
        return JR_INSTALL407_ERR_LAYOUT;
    d->header = h;
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    d->package_loaded = 1;
    return JR_INSTALL407_OK;
}

static int stock_blobs_valid(struct jr_install407 *d, uint32_t cpu0_size,
                             uint32_t cpu0_crc, uint32_t gcd_size,
                             uint32_t gcd_crc)
{
    if (!region_span_ok(&d->layout, d->layout.stock_cpu0_size, cpu0_size) ||
        !region_span_ok(&d->layout, d->layout.stock_gcd_size, gcd_size))
        return 0;
    uint32_t crc = 0;
    if (flash_crc(d, d->layout.stock_cpu0_offset, cpu0_size, &crc) !=
        JR_INSTALL407_OK || crc != cpu0_crc) return 0;
    if (flash_crc(d, d->layout.stock_gcd_offset, gcd_size, &crc) !=
        JR_INSTALL407_OK || crc != gcd_crc) return 0;
    return 1;
}

int jr_install407_validate_stock(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    if (!region_span_ok(&d->layout, d->layout.stock_cpu0_size,
                        d->header.stock_cpu0_size) ||
        !region_span_ok(&d->layout, d->layout.stock_gcd_size,
                        d->header.stock_gcd_size))
        return JR_INSTALL407_ERR_LAYOUT;
    uint32_t crc = 0;
    int rc;
    if ((rc = flash_crc(d, d->layout.stock_cpu0_offset,
                        d->header.stock_cpu0_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_cpu0_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    if ((rc = flash_crc(d, d->layout.stock_gcd_offset,
                        d->header.stock_gcd_size, &crc)) !=
        JR_INSTALL407_OK) return rc;
    if (crc != d->header.stock_gcd_crc32)
        return JR_INSTALL407_ERR_CHECKSUM;
    return JR_INSTALL407_OK;
}

static uint32_t record_copy_offset(const struct jr_install407 *d,
                                   unsigned copy)
{
    return d->layout.boot_record_offset + (uint32_t)copy *
        d->layout.erase_size;
}

static int sequence_is_newer(uint32_t candidate, uint32_t current)
{
    return (int32_t)(candidate - current) > 0;
}

static int id_nonzero(const uint8_t id[JR_INSTALL407_ID_BYTES])
{
    uint8_t any = 0;
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++) any |= id[i];
    return any != 0;
}

static int make_unique_id(struct jr_install407 *d,
                          uint8_t out[JR_INSTALL407_ID_BYTES])
{
    if (!out) return JR_INSTALL407_ERR_INPUT;
    clear_bytes(out, JR_INSTALL407_ID_BYTES);
    if (!d || !d->ops || !d->ops->entropy)
        return JR_INSTALL407_ERR_ENTROPY;
    if (d->ops->entropy(d->ops->ctx, out, JR_INSTALL407_ID_BYTES) != 1 ||
        !id_nonzero(out))
        return JR_INSTALL407_ERR_ENTROPY;
    return JR_INSTALL407_OK;
}

static int scan_records(struct jr_install407 *d,
                        struct jr_install407_record *best,
                        unsigned *best_copy, uint32_t *best_seq,
                        int *have)
{
    if (!d || !d->ops || !best || !best_copy || !best_seq || !have)
        return 0;
    int read_fail = 0;
    *have = 0;
    *best_seq = 0;
    *best_copy = 0;
    for (unsigned copy = 0; copy < 2; copy++) {
        uint8_t raw[JR_INSTALL407_RECORD_SIZE];
        if (!d->ops->flash_read(d->ops->ctx,
                                record_copy_offset(d, copy), raw,
                                sizeof raw)) {
            read_fail = 1;
            continue;
        }
        struct jr_install407_record r;
        if (!parse_record(raw, &r) || !jr_install407_record_valid(&r))
            continue;
        if (!*have || sequence_is_newer(r.sequence, *best_seq)) {
            *best = r;
            *best_copy = copy;
            *best_seq = r.sequence;
            *have = 1;
        }
    }
    return read_fail;
}

static int erase_blocks(struct jr_install407 *d, uint32_t offset,
                        uint32_t span)
{
    if (!d || !d->ops || !span ||
        (offset % d->layout.erase_size) ||
        (span % d->layout.erase_size)) return 0;
    for (uint32_t done = 0; done < span; done += d->layout.erase_size)
        if (!d->ops->flash_erase(d->ops->ctx, offset + done,
                                 d->layout.erase_size))
            return 0;
    return 1;
}

static int write_pages(struct jr_install407 *d, uint32_t offset,
                       const uint8_t *data, uint32_t len)
{
    if (!d || !d->ops || !data || !len) return 0;
    if (!d->layout.write_size ||
        (offset % d->layout.write_size)) return 0;
    uint8_t page[256];
    uint32_t done = 0;
    while (done < len) {
        uint32_t chunk = len - done;
        if (chunk > d->layout.write_size) chunk = d->layout.write_size;
        for (uint32_t i = 0; i < d->layout.write_size; i++)
            page[i] = 0xff;
        for (uint32_t i = 0; i < chunk; i++)
            page[i] = data[done + i];
        if (!d->ops->flash_write(d->ops->ctx, offset + done, page,
                                 d->layout.write_size))
            return 0;
        done += chunk;
    }
    return 1;
}

static int read_record(struct jr_install407 *d,
                       struct jr_install407_record *out)
{
    if (!d || !out) return JR_INSTALL407_ERR_INPUT;
    struct jr_install407_record best;
    unsigned best_copy = 0;
    uint32_t best_seq = 0;
    int have = 0;
    int read_fail = scan_records(d, &best, &best_copy, &best_seq, &have);
    if (!have) return read_fail ? JR_INSTALL407_ERR_IO :
        JR_INSTALL407_ERR_CHECKSUM;
    *out = best;
    return JR_INSTALL407_OK;
}

static int write_record(struct jr_install407 *d,
                        struct jr_install407_record *r)
{
    if (!d || !r) return JR_INSTALL407_ERR_INPUT;
    struct jr_install407_record best;
    unsigned best_copy = 0;
    uint32_t best_seq = 0;
    int have = 0;
    int read_fail = scan_records(d, &best, &best_copy, &best_seq, &have);
    if (read_fail) return JR_INSTALL407_ERR_IO;
    unsigned target = have ? (best_copy == 0 ? 1u : 0u) : 0u;
    uint32_t next_seq = have ? best_seq + 1u : 1u;
    if (!next_seq) next_seq = 1u;
    struct jr_install407_record out = *r;
    out.sequence = next_seq;
    out.version = JR_INSTALL407_RECORD_VERSION;
    uint8_t raw[JR_INSTALL407_RECORD_SIZE];
    serialize_record(&out, raw);
    uint32_t offset = record_copy_offset(d, target);
    if (!erase_blocks(d, offset, d->layout.erase_size))
        return JR_INSTALL407_ERR_IO;
    if (!write_pages(d, offset, raw, sizeof raw))
        return JR_INSTALL407_ERR_IO;
    uint8_t check[JR_INSTALL407_RECORD_SIZE];
    if (!d->ops->flash_read(d->ops->ctx, offset, check, sizeof check))
        return JR_INSTALL407_ERR_IO;
    for (unsigned i = 0; i < sizeof check; i++)
        if (check[i] != raw[i]) return JR_INSTALL407_ERR_VERIFY;
    *r = out;
    return JR_INSTALL407_OK;
}

static int write_blob(struct jr_install407 *d, uint32_t package_offset,
                      uint32_t flash_offset, uint32_t size, uint32_t crc)
{
    uint32_t erase_span = align_up(size, d->layout.erase_size);
    if (!erase_span || !erase_blocks(d, flash_offset, erase_span))
        return JR_INSTALL407_ERR_IO;
    uint8_t page[256];
    uint32_t done = 0;
    while (done < size) {
        uint32_t left = size - done;
        uint32_t chunk = left > d->layout.write_size ?
            d->layout.write_size : left;
        for (uint32_t i = 0; i < d->layout.write_size; i++)
            page[i] = 0xff;
        if (!d->ops->package_read(d->ops->ctx, package_offset + done,
                                  page, chunk))
            return JR_INSTALL407_ERR_IO;
        if (!d->ops->flash_write(d->ops->ctx, flash_offset + done, page,
                                 d->layout.write_size))
            return JR_INSTALL407_ERR_IO;
        done += chunk;
    }
    uint32_t actual = 0;
    int rc = flash_crc(d, flash_offset, size, &actual);
    if (rc != JR_INSTALL407_OK) return rc;
    if (actual != crc) return JR_INSTALL407_ERR_VERIFY;
    return JR_INSTALL407_OK;
}

static void fill_stock_record(const struct jr_install407 *d,
                              uint32_t state,
                              uint32_t garmin_version, uint32_t radio_release,
                              uint32_t cpu0_crc, uint32_t cpu0_size,
                              uint32_t gcd_crc, uint32_t gcd_size,
                              uint32_t package_crc,
                              struct jr_install407_record *r)
{
    clear_bytes(r, sizeof *r);
    r->version = JR_INSTALL407_RECORD_VERSION;
    r->active_slot = JR_INSTALL407_SLOT_STOCK;
    r->state = state;
    r->boot_attempts = 0;
    r->boot_limit = JR_INSTALL407_BOOT_LIMIT;
    r->garmin_version = garmin_version;
    r->radio_release = radio_release;
    r->package_crc32 = package_crc;
    r->stock_cpu0_crc32 = cpu0_crc;
    r->stock_cpu0_size = cpu0_size;
    r->stock_gcd_crc32 = gcd_crc;
    r->stock_gcd_size = gcd_size;
    (void)d;
}

static void make_stock_from_header(const struct jr_install407 *d,
                                   uint32_t state,
                                   struct jr_install407_record *r)
{
    fill_stock_record(d, state, d->device.garmin_version,
                      d->device.radio_release, d->header.stock_cpu0_crc32,
                      d->header.stock_cpu0_size,
                      d->header.stock_gcd_crc32,
                      d->header.stock_gcd_size,
                      d->header.header_crc32, r);
}

static void make_stock_like(const struct jr_install407 *d,
                            const struct jr_install407_record *source,
                            uint32_t state,
                            struct jr_install407_record *r)
{
    fill_stock_record(d, state, source->garmin_version,
                      source->radio_release, source->stock_cpu0_crc32,
                      source->stock_cpu0_size, source->stock_gcd_crc32,
                      source->stock_gcd_size, source->package_crc32, r);
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++)
        r->installation_id[i] = source->installation_id[i];
}

static int stock_valid_for_record(struct jr_install407 *d,
                                  const struct jr_install407_record *rec)
{
    if (!rec) return 0;
    return stock_blobs_valid(d, rec->stock_cpu0_size,
                             rec->stock_cpu0_crc32, rec->stock_gcd_size,
                             rec->stock_gcd_crc32);
}

int jr_install407_install(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    clear_runtime_evidence(d);
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    rc = jr_install407_validate_stock(d);
    if (rc != JR_INSTALL407_OK) return rc;
    uint8_t installation_id[JR_INSTALL407_ID_BYTES];
    rc = make_unique_id(d, installation_id);
    if (rc != JR_INSTALL407_OK) return rc;
    rc = write_blob(d, d->header.jarmin_offset,
                    d->layout.jarmin_slot_offset, d->header.jarmin_size,
                    d->header.jarmin_crc32);
    if (rc != JR_INSTALL407_OK) return rc;
    struct jr_install407_record rec;
    clear_bytes(&rec, sizeof rec);
    rec.version = JR_INSTALL407_RECORD_VERSION;
    rec.active_slot = JR_INSTALL407_SLOT_JARMIN;
    rec.state = JR_INSTALL407_STATE_TRIAL;
    rec.boot_attempts = 0;
    rec.boot_limit = JR_INSTALL407_BOOT_LIMIT;
    rec.jarmin_crc32 = d->header.jarmin_crc32;
    rec.jarmin_size = d->header.jarmin_size;
    rec.garmin_version = d->device.garmin_version;
    rec.radio_release = d->device.radio_release;
    rec.package_crc32 = d->header.header_crc32;
    rec.jarmin_load_address = d->header.jarmin_load_address;
    rec.jarmin_entry = d->header.jarmin_entry;
    rec.stock_cpu0_crc32 = d->header.stock_cpu0_crc32;
    rec.stock_cpu0_size = d->header.stock_cpu0_size;
    rec.stock_gcd_crc32 = d->header.stock_gcd_crc32;
    rec.stock_gcd_size = d->header.stock_gcd_size;
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++) {
        rec.installation_id[i] = installation_id[i];
        rec.trial_id[i] = 0;
    }
    rc = write_record(d, &rec);
    if (rc != JR_INSTALL407_OK) return rc;
    d->record = rec;
    d->record_loaded = 1;
    return JR_INSTALL407_OK;
}

static int fallback_selection(struct jr_install407 *d,
                              const struct jr_install407_record *current,
                              uint32_t *slot)
{
    int stock_ok = stock_valid_for_record(d, current);
    struct jr_install407_record next;
    make_stock_like(d, current,
                    stock_ok ? JR_INSTALL407_STATE_STOCK :
                               JR_INSTALL407_STATE_RESCUE, &next);
    int rc = write_record(d, &next);
    if (rc == JR_INSTALL407_OK) {
        d->record = next;
        d->record_loaded = 1;
        *slot = stock_ok ? JR_INSTALL407_SLOT_STOCK :
            JR_INSTALL407_SLOT_RESCUE;
        return JR_INSTALL407_OK;
    }
    *slot = stock_ok ? JR_INSTALL407_SLOT_STOCK :
        JR_INSTALL407_SLOT_RESCUE;
    return rc;
}

static int stock_valid_from_header(struct jr_install407 *d)
{
    if (!d || !d->package_loaded) return 0;
    return stock_blobs_valid(d, d->header.stock_cpu0_size,
                             d->header.stock_cpu0_crc32,
                             d->header.stock_gcd_size,
                             d->header.stock_gcd_crc32);
}

static int select_without_record(struct jr_install407 *d, uint32_t *slot,
                                 int read_rc)
{
    d->record_loaded = 0;
    *slot = JR_INSTALL407_SLOT_RESCUE;
    if (stock_valid_from_header(d)) {
        *slot = JR_INSTALL407_SLOT_STOCK;
        return read_rc == JR_INSTALL407_ERR_IO ?
            JR_INSTALL407_ERR_IO : JR_INSTALL407_OK;
    }
    if (!d->package_loaded) return read_rc;
    struct jr_install407_record rescue;
    make_stock_from_header(d, JR_INSTALL407_STATE_RESCUE, &rescue);
    (void)make_unique_id(d, rescue.installation_id);
    int rc = write_record(d, &rescue);
    if (rc == JR_INSTALL407_OK) {
        d->record = rescue;
        d->record_loaded = 1;
        *slot = JR_INSTALL407_SLOT_RESCUE;
        return read_rc == JR_INSTALL407_ERR_IO ?
            JR_INSTALL407_ERR_IO : JR_INSTALL407_OK;
    }
    *slot = JR_INSTALL407_SLOT_RESCUE;
    return rc;
}

int jr_install407_boot_select(struct jr_install407 *d, uint32_t *slot)
{
    if (!d || !d->active || !slot) return JR_INSTALL407_ERR_INPUT;
    clear_runtime_evidence(d);
    *slot = JR_INSTALL407_SLOT_RESCUE;
    struct jr_install407_record rec;
    int rc = read_record(d, &rec);
    if (rc != JR_INSTALL407_OK)
        return select_without_record(d, slot, rc);
    d->record = rec;
    d->record_loaded = 1;
    if (rec.state == JR_INSTALL407_STATE_RESCUE) {
        *slot = JR_INSTALL407_SLOT_RESCUE;
        return JR_INSTALL407_OK;
    }
    if (rec.active_slot != JR_INSTALL407_SLOT_JARMIN ||
        rec.state == JR_INSTALL407_STATE_STOCK) {
        if (stock_valid_for_record(d, &rec)) {
            *slot = JR_INSTALL407_SLOT_STOCK;
            return JR_INSTALL407_OK;
        }
        return fallback_selection(d, &rec, slot);
    }
    if (rec.garmin_version != d->device.garmin_version ||
        rec.radio_release != d->device.radio_release ||
        !region_span_ok(&d->layout, d->layout.jarmin_slot_size,
                        rec.jarmin_size))
        return fallback_selection(d, &rec, slot);
    uint32_t crc = 0;
    if (flash_crc(d, d->layout.jarmin_slot_offset, rec.jarmin_size,
                  &crc) != JR_INSTALL407_OK ||
        crc != rec.jarmin_crc32)
        return fallback_selection(d, &rec, slot);
    if (rec.state == JR_INSTALL407_STATE_CONFIRMED) {
        *slot = JR_INSTALL407_SLOT_JARMIN;
        return JR_INSTALL407_OK;
    }
    if (rec.state != JR_INSTALL407_STATE_TRIAL)
        return fallback_selection(d, &rec, slot);
    if (rec.boot_attempts >= rec.boot_limit)
        return fallback_selection(d, &rec, slot);
    struct jr_install407_record updated = rec;
    updated.version = JR_INSTALL407_RECORD_VERSION;
    updated.boot_attempts++;
    if (!id_nonzero(updated.installation_id)) {
        rc = make_unique_id(d, updated.installation_id);
        if (rc != JR_INSTALL407_OK) {
            int wrc = fallback_selection(d, &rec, slot);
            return wrc == JR_INSTALL407_OK ? rc : wrc;
        }
    }
    rc = make_unique_id(d, updated.trial_id);
    if (rc != JR_INSTALL407_OK) {
        int wrc = fallback_selection(d, &rec, slot);
        return wrc == JR_INSTALL407_OK ? rc : wrc;
    }
    rc = write_record(d, &updated);
    if (rc != JR_INSTALL407_OK) {
        *slot = stock_valid_for_record(d, &rec) ?
            JR_INSTALL407_SLOT_STOCK : JR_INSTALL407_SLOT_RESCUE;
        return rc;
    }
    d->record = updated;
    *slot = JR_INSTALL407_SLOT_JARMIN;
    return JR_INSTALL407_OK;
}

static int runtime_evidence_check(
    struct jr_install407 *d, const struct jr_install407_runtime_evidence *ev,
    int commit)
{
    if (!d || !d->active || !ev) return JR_INSTALL407_ERR_STATE;
    struct jr_install407_record rec;
    if (read_record(d, &rec) != JR_INSTALL407_OK)
        return JR_INSTALL407_ERR_STATE;
    if (rec.active_slot != JR_INSTALL407_SLOT_JARMIN ||
        (rec.state != JR_INSTALL407_STATE_TRIAL &&
         rec.state != JR_INSTALL407_STATE_CONFIRMED))
        return JR_INSTALL407_ERR_STATE;
    if (rec.state == JR_INSTALL407_STATE_TRIAL && !rec.boot_attempts)
        return JR_INSTALL407_ERR_STATE;
    if (rec.garmin_version != d->device.garmin_version ||
        rec.radio_release != d->device.radio_release)
        return JR_INSTALL407_ERR_VERSION;
    if (!id_nonzero(rec.installation_id) || !id_nonzero(rec.trial_id) ||
        !id_nonzero(ev->installation_id) || !id_nonzero(ev->trial_id))
        return JR_INSTALL407_ERR_STATE;
    int ids_match = 1;
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++) {
        if (rec.installation_id[i] != ev->installation_id[i] ||
            rec.trial_id[i] != ev->trial_id[i]) ids_match = 0;
    }
    if (!ids_match) return JR_INSTALL407_ERR_STATE;
    if (!ev->initialized || ev->health_result != 0)
        return JR_INSTALL407_ERR_STATE;
    if (ev->jarmin_crc32 != rec.jarmin_crc32 ||
        ev->jarmin_size != rec.jarmin_size ||
        ev->jarmin_load_address != rec.jarmin_load_address ||
        ev->jarmin_entry != rec.jarmin_entry ||
        ev->header_crc32 != rec.package_crc32)
        return JR_INSTALL407_ERR_VERIFY;
    if (rec.state == JR_INSTALL407_STATE_TRIAL &&
        (ev->record_sequence != rec.sequence ||
         ev->boot_attempts != rec.boot_attempts))
        return JR_INSTALL407_ERR_STATE;
    if (d->package_loaded) {
        if (d->header.garmin_version != rec.garmin_version ||
            d->header.radio_release != rec.radio_release)
            return JR_INSTALL407_ERR_VERSION;
        if (d->header.jarmin_crc32 != rec.jarmin_crc32 ||
            d->header.jarmin_size != rec.jarmin_size ||
            d->header.jarmin_load_address != rec.jarmin_load_address ||
            d->header.jarmin_entry != rec.jarmin_entry ||
            d->header.header_crc32 != rec.package_crc32)
            return JR_INSTALL407_ERR_VERIFY;
    }
    uint32_t crc = 0;
    if (flash_crc(d, d->layout.jarmin_slot_offset, rec.jarmin_size,
                  &crc) != JR_INSTALL407_OK ||
        crc != rec.jarmin_crc32) return JR_INSTALL407_ERR_VERIFY;
    if (rec.state == JR_INSTALL407_STATE_CONFIRMED) {
        d->record = rec;
        d->record_loaded = 1;
        return JR_INSTALL407_OK;
    }
    if (!commit) return JR_INSTALL407_OK;
    rec.state = JR_INSTALL407_STATE_CONFIRMED;
    rec.boot_attempts = 0;
    int rc = write_record(d, &rec);
    if (rc != JR_INSTALL407_OK) return rc;
    d->record = rec;
    d->record_loaded = 1;
    return JR_INSTALL407_OK;
}

int jr_install407_report_runtime(
    struct jr_install407 *d,
    const struct jr_install407_runtime_evidence *evidence)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    struct jr_install407_runtime_evidence snapshot;
    if (evidence) snapshot = *evidence;
    else clear_bytes(&snapshot, sizeof snapshot);
    clear_runtime_evidence(d);
    if (!evidence) return JR_INSTALL407_ERR_STATE;
    int rc = runtime_evidence_check(d, &snapshot, 0);
    if (rc != JR_INSTALL407_OK) return rc;
    d->runtime_evidence = snapshot;
    d->runtime_valid = 1;
    return JR_INSTALL407_OK;
}

int jr_install407_confirm_runtime(
    struct jr_install407 *d,
    const struct jr_install407_runtime_evidence *evidence)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    struct jr_install407_runtime_evidence snapshot;
    if (evidence) snapshot = *evidence;
    else clear_bytes(&snapshot, sizeof snapshot);
    clear_runtime_evidence(d);
    if (!evidence) return JR_INSTALL407_ERR_STATE;
    int rc = runtime_evidence_check(d, &snapshot, 1);
    if (rc != JR_INSTALL407_OK) return rc;
    d->runtime_evidence = snapshot;
    d->runtime_valid = 1;
    return JR_INSTALL407_OK;
}

int jr_install407_confirm(struct jr_install407 *d)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->runtime_valid) return JR_INSTALL407_ERR_STATE;
    return jr_install407_confirm_runtime(d, &d->runtime_evidence);
}

int jr_install407_confirm_evidence(struct jr_install407 *d,
                                   uint32_t observed_jarmin_crc32,
                                   uint32_t observed_header_crc32)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->runtime_valid) return JR_INSTALL407_ERR_STATE;
    if (d->runtime_evidence.jarmin_crc32 != observed_jarmin_crc32 ||
        d->runtime_evidence.header_crc32 != observed_header_crc32)
        return JR_INSTALL407_ERR_VERIFY;
    return jr_install407_confirm_runtime(d, &d->runtime_evidence);
}

int jr_install407_record_identity(const struct jr_install407 *d,
                                  uint32_t *sequence,
                                  uint32_t *boot_attempts)
{
    if (!d || !d->record_loaded) return 0;
    if (sequence) *sequence = d->record.sequence;
    if (boot_attempts) *boot_attempts = d->record.boot_attempts;
    return 1;
}

int jr_install407_recover_stock(struct jr_install407 *d, int restore_images)
{
    if (!d || !d->active) return JR_INSTALL407_ERR_STATE;
    if (!d->package_loaded) return JR_INSTALL407_ERR_STATE;
    clear_runtime_evidence(d);
    int rc = verify_payloads(d);
    if (rc != JR_INSTALL407_OK) return rc;
    uint8_t installation_id[JR_INSTALL407_ID_BYTES];
    if (make_unique_id(d, installation_id) != JR_INSTALL407_OK)
        clear_bytes(installation_id, sizeof installation_id);
    struct jr_install407_record rescue;
    make_stock_from_header(d, JR_INSTALL407_STATE_RESCUE, &rescue);
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++)
        rescue.installation_id[i] = installation_id[i];
    rc = write_record(d, &rescue);
    if (rc != JR_INSTALL407_OK) return JR_INSTALL407_ERR_RECOVERY;
    d->record = rescue;
    d->record_loaded = 1;
    if (restore_images) {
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
    }
    rc = jr_install407_validate_stock(d);
    if (rc != JR_INSTALL407_OK) return rc;
    struct jr_install407_record stock;
    make_stock_from_header(d, JR_INSTALL407_STATE_STOCK, &stock);
    for (unsigned i = 0; i < JR_INSTALL407_ID_BYTES; i++)
        stock.installation_id[i] = installation_id[i];
    rc = write_record(d, &stock);
    if (rc != JR_INSTALL407_OK) return JR_INSTALL407_ERR_RECOVERY;
    d->record = stock;
    d->record_loaded = 1;
    return JR_INSTALL407_OK;
}
