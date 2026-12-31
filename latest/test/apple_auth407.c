#include "../usb/apple_auth407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char SAMPLE_CERT_HEX[] =
    "3022300e020102020101300606042a8648ce"
    "300a06082a8648ce3d040302030400aabbcc";
static const char SAMPLE_KEY_HEX[] =
    "C9AFA9D845BA75166B5C215767B1D6934E50C3DB36E89B127B8A622B120F6721";
static const char SAMPLE_DIGEST_HEX[] =
    "AF2BDBE1AA9B6EC1E2ADE1D694F41FC71A831D0268E9891562113D8A62ADD1BF";
static const char SAMPLE_R_HEX[] =
    "EFD48B2AACB6A8FD1140DD9CD45E81D69D2C877B56AAF991C34D0EA84EAF3716";
static const char SAMPLE_S_HEX[] =
    "F7CB1C942D657C41D436C7A1B6E29F65F3E900DBB9AFF4064DC4AB2F843ACDA8";

static uint8_t sample_cert[64];
static size_t sample_cert_len;
static uint8_t sample_key[32];
static uint8_t sample_digest[32];
static uint8_t sample_signature[64];

static void parse_hex(const char *hex, uint8_t *out, size_t bytes)
{
    for (size_t i = 0; i < bytes; i++) {
        unsigned v = 0;
        for (unsigned j = 0; j < 2; j++) {
            unsigned char c = (unsigned char)hex[i * 2 + j];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else assert(0);
        }
        out[i] = (uint8_t)v;
    }
}

static char *base64_encode(const uint8_t *data, size_t len)
{
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    static char out[8192];
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        size_t left = len - i;
        uint32_t v = (uint32_t)data[i] << 16;
        if (left > 1) v |= (uint32_t)data[i + 1] << 8;
        if (left > 2) v |= data[i + 2];
        out[o++] = alphabet[(v >> 18) & 63];
        out[o++] = alphabet[(v >> 12) & 63];
        out[o++] = left > 1 ? alphabet[(v >> 6) & 63] : '=';
        out[o++] = left > 2 ? alphabet[v & 63] : '=';
    }
    out[o] = 0;
    return out;
}

static size_t make_pem(char *out, size_t cap, const char *label,
                       const uint8_t *data, size_t len)
{
    char *b64 = base64_encode(data, len);
    int n = snprintf(out, cap, "-----BEGIN %s-----\n%s\n-----END %s-----\n",
                     label, b64, label);
    assert(n > 0 && (size_t)n < cap);
    return (size_t)n;
}

static size_t put_tlv(uint8_t *out, uint8_t tag, const uint8_t *data,
                      size_t len)
{
    size_t pos = 0;
    out[pos++] = tag;
    if (len < 128) {
        out[pos++] = (uint8_t)len;
    } else {
        out[pos++] = 0x81;
        out[pos++] = (uint8_t)len;
    }
    for (size_t i = 0; i < len; i++) out[pos++] = data[i];
    return pos;
}

static size_t build_sec1_key(uint8_t *out, const uint8_t key[32],
                             int bad_curve)
{
    static const uint8_t oid_ok[8] = {
        0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07
    };
    static const uint8_t oid_bad[8] = {
        0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x08
    };
    uint8_t content[128];
    size_t c = 0;
    static const uint8_t version[3] = {0x02, 0x01, 0x01};
    for (size_t i = 0; i < sizeof version; i++) content[c++] = version[i];
    content[c++] = 0x04;
    content[c++] = 32;
    for (size_t i = 0; i < 32; i++) content[c++] = key[i];
    uint8_t oid_tlv[16];
    size_t oid_len = put_tlv(oid_tlv, 0x06, bad_curve ? oid_bad : oid_ok, 8);
    uint8_t params[32];
    size_t params_len = put_tlv(params, 0xA0, oid_tlv, oid_len);
    for (size_t i = 0; i < params_len; i++) content[c++] = params[i];
    return put_tlv(out, 0x30, content, c);
}

