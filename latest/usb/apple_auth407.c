#include "apple_auth407.h"

/* ---------- small helpers ---------- */

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_len(const char *s)
{
    int n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

static int find_sub(const uint8_t *buf, size_t len, const char *needle,
                    size_t *at)
{
    int nl = text_len(needle);
    if (nl <= 0 || !buf || !at || (size_t)nl > len) return 0;
    for (size_t i = 0; i + (size_t)nl <= len; i++) {
        int ok = 1;
        for (int j = 0; j < nl; j++) {
            if (buf[i + (size_t)j] != (uint8_t)needle[j]) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            *at = i;
            return 1;
        }
    }
    return 0;
}

static int is_ws(uint8_t c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int is_printable_text(const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        uint8_t c = p[i];
        if (!is_ws(c) && (c < 0x20u || c > 0x7eu)) return 0;
    }
    return 1;
}

static int hex_value(uint8_t c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int base64_value(uint8_t c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    if (c == '=') return 64;
    return -1;
}

/* Decode base64 PEM text in place into out. Returns 1 when decoded, 0 when
 * the requested header is not present, -1 when the PEM is malformed. */
static int pem_decode_begin(uint8_t *buf, size_t len, const char *begin,
                            const char *end, uint8_t *out, size_t cap,
                            size_t *written)
{
    size_t bpos = 0;
    if (!find_sub(buf, len, begin, &bpos)) return 0;
    for (size_t i = 0; i < bpos; i++)
        if (!is_ws(buf[i])) return -1;
    size_t after = bpos + (size_t)text_len(begin);
    size_t epos = 0;
    if (!find_sub(buf + after, len - after, end, &epos)) return -1;
    size_t footer_end = after + epos + (size_t)text_len(end);
    for (size_t i = footer_end; i < len; i++)
        if (!is_ws(buf[i])) return -1;
    int group[4];
    unsigned gn = 0;
    size_t o = 0;
    int padded = 0;
    for (size_t i = after; i < after + epos; i++) {
        uint8_t c = buf[i];
        if (is_ws(c)) continue;
        if (padded) return -1;
        int v = base64_value(c);
        if (v < 0) return -1;
        group[gn++] = v;
        if (gn != 4) continue;
        if (group[0] >= 64 || group[1] >= 64) return -1;
        if (group[2] >= 64) {
            if (group[3] != 64 || o + 1 > cap) return -1;
            out[o++] = (uint8_t)((group[0] << 2) | (group[1] >> 4));
            padded = 1;
        } else if (group[3] >= 64) {
            if (group[3] != 64 || o + 2 > cap) return -1;
            out[o++] = (uint8_t)((group[0] << 2) | (group[1] >> 4));
            out[o++] = (uint8_t)(((group[1] & 15) << 4) |
                                 (group[2] >> 2));
            padded = 1;
        } else {
            if (o + 3 > cap) return -1;
            out[o++] = (uint8_t)((group[0] << 2) | (group[1] >> 4));
            out[o++] = (uint8_t)(((group[1] & 15) << 4) |
                                 (group[2] >> 2));
            out[o++] = (uint8_t)(((group[2] & 3) << 6) | group[3]);
        }
        gn = 0;
    }
    if (gn != 0 || o == 0) return -1;
    *written = o;
    return 1;
}

/* Decode hex text in place. Returns 1 on success, 0 if not valid hex text. */
static int hex_decode_inplace(uint8_t *buf, size_t len, uint8_t *out,
                              size_t cap, size_t *written)
{
    size_t o = 0;
    int high = -1;
    for (size_t i = 0; i < len; i++) {
        uint8_t c = buf[i];
        if (is_ws(c)) continue;
        int v = hex_value(c);
        if (v < 0) return 0;
        if (high < 0) {
            high = v;
        } else {
            if (o >= cap) return 0;
            out[o++] = (uint8_t)((high << 4) | v);
            high = -1;
        }
    }
    if (high >= 0 || o == 0) return 0;
    *written = o;
    return 1;
}

/* ---------- DER validation and key parsing ---------- */

static int der_read_tlv(const uint8_t *p, size_t len, size_t *pos,
                        uint8_t *tag, const uint8_t **content, size_t *clen)
{
    if (!p || !pos || !tag || !content || !clen || *pos >= len) return 0;
    uint8_t t = p[*pos];
    if ((t & 0x1f) == 0x1f) return 0;
    size_t at = *pos + 1;
    if (at >= len) return 0;
    uint8_t lb = p[at++];
    size_t length = 0;
    if (lb & 0x80) {
        unsigned n = (unsigned)(lb & 0x7f);
        if (n == 0 || n > 4 || at + n > len) return 0;
        if (p[at] == 0) return 0;
        for (unsigned i = 0; i < n; i++)
            length = (length << 8) | p[at + i];
        if (length < 128) return 0;
        at += n;
    } else {
        length = lb;
    }
    if (at > len || length > len - at) return 0;
    *tag = t;
    *content = p + at;
    *clen = length;
    *pos = at + length;
    return 1;
}

static int der_validate_constructed(const uint8_t *p, size_t len,
                                    unsigned depth)
{
    if (depth > 8) return 0;
    size_t pos = 0;
    while (pos < len) {
        uint8_t tag = 0;
        const uint8_t *content = NULL;
        size_t clen = 0;
        if (!der_read_tlv(p, len, &pos, &tag, &content, &clen)) return 0;
        if ((tag & 0x20) &&
            !der_validate_constructed(content, clen, depth + 1))
            return 0;
    }
    return pos == len;
}

static int validate_certificate_der(const uint8_t *p, size_t len)
{
    if (!p || len < (size_t)JR_APPLE_AUTH407_CERT_MIN ||
        len > (size_t)JR_APPLE_AUTH407_CERT_MAX)
        return 0;
    size_t pos = 0;
    uint8_t tag = 0;
    const uint8_t *outer = NULL;
    size_t outer_len = 0;
    if (!der_read_tlv(p, len, &pos, &tag, &outer, &outer_len) ||
        tag != 0x30 || pos != len)
        return 0;
    size_t child = 0;
    unsigned count = 0;
    while (child < outer_len) {
        uint8_t ctag = 0;
        const uint8_t *content = NULL;
        size_t clen = 0;
        if (!der_read_tlv(outer, outer_len, &child, &ctag, &content,
                          &clen))
            return 0;
        if (count < 2) {
            if (ctag != 0x30 ||
                !der_validate_constructed(content, clen, 1))
                return 0;
        } else if (count == 2) {
            if (ctag != 0x03 || clen < 2 || content[0] > 7) return 0;
        } else {
            return 0;
        }
        count++;
    }
    return count == 3 && child == outer_len;
}

static const uint8_t OID_EC_PUBLIC_KEY[7] = {
    0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01
};
static const uint8_t OID_PRIME256V1[8] = {
    0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07
};
static const uint8_t OID_PKCS7_SIGNED_DATA[9] = {
    0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x02
};

static int bytes_equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

/* Extract the first X.509 certificate from a PKCS#7/CMS SignedData (.p7b)
 * ContentInfo. Only the certificate DER slice is returned; callers still
 * validate it as an X.509 certificate. */
static int p7b_extract_certificate(const uint8_t *p, size_t len,
                                   const uint8_t **cert, size_t *cert_len)
{
    if (!p || !cert || !cert_len) return 0;
    size_t pos = 0;
    uint8_t tag = 0;
    const uint8_t *ci = NULL;
    size_t ci_len = 0;
    if (!der_read_tlv(p, len, &pos, &tag, &ci, &ci_len) ||
        tag != 0x30 || pos != len)
        return 0;
    size_t cp = 0;
    const uint8_t *oid = NULL;
    size_t oid_len = 0;
    if (!der_read_tlv(ci, ci_len, &cp, &tag, &oid, &oid_len) ||
        tag != 0x06 || oid_len != sizeof OID_PKCS7_SIGNED_DATA ||
        !bytes_equal(oid, OID_PKCS7_SIGNED_DATA,
                     sizeof OID_PKCS7_SIGNED_DATA))
        return 0;
    const uint8_t *content = NULL;
    size_t content_len = 0;
    if (!der_read_tlv(ci, ci_len, &cp, &tag, &content, &content_len) ||
        tag != 0xA0 || cp != ci_len)
        return 0;
    size_t ep = 0;
    const uint8_t *sd = NULL;
    size_t sd_len = 0;
    if (!der_read_tlv(content, content_len, &ep, &tag, &sd, &sd_len) ||
        tag != 0x30 || ep != content_len)
        return 0;
    size_t sp = 0;
    const uint8_t *field = NULL;
    size_t field_len = 0;
    if (!der_read_tlv(sd, sd_len, &sp, &tag, &field, &field_len) ||
        tag != 0x02 || field_len == 0)
        return 0;
    if (!der_read_tlv(sd, sd_len, &sp, &tag, &field, &field_len) ||
        tag != 0x31)
        return 0;
    if (!der_read_tlv(sd, sd_len, &sp, &tag, &field, &field_len) ||
        tag != 0x30)
        return 0;
    if (!der_read_tlv(sd, sd_len, &sp, &tag, &field, &field_len) ||
        tag != 0xA0)
        return 0;
    size_t certs_pos = 0;
    while (certs_pos < field_len) {
        size_t start = certs_pos;
        uint8_t ctag = 0;
        const uint8_t *c = NULL;
        size_t clen = 0;
        if (!der_read_tlv(field, field_len, &certs_pos, &ctag, &c, &clen))
            return 0;
        if (ctag != 0x30) continue;
        size_t raw_len = certs_pos - start;
        if (!validate_certificate_der(field + start, raw_len)) return 0;
        *cert = field + start;
        *cert_len = raw_len;
        return 1;
    }
    return 0;
}

static int parse_sec1_key(const uint8_t *der, size_t len, uint8_t out[32])
{
    size_t pos = 0;
    uint8_t tag = 0;
    const uint8_t *seq = NULL;
    size_t seq_len = 0;
    if (!der_read_tlv(der, len, &pos, &tag, &seq, &seq_len) ||
        tag != 0x30 || pos != len)
        return 0;
    size_t p = 0;
    const uint8_t *c = NULL;
    size_t clen = 0;
    if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
        tag != 0x02 || clen != 1 || c[0] != 1)
        return 0;
    if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
        tag != 0x04 || clen != 32)
        return 0;
    for (unsigned i = 0; i < 32; i++) out[i] = c[i];
    int have_curve = 0, have_public = 0;
    while (p < seq_len) {
        if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen)) return 0;
        if (tag == 0xA0 && !have_curve && !have_public) {
            size_t q = 0;
            uint8_t oid_tag = 0;
            const uint8_t *oid = NULL;
            size_t oid_len = 0;
            if (!der_read_tlv(c, clen, &q, &oid_tag, &oid, &oid_len) ||
                oid_tag != 0x06 || q != clen)
                return 0;
            if (oid_len != sizeof OID_PRIME256V1 ||
                !bytes_equal(oid, OID_PRIME256V1, sizeof OID_PRIME256V1))
                return 0;
            have_curve = 1;
        } else if (tag == 0xA1 && !have_public) {
            size_t q = 0;
            uint8_t bit_tag = 0;
            const uint8_t *bits = NULL;
            size_t bits_len = 0;
            if (!der_read_tlv(c, clen, &q, &bit_tag, &bits, &bits_len) ||
                bit_tag != 0x03 || q != clen || bits_len < 2 ||
                bits[0] > 7)
                return 0;
            have_public = 1;
        } else {
            return 0;
        }
    }
    return 1;
}

