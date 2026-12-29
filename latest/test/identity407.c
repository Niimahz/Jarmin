#include "../usb/identity407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

struct fake_signer {
    int mode; /* 0 success, 1 fail, 2 zero signature */
    int calls;
    uint8_t last_digest[32];
};

static int signer(void *ctx, const uint8_t digest[32], uint8_t signature[64])
{
    struct fake_signer *f = ctx;
    f->calls++;
    memcpy(f->last_digest, digest, 32);
    if (f->mode == 1) return 0;
    for (unsigned i = 0; i < 64; i++)
        signature[i] = f->mode == 2 ? 0 : (uint8_t)(i + 1);
    return 1;
}

int main(void)
{
    static const uint8_t cert[] = {
        0x30, 0x82, 0x01, 0x0a, 'C', 'E', 'R', 'T'
    };
    struct fake_signer fs;
    memset(&fs, 0, sizeof fs);
    struct jr_identity407 dev;
    memset(&dev, 0, sizeof dev);
    assert(jr_identity407_init(NULL, cert, sizeof cert, signer, &fs) < 0);
    assert(jr_identity407_init(&dev, NULL, sizeof cert, signer, &fs) < 0);
    assert(jr_identity407_init(&dev, cert, 0, signer, &fs) < 0);
    assert(jr_identity407_init(&dev, cert, sizeof cert, NULL, &fs) < 0);
    assert(jr_identity407_identity(&dev) == NULL);
    assert(jr_identity407_init(&dev, cert, sizeof cert, signer, &fs) == 0);
    const struct rhb_identity *id = jr_identity407_identity(&dev);
    assert(id && id->ctx == &dev && id->protocol_major &&
           id->certificate && id->sign_digest);
    assert(id->protocol_major(id->ctx) == 3);

    uint8_t out[32];
    memset(out, 0xaa, sizeof out);
    assert(id->certificate(id->ctx, out, sizeof cert - 1) == 0);
    assert(id->certificate(id->ctx, NULL, sizeof out) == 0);
    assert(id->certificate(id->ctx, out, sizeof out) == sizeof cert &&
           !memcmp(out, cert, sizeof cert));
    assert(out[sizeof cert] == 0xaa);

    uint8_t digest[32], signature[64];
    for (unsigned i = 0; i < 32; i++) digest[i] = (uint8_t)(i * 3 + 1);
    assert(id->sign_digest(id->ctx, digest, signature) == 1);
    assert(fs.calls == 1 && !memcmp(fs.last_digest, digest, 32));
    for (unsigned i = 0; i < 64; i++)
        assert(signature[i] == (uint8_t)(i + 1));
    fs.mode = 1;
    memset(signature, 0x55, sizeof signature);
    assert(id->sign_digest(id->ctx, digest, signature) == 0);
    assert(signature[0] == 0 && signature[63] == 0);
    fs.mode = 2;
    assert(id->sign_digest(id->ctx, digest, signature) == 0);
    fs.mode = 0;
    assert(id->sign_digest(id->ctx, NULL, signature) == 0);
    assert(id->sign_digest(id->ctx, digest, NULL) == 0);

    puts("PASS identity407: authorized certificate, protocol 3 and raw digest signing");
    return 0;
}