static size_t build_pkcs8_key(uint8_t *out, const uint8_t key[32],
                              int bad_oid)
{
    static const uint8_t oid_ec[7] = {
        0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01
    };
    static const uint8_t oid_curve[8] = {
        0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07
    };
    uint8_t sec1[128];
    size_t sec1_len = build_sec1_key(sec1, key, 0);
    uint8_t alg_content[64];
    size_t ac = 0;
    uint8_t ec_oid[8];
    for (size_t i = 0; i < 7; i++) ec_oid[i] = oid_ec[i];
    if (bad_oid) ec_oid[6] = 0x09;
    ac += put_tlv(alg_content + ac, 0x06, ec_oid, 7);
    ac += put_tlv(alg_content + ac, 0x06, oid_curve, 8);
    uint8_t alg[80];
    size_t alg_len = put_tlv(alg, 0x30, alg_content, ac);
    uint8_t content[256];
    size_t c = 0;
    static const uint8_t version[3] = {0x02, 0x01, 0x00};
    for (size_t i = 0; i < sizeof version; i++) content[c++] = version[i];
    for (size_t i = 0; i < alg_len; i++) content[c++] = alg[i];
    uint8_t octet[160];
    size_t oct_len = put_tlv(octet, 0x04, sec1, sec1_len);
    for (size_t i = 0; i < oct_len; i++) content[c++] = octet[i];
    return put_tlv(out, 0x30, content, c);
}

static size_t build_p7b_cert(uint8_t *out, const uint8_t *cert,
                             size_t cert_len, int bad_oid)
{
    static const uint8_t oid_data[9] = {
        0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x01
    };
    static const uint8_t oid_signed[9] = {
        0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x02
    };
    uint8_t certs_tlv[768];
    size_t certs_len = put_tlv(certs_tlv, 0xA0, cert, cert_len);
    uint8_t encap_content[32];
    size_t ec = put_tlv(encap_content, 0x06, oid_data, 9);
    uint8_t encap[64];
    size_t encap_len = put_tlv(encap, 0x30, encap_content, ec);
    uint8_t sd_content[1024];
    size_t sc = 0;
    static const uint8_t version[3] = {0x02, 0x01, 0x01};
    for (size_t i = 0; i < sizeof version; i++) sd_content[sc++] = version[i];
    sc += put_tlv(sd_content + sc, 0x31, NULL, 0);
    for (size_t i = 0; i < encap_len; i++) sd_content[sc++] = encap[i];
    for (size_t i = 0; i < certs_len; i++) sd_content[sc++] = certs_tlv[i];
    uint8_t sd[1200];
    size_t sd_len = put_tlv(sd, 0x30, sd_content, sc);
    uint8_t explicit_content[1200];
    size_t ex_len = put_tlv(explicit_content, 0xA0, sd, sd_len);
    uint8_t ci_content[1300];
    size_t cc = put_tlv(ci_content, 0x06, bad_oid ? oid_data : oid_signed, 9);
    for (size_t i = 0; i < ex_len; i++) ci_content[cc++] = explicit_content[i];
    return put_tlv(out, 0x30, ci_content, cc);
}

struct memory_files {
    const uint8_t *cert;
    size_t cert_len;
    const uint8_t *key;
    size_t key_len;
    const char *cert_path;
    const char *key_path;
    int cert_missing, key_missing;
    int cert_io, key_io;
    int cert_large, key_large;
    unsigned calls;
    char seen[4][256];
    unsigned seen_count;
};

static void remember(struct memory_files *m, const char *path)
{
    if (m->seen_count < 4) {
        size_t i = 0;
        while (path[i] && i + 1 < sizeof m->seen[0]) {
            m->seen[m->seen_count][i] = path[i];
            i++;
        }
        m->seen[m->seen_count][i] = 0;
    }
    m->seen_count++;
}

static int memory_read(void *ctx, const char *path, uint8_t *buffer,
                       size_t cap, size_t *length)
{
    struct memory_files *m = ctx;
    m->calls++;
    remember(m, path);
    if (strcmp(path, m->cert_path) == 0) {
        if (m->cert_missing) return 0;
        if (m->cert_large) return -2;
        if (m->cert_io) return -1;
        if (!m->cert || m->cert_len > cap) return -2;
        for (size_t i = 0; i < m->cert_len; i++) buffer[i] = m->cert[i];
        *length = m->cert_len;
        return 1;
    }
    if (strcmp(path, m->key_path) == 0) {
        if (m->key_missing) return 0;
        if (m->key_large) return -2;
        if (m->key_io) return -1;
        if (!m->key || m->key_len > cap) return -2;
        for (size_t i = 0; i < m->key_len; i++) buffer[i] = m->key[i];
        *length = m->key_len;
        return 1;
    }
    return 0;
}