static int parse_pkcs8_key(const uint8_t *der, size_t len, uint8_t out[32])
{
    size_t pos = 0;
    uint8_t tag = 0;
    const uint8_t *seq = NULL;
    size_t seq_len = 0;
    if (!der_read_tlv(der, len, &pos, &tag, &seq, &seq_len) ||
        tag != 0x30 || pos != len)
        return 0;
    size_t p = 0;
    const uint8_t *c = NULL;
    size_t clen = 0;
    if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
        tag != 0x02 || clen != 1 || (c[0] != 0 && c[0] != 1))
        return 0;
    if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
        tag != 0x30)
        return 0;
    size_t ap = 0;
    uint8_t oid_tag = 0;
    const uint8_t *oid = NULL;
    size_t oid_len = 0;
    if (!der_read_tlv(c, clen, &ap, &oid_tag, &oid, &oid_len) ||
        oid_tag != 0x06 || oid_len != sizeof OID_EC_PUBLIC_KEY ||
        !bytes_equal(oid, OID_EC_PUBLIC_KEY, sizeof OID_EC_PUBLIC_KEY))
        return 0;
    if (!der_read_tlv(c, clen, &ap, &oid_tag, &oid, &oid_len) ||
        oid_tag != 0x06 || oid_len != sizeof OID_PRIME256V1 ||
        !bytes_equal(oid, OID_PRIME256V1, sizeof OID_PRIME256V1) ||
        ap != clen)
        return 0;
    if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
        tag != 0x04 || clen == 0)
        return 0;
    if (!parse_sec1_key(c, clen, out)) return 0;
    if (p < seq_len) {
        if (!der_read_tlv(seq, seq_len, &p, &tag, &c, &clen) ||
            tag != 0xA0 || p != seq_len)
            return 0;
    }
    return p == seq_len;
}

