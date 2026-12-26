#ifndef JR_EP0_DESCRIPTOR_H
#define JR_EP0_DESCRIPTOR_H
#include <stddef.h>
#include <stdint.h>

/* Immutable, current-speed board descriptor set. lang is the USB language
 * identifier for translated strings, zero for all other entries. */
struct jr_descriptor {
    const uint8_t *bytes;
    size_t length;
    uint16_t lang;
    uint8_t index;
};
struct jr_descriptor_set {
    const struct jr_descriptor *entries;
    size_t count;
};
struct jr_descriptor_reply {
    const uint8_t *bytes;
    size_t length;
    int trailing_zlp;
};
/* 1: send reply, 0: delegate request to class/standard control handler,
 * -1: stall. Hardware completes status stage and cancels on a new SETUP. */
int jr_ep0_descriptor(const struct jr_descriptor_set *, const uint8_t setup[8],
                      unsigned max_packet, struct jr_descriptor_reply *);
#endif

