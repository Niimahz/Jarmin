#ifndef JARMIN_RADIO_IO_WIRE_H
#define JARMIN_RADIO_IO_WIRE_H
#include "radio_io.h"
enum { JR_CLAIM = 1, JR_RELEASE, JR_READ, JR_WRITE, JR_ROLE_BEGIN, JR_ROLE_POLL, JR_ROLE_RESTORE, JR_STREAM_READ, JR_STREAM_WRITE, JR_INTERRUPT_IN };
static inline int jr_reads(unsigned op) { return op == JR_INTERRUPT_IN || op == JR_READ || op == JR_STREAM_READ; }
static inline int jr_writes(unsigned op) { return op == JR_WRITE || op == JR_STREAM_WRITE; }
static inline uint32_t jr_get(const uint8_t *p)
{
    return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3];
}
static inline void jr_put(uint8_t *p, uint32_t n)
{
    p[0]=n>>24; p[1]=n>>16; p[2]=n>>8; p[3]=n;
}
#endif