/* ---------- P-256 arithmetic ---------- */

struct bn256 {
    uint32_t w[8];
};

static const struct bn256 P256_P = {{
    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000001u, 0xFFFFFFFFu
}};
static const struct bn256 P256_N = {{
    0xFC632551u, 0xF3B9CAC2u, 0xA7179E84u, 0xBCE6FAADu,
    0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u, 0xFFFFFFFFu
}};
static const struct bn256 P256_GX = {{
    0xD898C296u, 0xF4A13945u, 0x2DEB33A0u, 0x77037D81u,
    0x63A440F2u, 0xF8BCE6E5u, 0xE12C4247u, 0x6B17D1F2u
}};
static const struct bn256 P256_GY = {{
    0x37BF51F5u, 0xCBB64068u, 0x6B315ECEu, 0x2BCE3357u,
    0x7C0F9E16u, 0x8EE7EB4Au, 0xFE1A7F9Bu, 0x4FE342E2u
}};

static void bn_zero(struct bn256 *r)
{
    for (unsigned i = 0; i < 8; i++) r->w[i] = 0;
}

static void bn_one(struct bn256 *r)
{
    bn_zero(r);
    r->w[0] = 1;
}

static void bn_copy(struct bn256 *r, const struct bn256 *a)
{
    for (unsigned i = 0; i < 8; i++) r->w[i] = a->w[i];
}

static void bn_from_be(struct bn256 *r, const uint8_t b[32])
{
    for (unsigned i = 0; i < 8; i++) {
        unsigned j = i * 4u;
        r->w[7 - i] = ((uint32_t)b[j] << 24) |
                      ((uint32_t)b[j + 1] << 16) |
                      ((uint32_t)b[j + 2] << 8) |
                      (uint32_t)b[j + 3];
    }
}

static void bn_to_be(const struct bn256 *a, uint8_t b[32])
{
    for (unsigned i = 0; i < 8; i++) {
        uint32_t v = a->w[7 - i];
        unsigned j = i * 4u;
        b[j] = (uint8_t)(v >> 24);
        b[j + 1] = (uint8_t)(v >> 16);
        b[j + 2] = (uint8_t)(v >> 8);
        b[j + 3] = (uint8_t)v;
    }
}

