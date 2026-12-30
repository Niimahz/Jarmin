#include "r8_usb407.h"

enum {
    R8_SYSCFG0 = 0x00,
    R8_SYSCFG1 = 0x02,
    R8_SYSSTS0 = 0x04,
    R8_SYSSTS1 = 0x06,
    R8_DVSTCTR0 = 0x08,
    R8_DVSTCTR1 = 0x0A,
    R8_TESTMODE = 0x0C,
    R8_PINCFG = 0x0E,
    R8_DMA0CFG = 0x10,
    R8_DMA1CFG = 0x12,
    R8_CFIFO = 0x14,
    R8_D0FIFO = 0x18,
    R8_D1FIFO = 0x1C,
    R8_CFIFOSEL = 0x20,
    R8_CFIFOCTR = 0x22,
    R8_CFIFOSIE = 0x24,
    R8_D0FIFOSEL = 0x28,
    R8_D0FIFOCTR = 0x2A,
    R8_D1FIFOSEL = 0x2C,
    R8_D1FIFOCTR = 0x2E,
    R8_INTENB0 = 0x30,
    R8_INTENB1 = 0x32,
    R8_INTENB2 = 0x34,
    R8_BRDYENB = 0x36,
    R8_NRDYENB = 0x38,
    R8_BEMPENB = 0x3A,
    R8_SOFCFG = 0x3C,
    R8_INTSTS0 = 0x40,
    R8_INTSTS1 = 0x42,
    R8_INTSTS2 = 0x44,
    R8_BRDYSTS = 0x46,
    R8_NRDYSTS = 0x48,
    R8_BEMPSTS = 0x4A,
    R8_FRMNUM = 0x4C,
    R8_UFRMNUM = 0x4E,
    R8_USBADDR = 0x50,
    R8_USBREQ = 0x54,
    R8_USBVAL = 0x56,
    R8_USBINDX = 0x58,
    R8_USBLENG = 0x5A,
    R8_DCPCFG = 0x5C,
    R8_DCPMAXP = 0x5E,
    R8_DCPCTR = 0x60,
    R8_PIPESEL = 0x64,
    R8_PIPECFG = 0x68,
    R8_PIPEBUF = 0x6A,
    R8_PIPEMAXP = 0x6C,
    R8_PIPEPERI = 0x6E,
    R8_PIPE1CTR = 0x70,
    R8_PIPE9CTR = 0x80,
    R8_DEVADD0 = 0xD0
};

enum {
    R8_XTAL_MASK = 0xC000,
    R8_XCKE = 0x2000,
    R8_PLLC = 0x0800,
    R8_SCKE = 0x0400,
    R8_HSE = 0x0080,
    R8_DCFM = 0x0040,
    R8_DRPD = 0x0020,
    R8_DPRPU = 0x0010,
    R8_USBE = 0x0001
};

enum {
    R8_VBINT = 0x8000,
    R8_RESM = 0x4000,
    R8_SOFR = 0x2000,
    R8_DVST = 0x1000,
    R8_CTRT = 0x0800,
    R8_BEMP = 0x0400,
    R8_NRDY = 0x0200,
    R8_BRDY = 0x0100,
    R8_VBSTS = 0x0080,
    R8_DVSQ = 0x0070,
    R8_VALID = 0x0008,
    R8_CTSQ = 0x0007,
    R8_DS_CNFG = 0x0030,
    R8_DS_ADDF = 0x0020,
    R8_DS_DFLT = 0x0010,
    R8_DS_SPD_CNFG = 0x0070,
    R8_CS_IDST = 0x0000,
    R8_CS_RDDS = 0x0001,
    R8_CS_RDSS = 0x0002,
    R8_CS_WRDS = 0x0003,
    R8_CS_WRSS = 0x0004,
    R8_CS_WRND = 0x0005,
    R8_VBSE = 0x8000,
    R8_DVSE = 0x1000,
    R8_CTRE = 0x0800,
    R8_BEMPE = 0x0400,
    R8_BRDYE = 0x0100
};

enum {
    R8_CFIFOSEL_MBW_MASK = 0x0C00,
    R8_CFIFOSEL_MBW_16 = 0x0400,
    R8_CFIFOSEL_BIGEND = 0x0100,
    R8_CFIFOSEL_ISEL = 0x0020,
    R8_CFIFOSEL_CURPIPE = 0x000F,
    R8_CFIFOCTR_BVAL = 0x8000,
    R8_CFIFOCTR_BCLR = 0x4000,
    R8_CFIFOCTR_FRDY = 0x2000,
    R8_CFIFOCTR_DTLN = 0x0FFF
};