static int host_file_read(void *ctx, const char *path, uint8_t *buffer,
                          size_t cap, size_t *length)
{
    (void)ctx;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return -1;
    }
    long size = ftell(f);
    if (size < 0) {
        fclose(f);
        return -1;
    }
    if ((size_t)size > cap) {
        fclose(f);
        return -2;
    }
    if (fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return -1;
    }
    size_t got = 0;
    if (size > 0) got = fread(buffer, 1, (size_t)size, f);
    int bad = ferror(f);
    fclose(f);
    if (bad || got != (size_t)size) return -1;
    *length = got;
    return 1;
}

static void init_memory(struct memory_files *m, uint8_t *cert_store,
                        size_t cert_cap, uint8_t *key_store)
{
    memset(m, 0, sizeof *m);
    m->cert_path = "memory/cert.der";
    m->key_path = "memory/key.bin";
    memcpy(cert_store, sample_cert, sample_cert_len);
    memcpy(key_store, sample_key, 32);
    m->cert = cert_store;
    m->cert_len = sample_cert_len;
    m->key = key_store;
    m->key_len = 32;
    (void)cert_cap;
}

static void assert_known_signature(const struct rhb_identity *id)
{
    uint8_t sig[64];
    memset(sig, 0xaa, sizeof sig);
    assert(id->sign_digest(id->ctx, sample_digest, sig) == 1);
    assert(memcmp(sig, sample_signature, 64) == 0);
}

static void test_actual_sample_files(void)
{
    struct jr_apple_auth407 auth;
    struct jr_apple_auth407_ops ops = {NULL, host_file_read};
    struct jr_apple_auth407_config cfg = {
        &ops, "test/identity/apple-cert.hex",
        "test/identity/apple-key.hex"
    };
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    const struct rhb_identity *id = jr_apple_auth407_identity(&auth);
    assert(id && id->ctx && id->protocol_major && id->certificate &&
           id->sign_digest);
    assert(id->protocol_major(id->ctx) == 3);
    uint8_t out[128];
    assert(id->certificate(id->ctx, out, sample_cert_len - 1) == 0);
    assert(id->certificate(id->ctx, NULL, sizeof out) == 0);
    size_t n = id->certificate(id->ctx, out, sizeof out);
    assert(n == sample_cert_len && memcmp(out, sample_cert, n) == 0);
    assert_known_signature(id);
    assert(auth.sign_calls == 1);

    /* Default path contract with an in-memory volume. */
    struct memory_files mem;
    uint8_t cert_store[512], key_store[512];
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert_path = JR_APPLE_AUTH407_DEFAULT_CERTIFICATE_PATH;
    mem.key_path = JR_APPLE_AUTH407_DEFAULT_KEY_PATH;
    ops.ctx = &mem;
    ops.read_file = memory_read;
    memset(&auth, 0, sizeof auth);
    cfg.ops = &ops;
    cfg.certificate_path = NULL;
    cfg.key_path = NULL;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert(mem.seen_count == 2);
    assert(strcmp(mem.seen[0], JR_APPLE_AUTH407_DEFAULT_CERTIFICATE_PATH) == 0);
    assert(strcmp(mem.seen[1], JR_APPLE_AUTH407_DEFAULT_KEY_PATH) == 0);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* Configured project/USB paths are passed through unchanged. */
    memset(&mem, 0, sizeof mem);
    mem.cert_path = "project/config/apple-cert.der";
    mem.key_path = "/usb/jarmin/apple-key.bin";
    mem.cert = sample_cert;
    mem.cert_len = sample_cert_len;
    mem.key = sample_key;
    mem.key_len = 32;
    cfg.certificate_path = mem.cert_path;
    cfg.key_path = mem.key_path;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert(mem.seen_count == 2 &&
           strcmp(mem.seen[0], mem.cert_path) == 0 &&
           strcmp(mem.seen[1], mem.key_path) == 0);
}