static int bn_cmp(const struct bn256 *a, const struct bn256 *b)
{
    for (int i = 7; i >= 0; i--) {
        if (a->w[i] < b->w[i]) return -1;
        if (a->w[i] > b->w[i]) return 1;
    }
    return 0;
}

static int bn_is_zero(const struct bn256 *a)
{
    uint32_t v = 0;
    for (unsigned i = 0; i < 8; i++) v |= a->w[i];
    return v == 0;
}

static uint32_t bn_add_raw(struct bn256 *r, const struct bn256 *a,
                           const struct bn256 *b)
{
    uint32_t carry = 0;
    for (unsigned i = 0; i < 8; i++) {
        uint64_t sum = (uint64_t)a->w[i] + b->w[i] + carry;
        r->w[i] = (uint32_t)sum;
        carry = (uint32_t)(sum >> 32);
    }
    return carry;
}

static uint32_t bn_sub_raw(struct bn256 *r, const struct bn256 *a,
                           const struct bn256 *b)
{
    uint32_t borrow = 0;
    for (unsigned i = 0; i < 8; i++) {
        uint64_t sub = (uint64_t)b->w[i] + borrow;
        uint64_t ai = a->w[i];
        r->w[i] = (uint32_t)(ai - sub);
        borrow = ai < sub ? 1u : 0u;
    }
    return borrow;
}

static void bn_sub_small(struct bn256 *r, const struct bn256 *a, uint32_t v)
{
    uint64_t borrow = v;
    for (unsigned i = 0; i < 8; i++) {
        uint64_t ai = a->w[i];
        uint64_t sub = borrow;
        r->w[i] = (uint32_t)(ai - sub);
        borrow = ai < sub ? 1u : 0u;
    }
}

static void mod_add(struct bn256 *r, const struct bn256 *a,
                    const struct bn256 *b, const struct bn256 *m)
{
    struct bn256 sum;
    uint32_t carry = bn_add_raw(&sum, a, b);
    if (carry || bn_cmp(&sum, m) >= 0)
        (void)bn_sub_raw(&sum, &sum, m);
    bn_copy(r, &sum);
}

static void mod_sub(struct bn256 *r, const struct bn256 *a,
                    const struct bn256 *b, const struct bn256 *m)
{
    struct bn256 out;
    uint32_t borrow = bn_sub_raw(&out, a, b);
    if (borrow) bn_add_raw(&out, &out, m);
    bn_copy(r, &out);
}

static void mod_mul(struct bn256 *r, const struct bn256 *a,
                    const struct bn256 *b, const struct bn256 *m)
{
    struct bn256 acc;
    bn_zero(&acc);
    int top = 255;
    while (top >= 0) {
        uint32_t bit = (b->w[top >> 5] >> (top & 31)) & 1u;
        if (bit) break;
        top--;
    }
    for (int i = top; i >= 0; i--) {
        mod_add(&acc, &acc, &acc, m);
        if ((b->w[i >> 5] >> (i & 31)) & 1u)
            mod_add(&acc, &acc, a, m);
    }
    bn_copy(r, &acc);
}

static void mod_reduce(struct bn256 *r, const struct bn256 *m)
{
    while (bn_cmp(r, m) >= 0)
        (void)bn_sub_raw(r, r, m);
}

static void mod_pow(struct bn256 *r, const struct bn256 *base,
                    const struct bn256 *exp, const struct bn256 *m)
{
    struct bn256 result;
    struct bn256 b;
    bn_one(&result);
    bn_copy(&b, base);
    for (int i = 255; i >= 0; i--) {
        mod_mul(&result, &result, &result, m);
        if ((exp->w[i >> 5] >> (i & 31)) & 1u)
            mod_mul(&result, &result, &b, m);
    }
    bn_copy(r, &result);
}

static void mod_inv(struct bn256 *r, const struct bn256 *a,
                    const struct bn256 *m)
{
    struct bn256 exp;
    bn_sub_small(&exp, m, 2);
    mod_pow(r, a, &exp, m);
}

struct p256_jac {
    struct bn256 x, y, z;
};

static void jac_infinity(struct p256_jac *p)
{
    bn_zero(&p->x);
    bn_zero(&p->y);
    bn_zero(&p->z);
}