enum {
    R8_DCPCTR_SQCLR = 0x0100,
    R8_DCPCTR_SQSET = 0x0080,
    R8_DCPCTR_CCPL = 0x0004,
    R8_DCPCTR_PID = 0x0003,
    R8_PID_NAK = 0x0000,
    R8_PID_BUF = 0x0001,
    R8_PID_STALL = 0x0002,
    R8_PIPECTR_ACLRM = 0x0200,
    R8_PIPECTR_SQCLR = 0x0100,
    R8_PIPECTR_PBUSY = 0x0020,
    R8_PIPECFG_BULK = 0x4000,
    R8_PIPECFG_DBLB = 0x0200,
    R8_PIPECFG_SHTNAK = 0x0080,
    R8_PIPECFG_DIR = 0x0010,
    R8_PIPECFG_EPNUM = 0x000F,
    R8_PIPEBUF_SIZE_7 = 0x1C00,
    R8_PIPEBUF_BASE = 6,
    R8_PIPEMAXP_MASK = 0x07FF,
    R8_PIPE_IN = 3,
    R8_PIPE_OUT = 4,
    R8_PIPE_BUFFER_BYTES = 512,
    R8_EP0_MAXP = 64,
    R8_IO_WAIT_MS = 100,
    R8_DRAIN_WAIT_MS = 50
};

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void bus_barrier(void)
{
#if defined(__arm__) || defined(__thumb__)
    __asm__ volatile("dmb ish" ::: "memory");
#elif defined(__sh__)
    __asm__ volatile("" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

static int bus_read16(struct jr_r8_usb407 *d, unsigned offset,
                      uint16_t *value)
{
    if (!d || !value || (offset & 1u) || offset > 0xFEu) return -1;
    if (d->cfg.read16)
        return d->cfg.read16(d->cfg.ctx, offset, value) == 0 ? 0 : -1;
    if (!d->regs) return -1;
    bus_barrier();
    *value = d->regs[offset >> 1];
    bus_barrier();
    return 0;
}

static int bus_write16(struct jr_r8_usb407 *d, unsigned offset,
                       uint16_t value)
{
    if (!d || (offset & 1u) || offset > 0xFEu) return -1;
    if (d->cfg.write16)
        return d->cfg.write16(d->cfg.ctx, offset, value) == 0 ? 0 : -1;
    if (!d->regs) return -1;
    bus_barrier();
    d->regs[offset >> 1] = value;
    bus_barrier();
    return 0;
}

static int bus_write8(struct jr_r8_usb407 *d, unsigned offset,
                      uint8_t value)
{
    if (!d || offset > 0xFFu) return -1;
    if (d->cfg.write8)
        return d->cfg.write8(d->cfg.ctx, offset, value) == 0 ? 0 : -1;
    if (!d->regs) return -1;
    volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)d->regs;
    bus_barrier();
    p[offset] = value;
    bus_barrier();
    return 0;
}

static uint16_t rd(struct jr_r8_usb407 *d, unsigned offset)
{
    uint16_t value = 0;
    if (bus_read16(d, offset, &value) != 0) {
        d->io_fault = 1;
        return 0;
    }
    return value;
}

static int wr(struct jr_r8_usb407 *d, unsigned offset, uint16_t value)
{
    if (bus_write16(d, offset, value) != 0) {
        d->io_fault = 1;
        return -1;
    }
    return 0;
}

static int wait_bits(struct jr_r8_usb407 *d, unsigned offset,
                     uint16_t mask, uint16_t want, uint32_t timeout_ms)
{
    uint32_t start = d->cfg.time_ms(d->cfg.ctx);
    for (unsigned guard = 0; guard < 1000000u; guard++) {
        uint16_t value = rd(d, offset);
        if ((value & mask) == want) return 1;
        if (d->io_fault) return -1;
        uint32_t now = d->cfg.time_ms(d->cfg.ctx);
        if (timeout_ms == 0 || (uint32_t)(now - start) >= timeout_ms)
            return 0;
    }
    return 0;
}

static int save_host_state(struct jr_r8_usb407 *d)
{
    uint16_t *fields[] = {
        &d->host_syscfg0, &d->host_syscfg1, &d->host_syssts0,
        &d->host_dvstctr0, &d->host_pincfg, &d->host_dma0cfg,
        &d->host_intenb0, &d->host_intenb1, &d->host_brdyenb,
        &d->host_nrdyenb, &d->host_bempenb, &d->host_sofcfg,
        &d->host_dcpcfg, &d->host_dcpmaxp, &d->host_dcpctr,
        &d->host_pipesel
    };
    static const unsigned offsets[] = {
        R8_SYSCFG0, R8_SYSCFG1, R8_SYSSTS0, R8_DVSTCTR0, R8_PINCFG,
        R8_DMA0CFG, R8_INTENB0, R8_INTENB1, R8_BRDYENB, R8_NRDYENB,
        R8_BEMPENB, R8_SOFCFG, R8_DCPCFG, R8_DCPMAXP, R8_DCPCTR,
        R8_PIPESEL
    };
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        if (bus_read16(d, offsets[i], fields[i]) != 0) return 0;
    }
    for (unsigned pipe = 1; pipe <= 9; pipe++) {
        if (bus_write16(d, R8_PIPESEL, (uint16_t)pipe) != 0) return 0;
        if (bus_read16(d, R8_PIPECFG, &d->host_pipecfg[pipe - 1]) != 0 ||
            bus_read16(d, R8_PIPEBUF, &d->host_pipebuf[pipe - 1]) != 0 ||
            bus_read16(d, R8_PIPEMAXP, &d->host_pipemaxp[pipe - 1]) != 0 ||
            bus_read16(d, R8_PIPEPERI, &d->host_pipeperi[pipe - 1]) != 0 ||
            bus_read16(d, R8_PIPE1CTR + (pipe - 1u) * 2u,
                       &d->host_pipectr[pipe - 1]) != 0)
            return 0;
    }
    if (bus_write16(d, R8_PIPESEL, d->host_pipesel) != 0) return 0;
    d->host_saved = 1;
    return 1;
}

static int pipe_ctr_offset(unsigned pipe)
{
    return (int)(R8_PIPE1CTR + (pipe - 1u) * 2u);
}

static int set_pid(struct jr_r8_usb407 *d, unsigned offset, uint16_t pid)
{
    uint16_t value = rd(d, offset);
    value = (uint16_t)((value & (uint16_t)~R8_DCPCTR_PID) |
                       (pid & R8_DCPCTR_PID));
    return wr(d, offset, value);
}

static int select_pipe(struct jr_r8_usb407 *d, unsigned pipe)
{
    uint16_t value = rd(d, R8_CFIFOSEL);
    uint16_t mask = (uint16_t)(R8_CFIFOSEL_ISEL | R8_CFIFOSEL_CURPIPE);
    uint16_t want = (uint16_t)((pipe == 0 ? R8_CFIFOSEL_ISEL : 0u) |
                               (pipe & R8_CFIFOSEL_CURPIPE));
    value = (uint16_t)(value & (uint16_t)~mask);
    value = (uint16_t)(value & (uint16_t)~R8_CFIFOSEL_MBW_MASK);
    value = (uint16_t)(value | want | R8_CFIFOSEL_MBW_16);
    if (wr(d, R8_CFIFOSEL, value) != 0) return 0;
    for (unsigned guard = 0; guard < 1000u; guard++) {
        if ((rd(d, R8_CFIFOSEL) & mask) == want)
            return d->io_fault ? 0 : 1;
    }
    return 0;
}