static void test_pem_and_binary_formats(void)
{
    uint8_t pem[2048];
    size_t pem_len = make_pem((char *)pem, sizeof pem, "CERTIFICATE",
                              sample_cert, sample_cert_len);
    struct memory_files mem;
    memset(&mem, 0, sizeof mem);
    mem.cert_path = "pem/cert.pem";
    mem.key_path = "pem/key.pem";
    mem.cert = pem;
    mem.cert_len = pem_len;
    mem.key = sample_key;
    mem.key_len = 32;
    struct jr_apple_auth407_ops ops = {&mem, memory_read};
    struct jr_apple_auth407_config cfg = {&ops, "pem/cert.pem",
                                          "pem/key.pem"};
    struct jr_apple_auth407 auth;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    uint8_t out[128];
    size_t n = jr_apple_auth407_identity(&auth)->certificate(
        jr_apple_auth407_identity(&auth)->ctx, out, sizeof out);
    assert(n == sample_cert_len && memcmp(out, sample_cert, n) == 0);

    /* SEC1 PEM key. */
    uint8_t sec1[256];
    size_t sec1_len = build_sec1_key(sec1, sample_key, 0);
    uint8_t key_pem[1024];
    size_t key_pem_len = make_pem((char *)key_pem, sizeof key_pem,
                                  "EC PRIVATE KEY", sec1, sec1_len);
    mem.key = key_pem;
    mem.key_len = key_pem_len;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* PKCS#8 PEM key. */
    uint8_t pkcs8[512];
    size_t pkcs8_len = build_pkcs8_key(pkcs8, sample_key, 0);
    key_pem_len = make_pem((char *)key_pem, sizeof key_pem, "PRIVATE KEY",
                           pkcs8, pkcs8_len);
    mem.key = key_pem;
    mem.key_len = key_pem_len;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* Raw binary DER PKCS#8 (Apple identity.pk8, 67 bytes) and SEC1 keys. */
    mem.key = pkcs8;
    mem.key_len = pkcs8_len;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));
    static const uint8_t compact_prefix[35] = {
        0x30, 0x41, 0x02, 0x01, 0x00, 0x30, 0x13, 0x06, 0x07,
        0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01,
        0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07,
        0x04, 0x27, 0x30, 0x25, 0x02, 0x01, 0x01, 0x04, 0x20
    };
    uint8_t compact_key[67];
    memcpy(compact_key, compact_prefix, sizeof compact_prefix);
    memcpy(compact_key + sizeof compact_prefix, sample_key, 32);
    mem.key = compact_key;
    mem.key_len = sizeof compact_key;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));
    mem.key = sec1;
    mem.key_len = sec1_len;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* PKCS#7/CMS .p7b certificate wrapper extracts its X.509 certificate. */
    uint8_t p7b[1024];
    size_t p7b_len = build_p7b_cert(p7b, sample_cert, sample_cert_len, 0);
    mem.cert = p7b;
    mem.cert_len = p7b_len;
    mem.key = pkcs8;
    mem.key_len = pkcs8_len;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    n = jr_apple_auth407_identity(&auth)->certificate(
        jr_apple_auth407_identity(&auth)->ctx, out, sizeof out);
    assert(n == sample_cert_len && memcmp(out, sample_cert, n) == 0);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* Raw DER certificate and raw 32-byte key. */
    mem.cert = sample_cert;
    mem.cert_len = sample_cert_len;
    mem.key = sample_key;
    mem.key_len = 32;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    assert_known_signature(jr_apple_auth407_identity(&auth));

    /* Changing only the key file changes the produced signature. */
    uint8_t other_key[32];
    memcpy(other_key, sample_key, 32);
    other_key[31] ^= 1;
    mem.key = other_key;
    mem.key_len = 32;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    uint8_t sig[64];
    const struct rhb_identity *id = jr_apple_auth407_identity(&auth);
    assert(id->sign_digest(id->ctx, sample_digest, sig) == 1);
    assert(memcmp(sig, sample_signature, 64) != 0);
}