static void jac_double(struct p256_jac *r, const struct p256_jac *a)
{
    if (bn_is_zero(&a->z) || bn_is_zero(&a->y)) {
        jac_infinity(r);
        return;
    }
    struct bn256 z2, gamma, beta, t1, t2, t3, alpha;
    struct bn256 two_b, four_b, eight_b, g2, eight_g2;
    struct bn256 x3, y3, z3, yz;
    mod_mul(&z2, &a->z, &a->z, &P256_P);
    mod_mul(&gamma, &a->y, &a->y, &P256_P);
    mod_mul(&beta, &a->x, &gamma, &P256_P);
    mod_sub(&t1, &a->x, &z2, &P256_P);
    mod_add(&t2, &a->x, &z2, &P256_P);
    mod_mul(&t3, &t1, &t2, &P256_P);
    mod_add(&alpha, &t3, &t3, &P256_P);
    mod_add(&alpha, &alpha, &t3, &P256_P);
    mod_add(&two_b, &beta, &beta, &P256_P);
    mod_add(&four_b, &two_b, &two_b, &P256_P);
    mod_add(&eight_b, &four_b, &four_b, &P256_P);
    mod_mul(&x3, &alpha, &alpha, &P256_P);
    mod_sub(&x3, &x3, &eight_b, &P256_P);
    mod_add(&yz, &a->y, &a->z, &P256_P);
    mod_mul(&z3, &yz, &yz, &P256_P);
    mod_sub(&z3, &z3, &gamma, &P256_P);
    mod_sub(&z3, &z3, &z2, &P256_P);
    mod_sub(&t1, &four_b, &x3, &P256_P);
    mod_mul(&y3, &alpha, &t1, &P256_P);
    mod_mul(&g2, &gamma, &gamma, &P256_P);
    mod_add(&eight_g2, &g2, &g2, &P256_P);
    mod_add(&eight_g2, &eight_g2, &eight_g2, &P256_P);
    mod_add(&eight_g2, &eight_g2, &eight_g2, &P256_P);
    mod_sub(&y3, &y3, &eight_g2, &P256_P);
    bn_copy(&r->x, &x3);
    bn_copy(&r->y, &y3);
    bn_copy(&r->z, &z3);
}

static void jac_add_affine(struct p256_jac *r, const struct p256_jac *a,
                           const struct bn256 *qx, const struct bn256 *qy)
{
    if (bn_is_zero(&a->z)) {
        bn_copy(&r->x, qx);
        bn_copy(&r->y, qy);
        bn_one(&r->z);
        return;
    }
    struct bn256 z2, z3a, u2, s2, h, rr, hh, hhh, v, two_v;
    struct bn256 x3, y3, z3, t1, y_hhh;
    mod_mul(&z2, &a->z, &a->z, &P256_P);
    mod_mul(&u2, qx, &z2, &P256_P);
    mod_mul(&z3a, &a->z, &z2, &P256_P);
    mod_mul(&s2, qy, &z3a, &P256_P);
    mod_sub(&h, &u2, &a->x, &P256_P);
    mod_sub(&rr, &s2, &a->y, &P256_P);
    if (bn_is_zero(&h)) {
        if (bn_is_zero(&rr)) jac_double(r, a);
        else jac_infinity(r);
        return;
    }
    mod_mul(&hh, &h, &h, &P256_P);
    mod_mul(&hhh, &h, &hh, &P256_P);
    mod_mul(&v, &a->x, &hh, &P256_P);
    mod_mul(&x3, &rr, &rr, &P256_P);
    mod_sub(&x3, &x3, &hhh, &P256_P);
    mod_add(&two_v, &v, &v, &P256_P);
    mod_sub(&x3, &x3, &two_v, &P256_P);
    mod_sub(&t1, &v, &x3, &P256_P);
    mod_mul(&y3, &rr, &t1, &P256_P);
    mod_mul(&y_hhh, &a->y, &hhh, &P256_P);
    mod_sub(&y3, &y3, &y_hhh, &P256_P);
    mod_mul(&z3, &a->z, &h, &P256_P);
    bn_copy(&r->x, &x3);
    bn_copy(&r->y, &y3);
    bn_copy(&r->z, &z3);
}

static int scalar_mul_G(const struct bn256 *k, struct bn256 *out_x,
                        struct bn256 *out_y)
{
    struct p256_jac point;
    jac_infinity(&point);
    for (int i = 255; i >= 0; i--) {
        jac_double(&point, &point);
        if ((k->w[i >> 5] >> (i & 31)) & 1u)
            jac_add_affine(&point, &point, &P256_GX, &P256_GY);
    }
    if (bn_is_zero(&point.z)) return 0;
    struct bn256 zinv, zinv2, zinv3;
    mod_inv(&zinv, &point.z, &P256_P);
    mod_mul(&zinv2, &zinv, &zinv, &P256_P);
    mod_mul(&zinv3, &zinv2, &zinv, &P256_P);
    mod_mul(out_x, &point.x, &zinv2, &P256_P);
    mod_mul(out_y, &point.y, &zinv3, &P256_P);
    return 1;
}

/* ---------- SHA-256 and HMAC-SHA256 ---------- */

struct sha256_ctx {
    uint32_t h[8];
    uint8_t block[64];
    size_t used;
    uint32_t bytes;
};