static int fifo_wait_ready(struct jr_r8_usb407 *d, uint32_t timeout_ms)
{
    return wait_bits(d, R8_CFIFOCTR, R8_CFIFOCTR_FRDY,
                     R8_CFIFOCTR_FRDY, timeout_ms);
}

static int fifo_write(struct jr_r8_usb407 *d, const uint8_t *data,
                      size_t length)
{
    size_t pairs = length / 2u;
    for (size_t i = 0; i < pairs; i++) {
        uint16_t word = (uint16_t)((uint16_t)data[i * 2u] |
                                   ((uint16_t)data[i * 2u + 1u] << 8));
        if (wr(d, R8_CFIFO, word) != 0) return 0;
    }
    if (length & 1u) {
        unsigned lane = (rd(d, R8_CFIFOSEL) & R8_CFIFOSEL_BIGEND) ? 0u : 1u;
        if (bus_write8(d, R8_CFIFO + lane, data[length - 1u]) != 0) {
            d->io_fault = 1;
            return 0;
        }
    }
    return 1;
}

static int fifo_read(struct jr_r8_usb407 *d, uint8_t *data, size_t length)
{
    size_t pairs = length / 2u;
    for (size_t i = 0; i < pairs; i++) {
        uint16_t word = 0;
        if (bus_read16(d, R8_CFIFO, &word) != 0) {
            d->io_fault = 1;
            return 0;
        }
        data[i * 2u] = (uint8_t)(word & 0xFFu);
        data[i * 2u + 1u] = (uint8_t)(word >> 8);
    }
    if (length & 1u) {
        uint16_t word = 0;
        if (bus_read16(d, R8_CFIFO, &word) != 0) {
            d->io_fault = 1;
            return 0;
        }
        data[length - 1u] = (uint8_t)(word & 0xFFu);
    }
    return 1;
}

static int ep0_init_pipe(struct jr_r8_usb407 *d)
{
    if (wr(d, R8_DCPCFG, 0) != 0 ||
        wr(d, R8_DCPMAXP, d->ep0_maxp) != 0 ||
        wr(d, R8_DCPCTR, R8_PID_NAK) != 0)
        return 0;
    uint16_t ctr = rd(d, R8_DCPCTR);
    if (wr(d, R8_DCPCTR, (uint16_t)(ctr | R8_DCPCTR_SQCLR)) != 0)
        return 0;
    return 1;
}

static int ep0_control_end(struct jr_r8_usb407 *d)
{
    uint16_t ctr = rd(d, R8_DCPCTR);
    ctr = (uint16_t)((ctr & (uint16_t)~R8_DCPCTR_PID) | R8_PID_BUF);
    if (wr(d, R8_DCPCTR, ctr) != 0) return 0;
    ctr = rd(d, R8_DCPCTR);
    if (wr(d, R8_DCPCTR, (uint16_t)(ctr | R8_DCPCTR_CCPL)) != 0)
        return 0;
    d->control_ends++;
    return 1;
}

static void ep0_stall(struct jr_r8_usb407 *d)
{
    (void)set_pid(d, R8_DCPCTR, R8_PID_STALL);
}

static int ep0_send_next(struct jr_r8_usb407 *d)
{
    if (!d->ep0_tx_active) return 1;
    size_t remaining = d->ep0_tx_length > d->ep0_tx_offset ?
        d->ep0_tx_length - d->ep0_tx_offset : 0;
    size_t chunk = remaining > d->ep0_maxp ? d->ep0_maxp : remaining;
    if (!chunk && !d->ep0_zlp) {
        d->ep0_tx_active = 0;
        uint16_t enb = rd(d, R8_BEMPENB);
        (void)wr(d, R8_BEMPENB, (uint16_t)(enb & (uint16_t)~1u));
        return 1;
    }
    if (fifo_wait_ready(d, 10) != 1) {
        d->errors++;
        return 0;
    }
    if (chunk != 0 &&
        !fifo_write(d, d->ep0_tx + d->ep0_tx_offset, chunk))
        return 0;
    if (chunk == 0) d->ep0_zlp = 0;
    if (chunk == 0 || (chunk % d->ep0_maxp) != 0) {
        uint16_t ctr = rd(d, R8_CFIFOCTR);
        if (wr(d, R8_CFIFOCTR,
               (uint16_t)(ctr | R8_CFIFOCTR_BVAL)) != 0)
            return 0;
    }
    d->ep0_tx_offset += chunk;
    d->ep0_bytes += (uint32_t)chunk;
    int more = d->ep0_tx_offset < d->ep0_tx_length || d->ep0_zlp;
    uint16_t enb = rd(d, R8_BEMPENB);
    if (more) {
        (void)wr(d, R8_BEMPSTS, (uint16_t)~1u);
        (void)wr(d, R8_BEMPENB, (uint16_t)(enb | 1u));
    } else {
        (void)wr(d, R8_BEMPENB, (uint16_t)(enb & (uint16_t)~1u));
        d->ep0_tx_active = 0;
    }
    if (set_pid(d, R8_DCPCTR, R8_PID_BUF) != 0) return 0;
    return 1;
}

static int ep0_start_send(struct jr_r8_usb407 *d, const uint8_t *bytes,
                          size_t length, int trailing_zlp)
{
    d->ep0_tx = bytes;
    d->ep0_tx_length = length;
    d->ep0_tx_offset = 0;
    d->ep0_zlp = trailing_zlp ? 1 : 0;
    d->ep0_tx_active = 1;
    if (!select_pipe(d, 0)) {
        d->errors++;
        return 0;
    }
    if (wr(d, R8_CFIFOCTR, R8_CFIFOCTR_BCLR) != 0) {
        d->errors++;
        return 0;
    }
    if (!ep0_send_next(d)) {
        d->errors++;
        return 0;
    }
    return 1;
}

