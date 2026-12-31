#ifndef JR_APPLE_AUTH407_H
#define JR_APPLE_AUTH407_H
#include <stddef.h>
#include <stdint.h>
#include "identity407.h"

/* Manual-file Apple accessory identity provider.
 *
 * The real Apple certificate and P-256 private key are supplied as files; no
 * key material is generated or embedded in code. Default paths relative to the
 * provider's configured root/storage callback are:
 *   jarmin/identity/certificate.p7b
 *   jarmin/identity/identity.pk8
 * Both paths can be overridden; the platform file callback receives the exact
 * path and may resolve it in the project, device storage or USB storage.
 *
 * Supported certificate forms: PKCS#7/CMS .p7b (the first X.509 certificate is
 * extracted and validated), X.509 DER, PEM CERTIFICATE (decoded to DER), or
 * hex-encoded DER text. Supported key forms: raw 32-byte big-endian P-256
 * scalar, 64 hex digits, binary DER SEC1/PKCS#8, or PEM SEC1 EC PRIVATE KEY /
 * PKCS#8 PRIVATE KEY with prime256v1 parameters. A missing or invalid file
 * leaves the provider inactive and reports a distinct negative error;
 * certificate/sign callbacks are not exposed until both files pass
 * validation. */
enum {
    JR_APPLE_AUTH407_CERT_MIN = 32,
    JR_APPLE_AUTH407_CERT_MAX = 4096,
    JR_APPLE_AUTH407_KEY_FILE_MAX = 1024
};

#define JR_APPLE_AUTH407_DEFAULT_CERTIFICATE_PATH \
    "jarmin/identity/certificate.p7b"
#define JR_APPLE_AUTH407_DEFAULT_KEY_PATH \
    "jarmin/identity/identity.pk8"

enum jr_apple_auth407_error {
    JR_APPLE_AUTH407_OK = 0,
    JR_APPLE_AUTH407_ERR_INPUT = -50,
    JR_APPLE_AUTH407_ERR_CERT_MISSING = -51,
    JR_APPLE_AUTH407_ERR_CERT_READ = -52,
    JR_APPLE_AUTH407_ERR_CERT_SIZE = -53,
    JR_APPLE_AUTH407_ERR_CERT_FORMAT = -54,
    JR_APPLE_AUTH407_ERR_KEY_MISSING = -55,
    JR_APPLE_AUTH407_ERR_KEY_READ = -56,
    JR_APPLE_AUTH407_ERR_KEY_SIZE = -57,
    JR_APPLE_AUTH407_ERR_KEY_FORMAT = -58,
    JR_APPLE_AUTH407_ERR_KEY_RANGE = -59
};

struct jr_apple_auth407_ops {
    void *ctx;
    /* Return 1 and set *length on success; 0 if absent; negative on I/O or
     * size failure. Return -2 when the file exceeds cap. */
    int (*read_file)(void *, const char *path, uint8_t *buffer, size_t cap,
                     size_t *length);
};

struct jr_apple_auth407_config {
    const struct jr_apple_auth407_ops *ops;
    const char *certificate_path;
    const char *key_path;
};

struct jr_apple_auth407 {
    struct jr_identity407 identity;
    uint8_t certificate[JR_APPLE_AUTH407_CERT_MAX];
    size_t certificate_length;
    uint8_t private_key[32];
    uint32_t sign_calls;
    int active;
};

int jr_apple_auth407_init(struct jr_apple_auth407 *,
                          const struct jr_apple_auth407_config *);
const struct rhb_identity *jr_apple_auth407_identity(
    const struct jr_apple_auth407 *);
#endif