static void test_missing_and_corrupt(void)
{
    struct jr_apple_auth407 auth;
    struct jr_apple_auth407_ops ops;
    struct jr_apple_auth407_config cfg;
    struct memory_files mem;
    uint8_t cert_store[512], key_store[512];
    memset(&auth, 0, sizeof auth);
    ops.ctx = NULL;
    ops.read_file = NULL;
    cfg.ops = NULL;
    cfg.certificate_path = NULL;
    cfg.key_path = NULL;
    assert(jr_apple_auth407_init(NULL, &cfg) == JR_APPLE_AUTH407_ERR_INPUT);
    assert(jr_apple_auth407_init(&auth, NULL) == JR_APPLE_AUTH407_ERR_INPUT);
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_ERR_INPUT);
    cfg.ops = &ops;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_ERR_INPUT);
    ops.read_file = memory_read;
    cfg.certificate_path = "";
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_ERR_INPUT);
    cfg.certificate_path = "x";
    cfg.key_path = "";
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_ERR_INPUT);

    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    ops.ctx = &mem;
    cfg.ops = &ops;
    cfg.certificate_path = mem.cert_path;
    cfg.key_path = mem.key_path;
    assert(jr_apple_auth407_identity(&auth) == NULL);

    mem.cert_missing = 1;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_MISSING);
    assert(jr_apple_auth407_identity(&auth) == NULL && !auth.active);
    assert(mem.seen_count == 1);

    memset(&mem, 0, sizeof mem);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key_missing = 1;
    ops.ctx = &mem;
    cfg.certificate_path = mem.cert_path;
    cfg.key_path = mem.key_path;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_MISSING);
    assert(jr_apple_auth407_identity(&auth) == NULL);

    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert_io = 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_READ);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key_io = 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_READ);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert_large = 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_SIZE);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key_large = 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_SIZE);

    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert_len = 0;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_SIZE);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert_len = 12;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_SIZE);

    /* Corrupt DER certificate forms. */
    uint8_t bad_cert[128];
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memcpy(cert_store, sample_cert, sample_cert_len);
    cert_store[0] = 0x31;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memcpy(cert_store, sample_cert, sample_cert_len);
    memcpy(bad_cert, cert_store, sample_cert_len - 1);
    mem.cert = bad_cert;
    mem.cert_len = sample_cert_len - 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memcpy(cert_store, sample_cert, sample_cert_len);
    cert_store[sample_cert_len] = 0;
    mem.cert_len = sample_cert_len + 1;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memset(cert_store, 'A', 80);
    mem.cert_len = 80;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);

    /* Corrupt PEM. */
    uint8_t bad_pem[512];
    const char *bad = "-----BEGIN CERTIFICATE-----\n!!!!\n"
                      "-----END CERTIFICATE-----\n";
    size_t bad_len = strlen(bad);
    memcpy(bad_pem, bad, bad_len);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.cert = bad_pem;
    mem.cert_len = bad_len;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    const char *bad_end = "-----BEGIN CERTIFICATE-----\nAAAA\n";
    memcpy(bad_pem, bad_end, strlen(bad_end));
    mem.cert_len = strlen(bad_end);
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);

    /* Key size, format and range errors. */
    uint8_t bad_key[256];
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key = bad_key;
    memset(bad_key, 0xAA, 31);
    mem.key_len = 31;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_SIZE);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memset(bad_key, 0xAA, 33);
    mem.key = bad_key;
    mem.key_len = 33;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_SIZE);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    memset(bad_key, 'z', 64);
    mem.key = bad_key;
    mem.key_len = 64;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    const char *short_hex = "C9AF";
    memcpy(bad_key, short_hex, 4);
    mem.key = bad_key;
    mem.key_len = 4;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_SIZE);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    uint8_t zero_key[32];
    memset(zero_key, 0, sizeof zero_key);
    mem.key = zero_key;
    mem.key_len = 32;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_RANGE);
    uint8_t order_key[32];
    memset(order_key, 0xFF, sizeof order_key);
    mem.key = order_key;
    mem.key_len = 32;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_RANGE);

    uint8_t sec1[256], pkcs8[512];
    size_t sec1_len = build_sec1_key(sec1, sample_key, 1);
    uint8_t key_pem[1024];
    size_t key_pem_len = make_pem((char *)key_pem, sizeof key_pem,
                                  "EC PRIVATE KEY", sec1, sec1_len);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key = key_pem;
    mem.key_len = key_pem_len;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_FORMAT);
    size_t pkcs8_len = build_pkcs8_key(pkcs8, sample_key, 1);
    key_pem_len = make_pem((char *)key_pem, sizeof key_pem, "PRIVATE KEY",
                           pkcs8, pkcs8_len);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key = key_pem;
    mem.key_len = key_pem_len;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    const char *bad_key_pem = "-----BEGIN EC PRIVATE KEY-----\nAA==\n"
                              "-----END EC PRIVATE KEY-----\n";
    memcpy(key_pem, bad_key_pem, strlen(bad_key_pem));
    mem.key = key_pem;
    mem.key_len = strlen(bad_key_pem);
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_FORMAT);

    /* Corrupt binary DER keys and P7B wrappers are rejected cleanly. */
    uint8_t bad_der[512];
    memset(bad_der, 0x11, sizeof bad_der);
    bad_der[0] = 0x30;
    bad_der[1] = 0x40;
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    mem.key = bad_der;
    mem.key_len = 66;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_KEY_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    size_t bad_p7b_len = build_p7b_cert(bad_der, sample_cert, sample_cert_len,
                                        1);
    mem.cert = bad_der;
    mem.cert_len = bad_p7b_len;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    bad_p7b_len = build_p7b_cert(bad_der, sample_cert, sample_cert_len, 0);
    mem.cert = bad_der;
    mem.cert_len = bad_p7b_len - 3;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    bad_p7b_len = build_p7b_cert(bad_der, sample_cert, sample_cert_len, 0);
    bad_der[2] = 0x00;
    mem.cert = bad_der;
    mem.cert_len = bad_p7b_len;
    ops.ctx = &mem;
    assert(jr_apple_auth407_init(&auth, &cfg) ==
           JR_APPLE_AUTH407_ERR_CERT_FORMAT);
}