static int pipe_reset_regs(struct jr_r8_usb407 *d, unsigned pipe)
{
    unsigned ctr = (unsigned)pipe_ctr_offset(pipe);
    if (wr(d, R8_PIPESEL, (uint16_t)pipe) != 0 ||
        wr(d, R8_PIPECFG, 0) != 0 ||
        wr(d, R8_PIPEBUF, 0) != 0 ||
        wr(d, R8_PIPEMAXP, 0) != 0 ||
        wr(d, R8_PIPEPERI, 0) != 0 ||
        wr(d, ctr, R8_PIPECTR_ACLRM) != 0 ||
        wr(d, ctr, 0) != 0 ||
        wr(d, ctr, R8_PIPECTR_SQCLR) != 0)
        return 0;
    return 1;
}

static void clear_bulk(struct jr_r8_usb407 *d)
{
    clear_bytes(&d->bulk_in, sizeof d->bulk_in);
    clear_bytes(&d->bulk_out, sizeof d->bulk_out);
}

static void reset_bulk_pipes(struct jr_r8_usb407 *d)
{
    clear_bulk(d);
    (void)pipe_reset_regs(d, R8_PIPE_IN);
    (void)pipe_reset_regs(d, R8_PIPE_OUT);
}

static int configure_bulk_pipe(struct jr_r8_usb407 *d, unsigned pipe,
                               uint8_t endpoint, uint16_t max_packet,
                               int is_in)
{
    uint16_t bufnum = (uint16_t)(R8_PIPEBUF_BASE +
                                 (pipe - R8_PIPE_IN) * 16u);
    uint16_t cfg = (uint16_t)(R8_PIPECFG_BULK | R8_PIPECFG_DBLB |
                              (is_in ? R8_PIPECFG_DIR : R8_PIPECFG_SHTNAK) |
                              (endpoint & R8_PIPECFG_EPNUM));
    unsigned ctr = (unsigned)pipe_ctr_offset(pipe);
    if (wr(d, R8_PIPESEL, (uint16_t)pipe) != 0 ||
        wr(d, R8_PIPECFG, cfg) != 0 ||
        wr(d, R8_PIPEBUF, (uint16_t)(R8_PIPEBUF_SIZE_7 | bufnum)) != 0 ||
        wr(d, R8_PIPEMAXP, (uint16_t)(max_packet & R8_PIPEMAXP_MASK)) != 0 ||
        wr(d, R8_PIPEPERI, 0) != 0 ||
        wr(d, ctr, R8_PIPECTR_ACLRM) != 0 ||
        wr(d, ctr, 0) != 0 ||
        wr(d, ctr, R8_PIPECTR_SQCLR) != 0)
        return 0;
    return set_pid(d, ctr, is_in ? R8_PID_NAK : R8_PID_BUF) == 0;
}

static int parse_bulk_endpoints(struct jr_r8_usb407 *d)
{
    if (!d->descriptors || !d->descriptors->entries ||
        !d->descriptors->count) return 0;
    for (size_t n = 0; n < d->descriptors->count; n++) {
        const struct jr_descriptor *desc = &d->descriptors->entries[n];
        const uint8_t *p = desc->bytes;
        size_t length = desc->length;
        if (!p || length < 2 || p[1] != 2 || p[0] < 9 || p[0] > length)
            continue;
        for (size_t i = 9; i + 2 <= length;) {
            size_t dl = p[i];
            if (dl < 2 || i + dl > length) break;
            if (p[i + 1] == 5 && dl >= 7 && (p[i + 3] & 3u) == 2) {
                uint8_t endpoint = p[i + 2];
                uint16_t mps = (uint16_t)(p[i + 4] |
                                          ((uint16_t)p[i + 5] << 8));
                if (mps != 0 && (endpoint & 0x80u) && !d->bulk_in.active) {
                    d->bulk_in.active = 1;
                    d->bulk_in.pipe = R8_PIPE_IN;
                    d->bulk_in.endpoint = endpoint;
                    d->bulk_in.max_packet = mps;
                } else if (mps != 0 && !(endpoint & 0x80u) &&
                           !d->bulk_out.active) {
                    d->bulk_out.active = 1;
                    d->bulk_out.pipe = R8_PIPE_OUT;
                    d->bulk_out.endpoint = endpoint;
                    d->bulk_out.max_packet = mps;
                }
            }
            i += dl;
        }
        if (d->bulk_in.active || d->bulk_out.active) return 1;
    }
    return 0;
}

static int configure_bulk_pipes(struct jr_r8_usb407 *d)
{
    clear_bulk(d);
    if (!pipe_reset_regs(d, R8_PIPE_IN) ||
        !pipe_reset_regs(d, R8_PIPE_OUT))
        return 0;
    (void)parse_bulk_endpoints(d);
    if (d->bulk_in.active &&
        !configure_bulk_pipe(d, d->bulk_in.pipe, d->bulk_in.endpoint,
                             d->bulk_in.max_packet, 1))
        return 0;
    if (d->bulk_out.active &&
        !configure_bulk_pipe(d, d->bulk_out.pipe, d->bulk_out.endpoint,
                             d->bulk_out.max_packet, 0))
        return 0;
    return !d->io_fault;
}

static void reset_session_state(struct jr_r8_usb407 *d)
{
    d->configured = 0;
    d->suspended = 0;
    d->ep0_tx_active = 0;
    d->ep0_zlp = 0;
    uint16_t enb = rd(d, R8_BEMPENB);
    (void)wr(d, R8_BEMPENB, (uint16_t)(enb & (uint16_t)~1u));
    reset_bulk_pipes(d);
}