static const uint32_t SHA256_K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static uint32_t rotr32(uint32_t x, unsigned n)
{
    return (x >> n) | (x << (32u - n));
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void sha256_transform(struct sha256_ctx *c, const uint8_t block[64])
{
    uint32_t w[64];
    for (unsigned i = 0; i < 16; i++) w[i] = be32(block + i * 4u);
    for (unsigned i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^
            (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^
            (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = c->h[0], b = c->h[1], cc = c->h[2], d = c->h[3];
    uint32_t e = c->h[4], f = c->h[5], g = c->h[6], h = c->h[7];
    for (unsigned i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + SHA256_K[i] + w[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = cc;
        cc = b;
        b = a;
        a = t1 + t2;
    }
    c->h[0] += a;
    c->h[1] += b;
    c->h[2] += cc;
    c->h[3] += d;
    c->h[4] += e;
    c->h[5] += f;
    c->h[6] += g;
    c->h[7] += h;
}

static void sha256_init(struct sha256_ctx *c)
{
    c->h[0] = 0x6a09e667u;
    c->h[1] = 0xbb67ae85u;
    c->h[2] = 0x3c6ef372u;
    c->h[3] = 0xa54ff53au;
    c->h[4] = 0x510e527fu;
    c->h[5] = 0x9b05688cu;
    c->h[6] = 0x1f83d9abu;
    c->h[7] = 0x5be0cd19u;
    c->used = 0;
    c->bytes = 0;
}

static void sha256_update(struct sha256_ctx *c, const uint8_t *data,
                          size_t len)
{
    c->bytes += (uint32_t)len;
    while (len) {
        size_t need = 64u - c->used;
        if (need > len) need = len;
        for (size_t i = 0; i < need; i++)
            c->block[c->used + i] = data[i];
        c->used += need;
        data += need;
        len -= need;
        if (c->used == 64u) {
            sha256_transform(c, c->block);
            c->used = 0;
        }
    }
}

static void sha256_final(struct sha256_ctx *c, uint8_t out[32])
{
    uint32_t bits = c->bytes * 8u;
    size_t i = c->used;
    c->block[i++] = 0x80;
    if (i > 56u) {
        while (i < 64u) c->block[i++] = 0;
        sha256_transform(c, c->block);
        i = 0;
    }
    while (i < 56u) c->block[i++] = 0;
    c->block[56] = 0;
    c->block[57] = 0;
    c->block[58] = 0;
    c->block[59] = 0;
    c->block[60] = (uint8_t)(bits >> 24);
    c->block[61] = (uint8_t)(bits >> 16);
    c->block[62] = (uint8_t)(bits >> 8);
    c->block[63] = (uint8_t)bits;
    sha256_transform(c, c->block);
    for (unsigned n = 0; n < 8; n++) {
        uint32_t v = c->h[n];
        out[n * 4u] = (uint8_t)(v >> 24);
        out[n * 4u + 1u] = (uint8_t)(v >> 16);
        out[n * 4u + 2u] = (uint8_t)(v >> 8);
        out[n * 4u + 3u] = (uint8_t)v;
    }
}

static void hmac_sha256(const uint8_t *key, size_t keylen,
                        const uint8_t *a, size_t alen,
                        const uint8_t *b, size_t blen, uint8_t out[32])
{
    uint8_t kblock[64];
    for (unsigned i = 0; i < 64; i++) kblock[i] = 0;
    if (keylen > 64u) {
        struct sha256_ctx kc;
        sha256_init(&kc);
        sha256_update(&kc, key, keylen);
        sha256_final(&kc, kblock);
    } else {
        for (size_t i = 0; i < keylen; i++) kblock[i] = key[i];
    }
    uint8_t ipad[64], opad[64];
    for (unsigned i = 0; i < 64; i++) {
        ipad[i] = (uint8_t)(kblock[i] ^ 0x36u);
        opad[i] = (uint8_t)(kblock[i] ^ 0x5cu);
    }
    uint8_t inner[32];
    struct sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, ipad, 64);
    if (alen) sha256_update(&ctx, a, alen);
    if (blen) sha256_update(&ctx, b, blen);
    sha256_final(&ctx, inner);
    sha256_init(&ctx);
    sha256_update(&ctx, opad, 64);
    sha256_update(&ctx, inner, 32);
    sha256_final(&ctx, out);
}

/* ---------- RFC 6979 ECDSA P-256 ---------- */

static int p256_ecdsa_sign(const uint8_t private_key[32],
                           const uint8_t digest[32], uint8_t signature[64])
{
    struct bn256 d;
    bn_from_be(&d, private_key);
    if (bn_is_zero(&d) || bn_cmp(&d, &P256_N) >= 0) return 0;
    struct bn256 z;
    bn_from_be(&z, digest);
    mod_reduce(&z, &P256_N);
    uint8_t h1[32], x[32], V[32], K[32], buf[97], T[32], tmp[32];
    bn_to_be(&z, h1);
    bn_to_be(&d, x);
    for (unsigned i = 0; i < 32; i++) {
        V[i] = 1;
        K[i] = 0;
    }
    for (unsigned i = 0; i < 32; i++) buf[i] = V[i];
    buf[32] = 0;
    for (unsigned i = 0; i < 32; i++) buf[33 + i] = x[i];
    for (unsigned i = 0; i < 32; i++) buf[65 + i] = h1[i];
    hmac_sha256(K, 32, buf, sizeof buf, NULL, 0, tmp);
    for (unsigned i = 0; i < 32; i++) K[i] = tmp[i];
    hmac_sha256(K, 32, V, 32, NULL, 0, tmp);
    for (unsigned i = 0; i < 32; i++) V[i] = tmp[i];
    for (unsigned i = 0; i < 32; i++) buf[i] = V[i];
    buf[32] = 1;
    for (unsigned i = 0; i < 32; i++) buf[33 + i] = x[i];
    for (unsigned i = 0; i < 32; i++) buf[65 + i] = h1[i];
    hmac_sha256(K, 32, buf, sizeof buf, NULL, 0, tmp);
    for (unsigned i = 0; i < 32; i++) K[i] = tmp[i];
    hmac_sha256(K, 32, V, 32, NULL, 0, tmp);
    for (unsigned i = 0; i < 32; i++) V[i] = tmp[i];

    for (unsigned attempt = 0; attempt < 64u; attempt++) {
        hmac_sha256(K, 32, V, 32, NULL, 0, T);
        for (unsigned i = 0; i < 32; i++) V[i] = T[i];
        struct bn256 k;
        bn_from_be(&k, T);
        if (bn_is_zero(&k) || bn_cmp(&k, &P256_N) >= 0) {
            for (unsigned i = 0; i < 32; i++) buf[i] = V[i];
            buf[32] = 0;
            hmac_sha256(K, 32, buf, 33, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) K[i] = tmp[i];
            hmac_sha256(K, 32, V, 32, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) V[i] = tmp[i];
            continue;
        }
        struct bn256 rx, ry, r;
        if (!scalar_mul_G(&k, &rx, &ry)) continue;
        (void)ry;
        bn_copy(&r, &rx);
        mod_reduce(&r, &P256_N);
        if (bn_is_zero(&r)) {
            for (unsigned i = 0; i < 32; i++) buf[i] = V[i];
            buf[32] = 0;
            hmac_sha256(K, 32, buf, 33, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) K[i] = tmp[i];
            hmac_sha256(K, 32, V, 32, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) V[i] = tmp[i];
            continue;
        }
        struct bn256 kinv, rd, sum, s;
        mod_inv(&kinv, &k, &P256_N);
        mod_mul(&rd, &r, &d, &P256_N);
        mod_add(&sum, &z, &rd, &P256_N);
        mod_mul(&s, &kinv, &sum, &P256_N);
        if (bn_is_zero(&s)) {
            for (unsigned i = 0; i < 32; i++) buf[i] = V[i];
            buf[32] = 0;
            hmac_sha256(K, 32, buf, 33, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) K[i] = tmp[i];
            hmac_sha256(K, 32, V, 32, NULL, 0, tmp);
            for (unsigned i = 0; i < 32; i++) V[i] = tmp[i];
            continue;
        }
        bn_to_be(&r, signature);
        bn_to_be(&s, signature + 32);
        return 1;
    }
    return 0;
}

/* ---------- file loading and callbacks ---------- */

static int read_asset(const struct jr_apple_auth407_ops *ops,
                      const char *path, uint8_t *buffer, size_t cap,
                      size_t *length, int err_missing, int err_read,
                      int err_size)
{
    if (!ops || !ops->read_file || !path || !buffer || !length)
        return JR_APPLE_AUTH407_ERR_INPUT;
    *length = 0;
    int rc = ops->read_file(ops->ctx, path, buffer, cap, length);
    if (rc == 0) return err_missing;
    if (rc == -2) return err_size;
    if (rc != 1) return err_read;
    if (*length == 0 || *length > cap) return err_size;
    return JR_APPLE_AUTH407_OK;
}

static int load_certificate(struct jr_apple_auth407 *a,
                            const struct jr_apple_auth407_ops *ops,
                            const char *path)
{
    size_t len = 0;
    int rc = read_asset(ops, path, a->certificate, sizeof a->certificate,
                        &len, JR_APPLE_AUTH407_ERR_CERT_MISSING,
                        JR_APPLE_AUTH407_ERR_CERT_READ,
                        JR_APPLE_AUTH407_ERR_CERT_SIZE);
    if (rc != JR_APPLE_AUTH407_OK) return rc;
    if (len < (size_t)JR_APPLE_AUTH407_CERT_MIN)
        return JR_APPLE_AUTH407_ERR_CERT_SIZE;
    size_t used = len;
    size_t decoded = 0;
    int pem = pem_decode_begin(a->certificate, len,
                               "-----BEGIN CERTIFICATE-----",
                               "-----END CERTIFICATE-----",
                               a->certificate, sizeof a->certificate,
                               &decoded);
    if (pem == 1) {
        used = decoded;
    } else if (pem < 0) {
        return JR_APPLE_AUTH407_ERR_CERT_FORMAT;
    } else if (a->certificate[0] == 0x30) {
        if (!validate_certificate_der(a->certificate, len)) {
            const uint8_t *cert = NULL;
            size_t cert_len = 0;
            if (!p7b_extract_certificate(a->certificate, len, &cert,
                                         &cert_len))
                return JR_APPLE_AUTH407_ERR_CERT_FORMAT;
            for (size_t i = 0; i < cert_len; i++)
                a->certificate[i] = cert[i];
            used = cert_len;
        }
    } else if (!validate_certificate_der(a->certificate, len)) {
        if (!hex_decode_inplace(a->certificate, len, a->certificate,
                                sizeof a->certificate, &decoded))
            return JR_APPLE_AUTH407_ERR_CERT_FORMAT;
        used = decoded;
    }
    if (used < (size_t)JR_APPLE_AUTH407_CERT_MIN ||
        used > (size_t)JR_APPLE_AUTH407_CERT_MAX)
        return JR_APPLE_AUTH407_ERR_CERT_SIZE;
    if (!validate_certificate_der(a->certificate, used))
        return JR_APPLE_AUTH407_ERR_CERT_FORMAT;
    a->certificate_length = used;
    return JR_APPLE_AUTH407_OK;
}

static int validate_key_range(const uint8_t key[32])
{
    struct bn256 d;
    bn_from_be(&d, key);
    if (bn_is_zero(&d) || bn_cmp(&d, &P256_N) >= 0)
        return JR_APPLE_AUTH407_ERR_KEY_RANGE;
    return JR_APPLE_AUTH407_OK;
}

static int load_private_key(struct jr_apple_auth407 *a,
                            const struct jr_apple_auth407_ops *ops,
                            const char *path)
{
    uint8_t raw[JR_APPLE_AUTH407_KEY_FILE_MAX];
    size_t len = 0;
    int rc = read_asset(ops, path, raw, sizeof raw, &len,
                        JR_APPLE_AUTH407_ERR_KEY_MISSING,
                        JR_APPLE_AUTH407_ERR_KEY_READ,
                        JR_APPLE_AUTH407_ERR_KEY_SIZE);
    if (rc != JR_APPLE_AUTH407_OK) return rc;
    if (len == 32u) {
        for (unsigned i = 0; i < 32; i++) a->private_key[i] = raw[i];
        return validate_key_range(a->private_key);
    }
    size_t decoded = 0;
    int pem = pem_decode_begin(raw, len, "-----BEGIN EC PRIVATE KEY-----",
                               "-----END EC PRIVATE KEY-----", raw,
                               sizeof raw, &decoded);
    if (pem == 1) {
        if (!parse_sec1_key(raw, decoded, a->private_key))
            return JR_APPLE_AUTH407_ERR_KEY_FORMAT;
        return validate_key_range(a->private_key);
    }
    if (pem < 0) return JR_APPLE_AUTH407_ERR_KEY_FORMAT;
    pem = pem_decode_begin(raw, len, "-----BEGIN PRIVATE KEY-----",
                           "-----END PRIVATE KEY-----", raw, sizeof raw,
                           &decoded);
    if (pem == 1) {
        if (!parse_pkcs8_key(raw, decoded, a->private_key))
            return JR_APPLE_AUTH407_ERR_KEY_FORMAT;
        return validate_key_range(a->private_key);
    }
    if (pem < 0) return JR_APPLE_AUTH407_ERR_KEY_FORMAT;
    if (raw[0] == 0x30 && !is_printable_text(raw, len)) {
        if (parse_pkcs8_key(raw, len, a->private_key))
            return validate_key_range(a->private_key);
        if (parse_sec1_key(raw, len, a->private_key))
            return validate_key_range(a->private_key);
        return JR_APPLE_AUTH407_ERR_KEY_FORMAT;
    }
    if (!hex_decode_inplace(raw, len, raw, sizeof raw, &decoded))
        return is_printable_text(raw, len) ? JR_APPLE_AUTH407_ERR_KEY_FORMAT :
            JR_APPLE_AUTH407_ERR_KEY_SIZE;
    if (decoded != 32u) return JR_APPLE_AUTH407_ERR_KEY_SIZE;
    for (unsigned i = 0; i < 32; i++) a->private_key[i] = raw[i];
    return validate_key_range(a->private_key);
}

static int apple_sign_callback(void *ctx, const uint8_t digest[32],
                               uint8_t signature[64])
{
    struct jr_apple_auth407 *a = ctx;
    if (!a || !a->active || !digest || !signature) return 0;
    if (!p256_ecdsa_sign(a->private_key, digest, signature)) return 0;
    a->sign_calls++;
    return 1;
}

int jr_apple_auth407_init(struct jr_apple_auth407 *a,
                          const struct jr_apple_auth407_config *cfg)
{
    if (!a || !cfg || !cfg->ops || !cfg->ops->read_file)
        return JR_APPLE_AUTH407_ERR_INPUT;
    if (cfg->certificate_path && !cfg->certificate_path[0])
        return JR_APPLE_AUTH407_ERR_INPUT;
    if (cfg->key_path && !cfg->key_path[0])
        return JR_APPLE_AUTH407_ERR_INPUT;
    const char *cert_path = cfg->certificate_path ? cfg->certificate_path :
        JR_APPLE_AUTH407_DEFAULT_CERTIFICATE_PATH;
    const char *key_path = cfg->key_path ? cfg->key_path :
        JR_APPLE_AUTH407_DEFAULT_KEY_PATH;
    clear_bytes(a, sizeof *a);
    int rc = load_certificate(a, cfg->ops, cert_path);
    if (rc == JR_APPLE_AUTH407_OK)
        rc = load_private_key(a, cfg->ops, key_path);
    if (rc == JR_APPLE_AUTH407_OK &&
        jr_identity407_init(&a->identity, a->certificate,
                            a->certificate_length, apple_sign_callback,
                            a) != 0)
        rc = JR_APPLE_AUTH407_ERR_INPUT;
    if (rc != JR_APPLE_AUTH407_OK) {
        clear_bytes(a, sizeof *a);
        return rc;
    }
    a->active = 1;
    return JR_APPLE_AUTH407_OK;
}

const struct rhb_identity *jr_apple_auth407_identity(
    const struct jr_apple_auth407 *a)
{
    if (!a || !a->active) return NULL;
    return jr_identity407_identity(&a->identity);
}