static void test_callback_edges(void)
{
    struct memory_files mem;
    uint8_t cert_store[512], key_store[512];
    init_memory(&mem, cert_store, sizeof cert_store, key_store);
    struct jr_apple_auth407_ops ops = {&mem, memory_read};
    struct jr_apple_auth407_config cfg = {
        &ops, mem.cert_path, mem.key_path
    };
    struct jr_apple_auth407 auth;
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    const struct rhb_identity *id = jr_apple_auth407_identity(&auth);
    assert(id && id->protocol_major(id->ctx) == 3);
    uint8_t cert[128];
    assert(id->certificate(id->ctx, cert, sample_cert_len) == sample_cert_len);
    assert(id->certificate(id->ctx, cert, sample_cert_len - 1) == 0);
    assert(id->certificate(id->ctx, NULL, sizeof cert) == 0);
    uint8_t sig[64];
    assert(id->sign_digest(id->ctx, NULL, sig) == 0);
    assert(id->sign_digest(id->ctx, sample_digest, NULL) == 0);
    assert(id->sign_digest(id->ctx, sample_digest, sig) == 1);
    assert(memcmp(sig, sample_signature, 64) == 0);
    assert(jr_apple_auth407_identity(NULL) == NULL);
}

static void test_docs_apple_files_if_present(void)
{
    FILE *cert = fopen("../docs/certificate.p7b", "rb");
    if (!cert) return;
    fclose(cert);
    struct jr_apple_auth407 auth;
    struct jr_apple_auth407_ops ops = {NULL, host_file_read};
    FILE *key = fopen("../docs/identity.pk8", "rb");
    const char *key_path = key ? "../docs/identity.pk8"
                               : "test/identity/apple-key.hex";
    if (key) fclose(key);
    struct jr_apple_auth407_config cfg = {
        &ops, "../docs/certificate.p7b", key_path
    };
    assert(jr_apple_auth407_init(&auth, &cfg) == JR_APPLE_AUTH407_OK);
    const struct rhb_identity *id = jr_apple_auth407_identity(&auth);
    assert(id && id->certificate);
    uint8_t cert_out[2048];
    size_t n = id->certificate(id->ctx, cert_out, sizeof cert_out);
    assert(n > 100 && n <= sizeof cert_out);
    uint8_t sig[64];
    assert(id->sign_digest(id->ctx, sample_digest, sig) == 1);
}

int main(void)
{
    parse_hex(SAMPLE_CERT_HEX, sample_cert, 36);
    sample_cert_len = 36;
    parse_hex(SAMPLE_KEY_HEX, sample_key, 32);
    parse_hex(SAMPLE_DIGEST_HEX, sample_digest, 32);
    parse_hex(SAMPLE_R_HEX, sample_signature, 32);
    parse_hex(SAMPLE_S_HEX, sample_signature + 32, 32);
    test_actual_sample_files();
    test_pem_and_binary_formats();
    test_missing_and_corrupt();
    test_callback_edges();
    test_docs_apple_files_if_present();
    puts("PASS apple_auth407: manual cert/key files, P7B/DER/PEM/hex "
         "validation, real P-256 RFC6979 signing and distinct missing/corrupt "
         "errors");
    return 0;
}