static int handle_setup(struct jr_r8_usb407 *d)
{
    (void)wr(d, R8_INTSTS0, (uint16_t)~(uint16_t)R8_VALID);
    uint16_t w0 = rd(d, R8_USBREQ);
    uint16_t w1 = rd(d, R8_USBVAL);
    uint16_t w2 = rd(d, R8_USBINDX);
    uint16_t w3 = rd(d, R8_USBLENG);
    uint8_t q[8];
    q[0] = (uint8_t)(w0 & 0xFFu);
    q[1] = (uint8_t)(w0 >> 8);
    q[2] = (uint8_t)(w1 & 0xFFu);
    q[3] = (uint8_t)(w1 >> 8);
    q[4] = (uint8_t)(w2 & 0xFFu);
    q[5] = (uint8_t)(w2 >> 8);
    q[6] = (uint8_t)(w3 & 0xFFu);
    q[7] = (uint8_t)(w3 >> 8);
    d->setups++;
    struct jr_descriptor_reply reply;
    reply.bytes = NULL;
    reply.length = 0;
    reply.trailing_zlp = 0;
    int rc = d->ep0_handler ? d->ep0_handler(d->descriptors, q,
                                              d->ep0_maxp, &reply) : 0;
    if (rc == 1) {
        size_t requested = (size_t)q[6] | ((size_t)q[7] << 8);
        size_t length = reply.length > requested ? requested : reply.length;
        if (!reply.bytes && length) {
            ep0_stall(d);
            return 1;
        }
        if (!ep0_start_send(d, reply.bytes, length, reply.trailing_zlp)) {
            ep0_stall(d);
            return 0;
        }
        return 1;
    }
    if (rc < 0) {
        ep0_stall(d);
        return 1;
    }
    if (q[0] == 0x00u && q[1] == 5u) {
        if (wr(d, R8_USBADDR, (uint16_t)(w1 & 0x7Fu)) != 0) return 0;
        return ep0_control_end(d);
    }
    if (q[0] == 0x00u && q[1] == 9u) {
        if ((w1 & 0xFFu) == 0) {
            reset_bulk_pipes(d);
            d->configured = 0;
        } else {
            if (!configure_bulk_pipes(d)) {
                ep0_stall(d);
                return 0;
            }
            d->configured = 1;
        }
        return ep0_control_end(d);
    }
    if (q[0] == 0x01u && q[1] == 11u)
        return ep0_control_end(d);
    if ((q[0] & 0xE0u) == 0 && (q[1] == 1u || q[1] == 3u))
        return ep0_control_end(d);
    if ((q[0] & 0x80u) && (q[0] & 0x03u) <= 2u && q[1] == 0u) {
        static const uint8_t zero_status[2] = {0, 0};
        return ep0_start_send(d, zero_status, 2, 0);
    }
    ep0_stall(d);
    return 1;
}

static void handle_device_state(struct jr_r8_usb407 *d, uint16_t status)
{
    uint16_t dvsq = (uint16_t)(status & R8_DVSQ);
    if (status & R8_VBSTS) d->attached = 1;
    if (!(status & R8_VBSTS)) {
        d->attached = 0;
        reset_session_state(d);
        return;
    }
    if (dvsq == R8_DS_DFLT) {
        d->resets++;
        reset_session_state(d);
        (void)wr(d, R8_USBADDR, 0);
        (void)ep0_init_pipe(d);
    } else if (dvsq == R8_DS_ADDF || dvsq == R8_DS_CNFG ||
               dvsq == R8_DS_SPD_CNFG) {
        d->attached = 1;
        d->suspended = dvsq == R8_DS_SPD_CNFG ? 1 : 0;
    }
}

static int stream_receive(void *ctx, uint8_t *buf, size_t length,
                          int timeout, size_t *used)
{
    struct jr_r8_usb407 *d = ctx;
    if (!used) return -1;
    *used = 0;
    if (!d || !buf || !length || timeout < 0 ||
        !d->configured || !d->bulk_out.active)
        return -1;
    if (!jr_r8_usb407_attached(d)) {
        d->errors++;
        return -1;
    }
    unsigned pipe = d->bulk_out.pipe;
    unsigned ctr = (unsigned)pipe_ctr_offset(pipe);
    uint16_t bit = (uint16_t)(1u << pipe);
    d->io_fault = 0;
    if (!select_pipe(d, pipe) ||
        set_pid(d, ctr, R8_PID_BUF) != 0) {
        d->errors++;
        return -1;
    }
    uint32_t start = d->cfg.time_ms(d->cfg.ctx);
    int ready = 0;
    for (unsigned guard = 0; guard < 1000000u; guard++) {
        if (rd(d, R8_BRDYSTS) & bit) {
            ready = 1;
            break;
        }
        if (d->io_fault) break;
        if (!(rd(d, R8_INTSTS0) & R8_VBSTS)) {
            d->attached = 0;
            break;
        }
        uint32_t now = d->cfg.time_ms(d->cfg.ctx);
        if ((uint32_t)(now - start) >= (uint32_t)timeout) break;
    }
    if (!ready) {
        (void)set_pid(d, ctr, R8_PID_NAK);
        if (d->io_fault) d->errors++;
        return d->attached && !d->io_fault ? 0 : -1;
    }
    if (!select_pipe(d, pipe)) {
        d->errors++;
        return -1;
    }
    uint16_t fifoctr = rd(d, R8_CFIFOCTR);
    if (!(fifoctr & R8_CFIFOCTR_FRDY)) {
        if (fifo_wait_ready(d, 10) != 1) {
            d->errors++;
            return -1;
        }
        fifoctr = rd(d, R8_CFIFOCTR);
    }
    uint16_t pending = (uint16_t)(fifoctr & R8_CFIFOCTR_DTLN);
    size_t take = pending > length ? length : pending;
    if (take != 0 && !fifo_read(d, buf, take)) {
        d->errors++;
        return -1;
    }
    if (take < pending || pending == 0)
        (void)wr(d, R8_CFIFOCTR, R8_CFIFOCTR_BCLR);
    (void)wr(d, R8_BRDYSTS, (uint16_t)~(uint16_t)bit);
    (void)set_pid(d, ctr, R8_PID_NAK);
    d->rx_bytes += (uint32_t)take;
    *used = take;
    return d->io_fault ? -1 : 0;
}

