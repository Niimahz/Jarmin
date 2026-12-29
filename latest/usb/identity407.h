#ifndef JR_IDENTITY407_H
#define JR_IDENTITY407_H
#include <stddef.h>
#include <stdint.h>
#include "net_contract.h"

/* Production AllPlay accessory identity. The authorized provider supplies its
 * real accessory certificate bytes and a signer that returns a raw 64-byte
 * ECDSA P-256 signature over the 32-byte digest. No synthetic identity or
 * key material is generated here. */
typedef int (*jr_identity407_signer)(void *, const uint8_t [32],
                                     uint8_t [64]);

struct jr_identity407 {
    struct rhb_identity identity;
    const uint8_t *certificate;
    size_t certificate_length;
    jr_identity407_signer signer;
    void *signer_ctx;
    int active;
};

/* Returns 0 on success, negative on missing certificate/signer. */
int jr_identity407_init(struct jr_identity407 *, const uint8_t *certificate,
                        size_t length, jr_identity407_signer, void *);
const struct rhb_identity *jr_identity407_identity(
    const struct jr_identity407 *);
#endif
