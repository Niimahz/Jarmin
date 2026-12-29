#include "identity407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static struct jr_identity407 *identity_device(void *ctx)
{
    return (struct jr_identity407 *)ctx;
}

static int protocol_major(void *ctx)
{
    struct jr_identity407 *d = identity_device(ctx);
    return d && d->active ? 3 : 0;
}

static size_t certificate(void *ctx, uint8_t *out, size_t cap)
{
    struct jr_identity407 *d = identity_device(ctx);
    if (!d || !d->active || !d->certificate || !d->certificate_length ||
        !out || cap < d->certificate_length) return 0;
    for (size_t i = 0; i < d->certificate_length; i++)
        out[i] = d->certificate[i];
    return d->certificate_length;
}

static int sign_digest(void *ctx, const uint8_t digest[32],
                       uint8_t signature[64])
{
    struct jr_identity407 *d = identity_device(ctx);
    if (!d || !d->active || !d->signer || !digest || !signature) return 0;
    for (unsigned i = 0; i < 64; i++) signature[i] = 0;
    if (d->signer(d->signer_ctx, digest, signature) != 1) return 0;
    unsigned nonzero = 0;
    for (unsigned i = 0; i < 64; i++) nonzero |= signature[i];
    return nonzero ? 1 : 0;
}

int jr_identity407_init(struct jr_identity407 *d, const uint8_t *cert,
                        size_t length, jr_identity407_signer signer,
                        void *signer_ctx)
{
    if (!d || !cert || !length || !signer) return -1;
    clear_bytes(d, sizeof *d);
    d->certificate = cert;
    d->certificate_length = length;
    d->signer = signer;
    d->signer_ctx = signer_ctx;
    d->active = 1;
    d->identity.ctx = d;
    d->identity.protocol_major = protocol_major;
    d->identity.certificate = certificate;
    d->identity.sign_digest = sign_digest;
    return 0;
}

const struct rhb_identity *jr_identity407_identity(
    const struct jr_identity407 *d)
{
    return d && d->active ? &d->identity : NULL;
}