static int stream_send(void *ctx, const uint8_t *data, size_t length,
                       size_t *done)
{
    struct jr_r8_usb407 *d = ctx;
    if (!done) return -1;
    *done = 0;
    if (!d || (!data && length) || !length) return length ? -1 : 0;
    if (!d->configured || !d->bulk_in.active) return -1;
    if (!jr_r8_usb407_attached(d)) {
        d->errors++;
        return -1;
    }
    unsigned pipe = d->bulk_in.pipe;
    unsigned ctr = (unsigned)pipe_ctr_offset(pipe);
    uint16_t bit = (uint16_t)(1u << pipe);
    uint16_t maxp = d->bulk_in.max_packet;
    if (!maxp || maxp > R8_PIPE_BUFFER_BYTES) maxp = R8_PIPE_BUFFER_BYTES;
    d->io_fault = 0;
    if (!select_pipe(d, pipe)) {
        d->errors++;
        return -1;
    }
    size_t offset = 0;
    while (offset < length) {
        size_t chunk = length - offset;
        if (chunk > maxp) chunk = maxp;
        if (fifo_wait_ready(d, R8_IO_WAIT_MS) != 1 ||
            !fifo_write(d, data + offset, chunk)) {
            d->errors++;
            return -1;
        }
        if ((chunk % maxp) != 0) {
            uint16_t fifoctr = rd(d, R8_CFIFOCTR);
            if (wr(d, R8_CFIFOCTR,
                   (uint16_t)(fifoctr | R8_CFIFOCTR_BVAL)) != 0) {
                d->errors++;
                return -1;
            }
        }
        (void)wr(d, R8_BEMPSTS, (uint16_t)~(uint16_t)bit);
        if (set_pid(d, ctr, R8_PID_BUF) != 0 ||
            wait_bits(d, R8_BEMPSTS, bit, bit, 1000) != 1) {
            d->errors++;
            return -1;
        }
        (void)wr(d, R8_BEMPSTS, (uint16_t)~(uint16_t)bit);
        if (set_pid(d, ctr, R8_PID_NAK) != 0) {
            d->errors++;
            return -1;
        }
        offset += chunk;
        d->tx_bytes += (uint32_t)chunk;
    }
    *done = offset;
    return d->io_fault ? -1 : 0;
}

static int hw_read16(void *ctx, unsigned offset, uint16_t *value)
{
    return bus_read16(ctx, offset, value);
}

static int hw_write16(void *ctx, unsigned offset, uint16_t value)
{
    return bus_write16(ctx, offset, value);
}

static int hw_route(void *ctx, unsigned slot, uint32_t generation)
{
    struct jr_r8_usb407 *d = ctx;
    if (!d || !d->cfg.port0_route || slot > 1 ||
        !(d->slot_mask & (1u << slot)) || !generation)
        return -1;
    int rc = d->cfg.port0_route(d->cfg.ctx, slot, generation);
    if (rc == 1) {
        d->active_slot = slot;
        d->active_generation = generation;
    }
    return rc;
}

static int hw_ep0_install(void *ctx, const struct jr_descriptor_set *set,
                          jr_r8_ep0_handler handler)
{
    struct jr_r8_usb407 *d = ctx;
    if (!d || !set || !set->entries || !set->count || !handler) return 0;
    d->descriptors = set;
    d->ep0_handler = handler;
    d->ep0_maxp = R8_EP0_MAXP;
    d->io_fault = 0;
    if (!ep0_init_pipe(d)) return 0;
    if (!select_pipe(d, 0) ||
        wr(d, R8_CFIFOCTR, R8_CFIFOCTR_BCLR) != 0)
        return 0;
    if (wr(d, R8_BRDYENB, 0) != 0 ||
        wr(d, R8_NRDYENB, 0) != 0 ||
        wr(d, R8_BEMPENB, 0) != 0 ||
        wr(d, R8_BRDYSTS, 0) != 0 ||
        wr(d, R8_NRDYSTS, 0) != 0 ||
        wr(d, R8_BEMPSTS, 0) != 0 ||
        wr(d, R8_INTSTS0, 0) != 0 ||
        wr(d, R8_INTSTS1, 0) != 0 ||
        wr(d, R8_INTSTS2, 0) != 0)
        return 0;
    if (wr(d, R8_INTENB0, (uint16_t)(R8_VBSE | R8_DVSE | R8_CTRE |
                                     R8_BEMPE | R8_BRDYE)) != 0)
        return 0;
    d->configured = 0;
    d->suspended = 0;
    d->ep0_tx_active = 0;
    d->ep0_zlp = 0;
    d->ep0_installed = 1;
    reset_bulk_pipes(d);
    return !d->io_fault;
}

static int hw_pull_up(void *ctx, int enable)
{
    struct jr_r8_usb407 *d = ctx;
    if (!d) return 0;
    uint16_t cfg = rd(d, R8_SYSCFG0);
    cfg = (uint16_t)((cfg & (uint16_t)~R8_DPRPU) |
                     (enable ? R8_DPRPU : 0u));
    if (wr(d, R8_SYSCFG0, cfg) != 0) return 0;
    uint16_t actual = rd(d, R8_SYSCFG0);
    return ((actual & R8_DPRPU) == (enable ? R8_DPRPU : 0u)) &&
        !d->io_fault;
}

