/* Minimal freestanding memory helpers for the SH radio object.
 * The receiver-side radio sources are built with -ffreestanding -nostdlib and
 * call memset/memmove directly, so the object carries its own definitions. */
#include <stddef.h>
#include <stdint.h>

void *memset(void *dst, int value, size_t count)
{
    uint8_t *bytes = dst;
    while (count--) *bytes++ = (uint8_t)value;
    return dst;
}

void *memmove(void *dst, const void *src, size_t count)
{
    uint8_t *to = dst;
    const uint8_t *from = src;
    if (to < from) {
        while (count--) *to++ = *from++;
    } else {
        to += count;
        from += count;
        while (count--) *--to = *--from;
    }
    return dst;
}