static int hw_drain(void *ctx)
{
    struct jr_r8_usb407 *d = ctx;
    if (!d) return 0;
    d->io_fault = 0;
    if (wr(d, R8_INTENB0, 0) != 0 ||
        wr(d, R8_INTENB1, 0) != 0 ||
        wr(d, R8_BRDYENB, 0) != 0 ||
        wr(d, R8_NRDYENB, 0) != 0 ||
        wr(d, R8_BEMPENB, 0) != 0)
        return 0;
    if (wr(d, R8_CFIFOSEL, 0) != 0 ||
        wr(d, R8_CFIFOCTR, R8_CFIFOCTR_BCLR) != 0 ||
        wr(d, R8_D0FIFOSEL, 0) != 0 ||
        wr(d, R8_D0FIFOCTR, R8_CFIFOCTR_BCLR) != 0 ||
        wr(d, R8_D1FIFOSEL, 0) != 0 ||
        wr(d, R8_D1FIFOCTR, R8_CFIFOCTR_BCLR) != 0)
        return 0;
    for (unsigned pipe = 1; pipe <= 9; pipe++) {
        unsigned ctr = (unsigned)pipe_ctr_offset(pipe);
        if (wr(d, ctr, R8_PID_NAK) != 0 ||
            wr(d, ctr, R8_PIPECTR_ACLRM) != 0 ||
            wr(d, ctr, 0) != 0 ||
            wr(d, ctr, R8_PIPECTR_SQCLR) != 0)
            return 0;
    }
    if (wr(d, R8_DCPCTR, R8_PID_NAK) != 0 ||
        wr(d, R8_DCPCTR, 0) != 0 ||
        wr(d, R8_DCPCTR, R8_DCPCTR_SQCLR) != 0)
        return 0;
    uint32_t start = d->cfg.time_ms(d->cfg.ctx);
    for (unsigned guard = 0; guard < 1000000u; guard++) {
        int busy = (rd(d, R8_DCPCTR) & R8_PIPECTR_PBUSY) ? 1 : 0;
        for (unsigned pipe = 1; pipe <= 9 && !busy; pipe++) {
            if (rd(d, (unsigned)pipe_ctr_offset(pipe)) &
                R8_PIPECTR_PBUSY)
                busy = 1;
        }
        if (!busy) break;
        if (d->io_fault) return 0;
        uint32_t now = d->cfg.time_ms(d->cfg.ctx);
        if ((uint32_t)(now - start) >= R8_DRAIN_WAIT_MS) return 0;
    }
    if (wr(d, R8_INTSTS0, 0) != 0 ||
        wr(d, R8_INTSTS1, 0) != 0 ||
        wr(d, R8_INTSTS2, 0) != 0 ||
        wr(d, R8_BRDYSTS, 0) != 0 ||
        wr(d, R8_NRDYSTS, 0) != 0 ||
        wr(d, R8_BEMPSTS, 0) != 0)
        return 0;
    d->configured = 0;
    d->suspended = 0;
    d->ep0_tx_active = 0;
    d->ep0_zlp = 0;
    reset_bulk_pipes(d);
    return d->io_fault ? 0 : 1;
}

static int hw_host_restore(void *ctx)
{
    struct jr_r8_usb407 *d = ctx;
    if (!d || !d->host_saved) return 0;
    d->io_fault = 0;
    if (wr(d, R8_INTENB0, 0) != 0 ||
        wr(d, R8_INTENB1, 0) != 0 ||
        wr(d, R8_BRDYENB, 0) != 0 ||
        wr(d, R8_NRDYENB, 0) != 0 ||
        wr(d, R8_BEMPENB, 0) != 0)
        return 0;
    if (wr(d, R8_BRDYSTS, 0) != 0 ||
        wr(d, R8_NRDYSTS, 0) != 0 ||
        wr(d, R8_BEMPSTS, 0) != 0 ||
        wr(d, R8_INTSTS0, 0) != 0 ||
        wr(d, R8_INTSTS1, 0) != 0 ||
        wr(d, R8_INTSTS2, 0) != 0)
        return 0;
    uint16_t cfg = d->host_syscfg0;
    if ((cfg & (R8_SCKE | R8_DCFM)) != (R8_SCKE | R8_DCFM))
        cfg = (uint16_t)(R8_SCKE | R8_DCFM | R8_DRPD | R8_USBE);
    cfg = (uint16_t)(cfg & (uint16_t)~R8_DPRPU);
    if (!(cfg & R8_USBE)) cfg = (uint16_t)(cfg | R8_USBE);
    if (wr(d, R8_SYSCFG1, d->host_syscfg1) != 0 ||
        wr(d, R8_PINCFG, d->host_pincfg) != 0 ||
        wr(d, R8_DMA0CFG, d->host_dma0cfg) != 0 ||
        wr(d, R8_SYSCFG0, cfg) != 0 ||
        wr(d, R8_DCPCFG, d->host_dcpcfg) != 0 ||
        wr(d, R8_DCPMAXP, d->host_dcpmaxp) != 0 ||
        wr(d, R8_DCPCTR, d->host_dcpctr) != 0)
        return 0;
    for (unsigned pipe = 1; pipe <= 9; pipe++) {
        if (wr(d, R8_PIPESEL, (uint16_t)pipe) != 0 ||
            wr(d, R8_PIPECFG, d->host_pipecfg[pipe - 1]) != 0 ||
            wr(d, R8_PIPEBUF, d->host_pipebuf[pipe - 1]) != 0 ||
            wr(d, R8_PIPEMAXP, d->host_pipemaxp[pipe - 1]) != 0 ||
            wr(d, R8_PIPEPERI, d->host_pipeperi[pipe - 1]) != 0 ||
            wr(d, (unsigned)pipe_ctr_offset(pipe),
               d->host_pipectr[pipe - 1]) != 0)
            return 0;
    }
    if (wr(d, R8_PIPESEL, d->host_pipesel) != 0 ||
        wr(d, R8_SOFCFG, d->host_sofcfg) != 0 ||
        wr(d, R8_DVSTCTR0, d->host_dvstctr0) != 0 ||
        wr(d, R8_BRDYENB, d->host_brdyenb) != 0 ||
        wr(d, R8_NRDYENB, d->host_nrdyenb) != 0 ||
        wr(d, R8_BEMPENB, d->host_bempenb) != 0 ||
        wr(d, R8_INTENB1, d->host_intenb1) != 0 ||
        wr(d, R8_INTENB0, d->host_intenb0) != 0)
        return 0;
    uint16_t actual = rd(d, R8_SYSCFG0);
    d->configured = 0;
    d->suspended = 0;
    d->ep0_installed = 0;
    d->descriptors = NULL;
    d->ep0_handler = NULL;
    d->ep0_tx = NULL;
    d->ep0_tx_active = 0;
    d->ep0_zlp = 0;
    clear_bulk(d);
    if (d->io_fault) return 0;
    return ((actual & (R8_SCKE | R8_DCFM)) ==
            (R8_SCKE | R8_DCFM)) ? 1 : 0;
}

int jr_r8_usb407_init(struct jr_r8_usb407 *d,
                      const struct jr_r8_usb407_config *cfg)
{
    if (!d || !cfg || cfg->slot > 1 || !cfg->port0_route || !cfg->time_ms)
        return JR_R8_USB407_ERR_INPUT;
    unsigned mask = cfg->slot_mask ? cfg->slot_mask : (1u << cfg->slot);
    if ((mask & ~3u) || !(mask & (1u << cfg->slot)))
        return JR_R8_USB407_ERR_INPUT;
    if (cfg->regs) {
        if ((uintptr_t)cfg->regs & 1u) return JR_R8_USB407_ERR_INPUT;
    } else if (!cfg->read16 || !cfg->write16) {
        return JR_R8_USB407_ERR_INPUT;
    }
    if ((cfg->read16 && !cfg->write16) ||
        (!cfg->read16 && cfg->write16))
        return JR_R8_USB407_ERR_INPUT;
    clear_bytes(d, sizeof *d);
    d->cfg.ctx = cfg->ctx;
    d->cfg.regs = cfg->regs;
    d->cfg.slot = cfg->slot;
    d->cfg.slot_mask = cfg->slot_mask;
    d->cfg.port0_route = cfg->port0_route;
    d->cfg.time_ms = cfg->time_ms;
    d->cfg.read16 = cfg->read16;
    d->cfg.write16 = cfg->write16;
    d->cfg.write8 = cfg->write8;
    d->regs = cfg->regs;
    d->slot_mask = mask;
    d->ep0_maxp = R8_EP0_MAXP;
    d->hw.ctx = d;
    d->hw.read16 = hw_read16;
    d->hw.write16 = hw_write16;
    d->hw.port0_route_slot = hw_route;
    d->hw.ep0_install = hw_ep0_install;
    d->hw.pull_up = hw_pull_up;
    d->hw.drain = hw_drain;
    d->hw.host_restore = hw_host_restore;
    d->hw.slot_mask = mask;
    d->stream.ctx = d;
    d->stream.receive = stream_receive;
    d->stream.send = stream_send;
    if (!save_host_state(d)) return JR_R8_USB407_ERR_IO;
    return JR_R8_USB407_OK;
}

const struct jr_r8_board_hw *jr_r8_usb407_board_hw(struct jr_r8_usb407 *d)
{
    return d ? &d->hw : NULL;
}

const struct jr_device_stream *jr_r8_usb407_stream(struct jr_r8_usb407 *d)
{
    return d ? &d->stream : NULL;
}

int jr_r8_usb407_service(struct jr_r8_usb407 *d)
{
    if (!d || !d->ep0_installed) return JR_R8_USB407_ERR_STATE;
    d->io_fault = 0;
    int handled = 0;
    for (unsigned pass = 0; pass < 32u; pass++) {
        int did = 0;
        uint16_t status = rd(d, R8_INTSTS0);
        uint16_t enable = rd(d, R8_INTENB0);
        if ((status & R8_VBINT) && (enable & R8_VBSE)) {
            (void)wr(d, R8_INTSTS0, (uint16_t)~(uint16_t)R8_VBINT);
            int was = d->attached;
            d->attached = (rd(d, R8_INTSTS0) & R8_VBSTS) ? 1 : 0;
            if (!d->attached) {
                if (was) d->detaches++;
                reset_session_state(d);
            }
            d->events++;
            handled++;
            did = 1;
        }
        status = rd(d, R8_INTSTS0);
        if ((status & R8_DVST) && (enable & R8_DVSE)) {
            (void)wr(d, R8_INTSTS0, (uint16_t)~(uint16_t)R8_DVST);
            handle_device_state(d, status);
            d->events++;
            handled++;
            did = 1;
        }
        uint16_t bempenb = rd(d, R8_BEMPENB);
        uint16_t bempsts = (uint16_t)(rd(d, R8_BEMPSTS) & bempenb);
        if (bempsts & 1u) {
            (void)wr(d, R8_BEMPSTS, (uint16_t)~1u);
            if (d->ep0_tx_active) (void)ep0_send_next(d);
            d->events++;
            handled++;
            did = 1;
        }
        status = rd(d, R8_INTSTS0);
        if ((status & R8_CTRT) && (enable & R8_CTRE)) {
            uint16_t ctsq = (uint16_t)(status & R8_CTSQ);
            (void)wr(d, R8_INTSTS0, (uint16_t)~(uint16_t)R8_CTRT);
            int ok = 1;
            if (ctsq == R8_CS_RDDS || ctsq == R8_CS_WRDS ||
                ctsq == R8_CS_WRND)
                ok = handle_setup(d);
            else if (ctsq == R8_CS_RDSS || ctsq == R8_CS_WRSS)
                ok = ep0_control_end(d);
            else if (ctsq == R8_CS_IDST) {
                d->ep0_tx_active = 0;
                uint16_t enb = rd(d, R8_BEMPENB);
                (void)wr(d, R8_BEMPENB, (uint16_t)(enb & (uint16_t)~1u));
            }
            if (!ok) d->errors++;
            d->events++;
            handled++;
            did = 1;
        } else if ((status & R8_VALID) && (enable & R8_CTRE)) {
            if (!handle_setup(d)) d->errors++;
            d->events++;
            handled++;
            did = 1;
        }
        if (d->io_fault) return JR_R8_USB407_ERR_IO;
        if (!did) break;
    }
    return handled;
}

int jr_r8_usb407_attached(const struct jr_r8_usb407 *d)
{
    if (!d) return -1;
    struct jr_r8_usb407 *mutable = (struct jr_r8_usb407 *)(void *)d;
    uint16_t status = 0;
    if (bus_read16(mutable, R8_INTSTS0, &status) != 0) return -1;
    return (status & R8_VBSTS) ? 1 : 0;
}

int jr_r8_usb407_configured(const struct jr_r8_usb407 *d)
{
    return d && d->configured ? 1 : 0;
}
