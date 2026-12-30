#include "../usb/r8_usb407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { REG_COUNT = 128, FIFO_CAP = 4096 };

struct fake {
    uint16_t reg[REG_COUNT];
    uint8_t fifo[FIFO_CAP];
    size_t fifo_len, fifo_pos;
    uint8_t in_fifo[FIFO_CAP];
    size_t in_len;
    int zlp_pending;
    uint8_t capture[8192];
    size_t capture_len;
    size_t packet_len[64];
    unsigned packets;
    unsigned pipe_sel;
    uint16_t pipe_cfg[10], pipe_buf[10], pipe_maxp[10];
    uint16_t pipe_peri[10], pipe_ctr[10];
    unsigned curpipe;
    unsigned route_slot_mask;
    uint32_t route_generation;
    int route_ok, route_calls;
    uint32_t now;
    int drain_busy_pipe;
    unsigned ccpl_calls;
    unsigned setup_writes;
    int read_fail, write_fail;
};

/* Register offsets used by the fake; kept independent from production enums so
 * the test checks the actual bus layout rather than aliases. */
enum {
    T_SYSCFG0 = 0x00, T_SYSCFG1 = 0x02, T_PINCFG = 0x0E, T_DMA0CFG = 0x10,
    T_CFIFO = 0x14, T_CFIFOSEL = 0x20, T_CFIFOCTR = 0x22,
    T_D0FIFOSEL = 0x28, T_D0FIFOCTR = 0x2A, T_D1FIFOSEL = 0x2C,
    T_D1FIFOCTR = 0x2E, T_INTENB0 = 0x30, T_INTENB1 = 0x32,
    T_BRDYENB = 0x36, T_NRDYENB = 0x38, T_BEMPENB = 0x3A,
    T_SOFCFG = 0x3C, T_INTSTS0 = 0x40, T_INTSTS1 = 0x42,
    T_INTSTS2 = 0x44, T_BRDYSTS = 0x46, T_NRDYSTS = 0x48,
    T_BEMPSTS = 0x4A, T_USBADDR = 0x50, T_USBREQ = 0x54,
    T_USBVAL = 0x56, T_USBINDX = 0x58, T_USBLENG = 0x5A,
    T_DCPCFG = 0x5C, T_DCPMAXP = 0x5E, T_DCPCTR = 0x60,
    T_PIPESEL = 0x64, T_PIPECFG = 0x68, T_PIPEBUF = 0x6A,
    T_PIPEMAXP = 0x6C, T_PIPEPERI = 0x6E, T_PIPE1CTR = 0x70,
    T_PIPE9CTR = 0x80, T_DVSTCTR0 = 0x08
};

enum {
    F_VBINT = 0x8000, F_DVST = 0x1000, F_CTRT = 0x0800,
    F_BEMP = 0x0400, F_BRDY = 0x0100, F_VBSTS = 0x0080,
    F_DVSQ = 0x0070, F_DS_CNFG = 0x0030, F_DS_DFLT = 0x0010,
    F_VALID = 0x0008, F_CTSQ = 0x0007,
    F_CS_RDDS = 1, F_CS_RDSS = 2, F_CS_WRND = 5,
    F_CFIFO_BVAL = 0x8000, F_CFIFO_BCLR = 0x4000,
    F_CFIFO_FRDY = 0x2000, F_CFIFO_DTLN = 0x0FFF,
    F_CFIFO_MBW_16 = 0x0400, F_CFIFO_CURPIPE = 0x000F,
    F_CFIFO_BIGEND = 0x0100, F_CFIFO_ISEL = 0x0020,
    F_DCP_PID = 0x0003, F_PID_NAK = 0, F_PID_BUF = 1, F_PID_STALL = 2,
    F_DCP_SQCLR = 0x0100, F_DCP_CCPL = 0x0004,
    F_PIPE_ACLRM = 0x0200, F_PIPE_SQCLR = 0x0100,
    F_PIPE_PBUSY = 0x0020, F_PIPE_DIR = 0x0010,
    F_PIPE_BULK = 0x4000, F_PIPE_DBLB = 0x0200,
    F_PIPE_SHTNAK = 0x0080,
    F_PIPE_EPNUM = 0x000F
};

static int is_status_reg(unsigned offset)
{
    return offset == T_INTSTS0 || offset == T_INTSTS1 ||
        offset == T_INTSTS2 || offset == T_BRDYSTS ||
        offset == T_NRDYSTS || offset == T_BEMPSTS;
}

static int pipe_from_ctr_offset(unsigned offset, unsigned *pipe)
{
    if (offset < T_PIPE1CTR || offset > T_PIPE9CTR || (offset & 1u))
        return 0;
    *pipe = (offset - T_PIPE1CTR) / 2u + 1u;
    return 1;
}

static void record_packet(struct fake *f, size_t length)
{
    if (f->packets < sizeof f->packet_len / sizeof f->packet_len[0])
        f->packet_len[f->packets] = length;
    f->packets++;
}

static void transmit_pipe(struct fake *f, unsigned pipe)
{
    if (f->in_len != 0) {
        size_t take = f->in_len;
        if (f->capture_len + take <= sizeof f->capture) {
            memcpy(f->capture + f->capture_len, f->in_fifo, take);
            f->capture_len += take;
        }
        f->in_len = 0;
        f->zlp_pending = 0;
        record_packet(f, take);
    } else if (f->zlp_pending) {
        f->zlp_pending = 0;
        record_packet(f, 0);
    } else {
        return;
    }
    f->reg[T_CFIFOCTR >> 1] = F_CFIFO_FRDY;
    f->reg[T_BEMPSTS >> 1] |= (uint16_t)(pipe == 0 ? 1u : (1u << pipe));
}

static int fake_read16(void *ctx, unsigned offset, uint16_t *value)
{
    struct fake *f = ctx;
    if (!f || !value || f->read_fail || (offset & 1u) || offset > 0xFEu)
        return -1;
    unsigned pipe = 0;
    if (offset == T_CFIFO) {
        uint16_t word = 0;
        if (f->fifo_pos < f->fifo_len) {
            uint8_t lo = f->fifo[f->fifo_pos++];
            uint8_t hi = 0;
            if (f->fifo_pos < f->fifo_len)
                hi = f->fifo[f->fifo_pos++];
            word = (uint16_t)(lo | ((uint16_t)hi << 8));
        }
        size_t rem = f->fifo_len - f->fifo_pos;
        uint16_t ctr = (uint16_t)(f->reg[T_CFIFOCTR >> 1] &
                                  ~(uint16_t)F_CFIFO_DTLN);
        if (rem) ctr = (uint16_t)(ctr | F_CFIFO_FRDY | rem);
        else ctr = (uint16_t)(ctr & ~F_CFIFO_FRDY);
        f->reg[T_CFIFOCTR >> 1] = ctr;
        *value = word;
        return 0;
    }
    if (offset == T_PIPECFG) {
        *value = f->pipe_cfg[f->pipe_sel];
        return 0;
    }
    if (offset == T_PIPEBUF) {
        *value = f->pipe_buf[f->pipe_sel];
        return 0;
    }
    if (offset == T_PIPEMAXP) {
        *value = f->pipe_maxp[f->pipe_sel];
        return 0;
    }
    if (offset == T_PIPEPERI) {
        *value = f->pipe_peri[f->pipe_sel];
        return 0;
    }
    if (pipe_from_ctr_offset(offset, &pipe)) {
        *value = f->pipe_ctr[pipe];
        if (f->drain_busy_pipe == (int)pipe)
            *value = (uint16_t)(*value | F_PIPE_PBUSY);
        return 0;
    }
    *value = f->reg[offset >> 1];
    if (offset == T_DCPCTR && f->drain_busy_pipe == 0)
        *value = (uint16_t)(*value | F_PIPE_PBUSY);
    return 0;
}

static int fake_write16(void *ctx, unsigned offset, uint16_t value)
{
    struct fake *f = ctx;
    if (!f || f->write_fail || (offset & 1u) || offset > 0xFEu)
        return -1;
    if (is_status_reg(offset)) {
        f->reg[offset >> 1] &= value;
        return 0;
    }
    if (offset == T_PIPESEL) {
        f->reg[offset >> 1] = value;
        f->pipe_sel = value & 7u;
        return 0;
    }
    if (offset == T_PIPECFG || offset == T_PIPEBUF ||
        offset == T_PIPEMAXP || offset == T_PIPEPERI) {
        f->reg[offset >> 1] = value;
        if (offset == T_PIPECFG) f->pipe_cfg[f->pipe_sel] = value;
        if (offset == T_PIPEBUF) f->pipe_buf[f->pipe_sel] = value;
        if (offset == T_PIPEMAXP) f->pipe_maxp[f->pipe_sel] = value;
        if (offset == T_PIPEPERI) f->pipe_peri[f->pipe_sel] = value;
        return 0;
    }
    unsigned pipe = 0;
    if (pipe_from_ctr_offset(offset, &pipe)) {
        f->pipe_ctr[pipe] = value;
        if ((value & F_DCP_PID) == F_PID_BUF && pipe == 3)
            transmit_pipe(f, 3);
        return 0;
    }
    if (offset == T_DCPCTR) {
        f->reg[offset >> 1] = value;
        if ((value & F_DCP_PID) == F_PID_BUF)
            transmit_pipe(f, 0);
        if (value & F_DCP_CCPL) f->ccpl_calls++;
        return 0;
    }
    if (offset == T_CFIFO) {
        if (f->in_len + 2 <= sizeof f->in_fifo) {
            f->in_fifo[f->in_len++] = (uint8_t)(value & 0xFFu);
            f->in_fifo[f->in_len++] = (uint8_t)(value >> 8);
        }
        return 0;
    }
    if (offset == T_CFIFOSEL) {
        f->reg[offset >> 1] = value;
        f->curpipe = value & F_CFIFO_CURPIPE;
        return 0;
    }
    if (offset == T_CFIFOCTR) {
        if (value & F_CFIFO_BCLR) {
            if (f->curpipe == 4) {
                f->fifo_pos = 0;
                f->fifo_len = 0;
            } else {
                f->in_len = 0;
                f->zlp_pending = 0;
            }
            f->reg[offset >> 1] = F_CFIFO_FRDY;
            return 0;
        }
        f->reg[offset >> 1] = value;
        if ((value & F_CFIFO_BVAL) && f->in_len == 0)
            f->zlp_pending = 1;
        return 0;
    }
    f->reg[offset >> 1] = value;
    return 0;
}

static int fake_write8(void *ctx, unsigned offset, uint8_t value)
{
    struct fake *f = ctx;
    if (!f || f->write_fail) return -1;
    if (offset == T_CFIFO + 1u) {
        if (f->in_len < sizeof f->in_fifo)
            f->in_fifo[f->in_len++] = value;
        return 0;
    }
    return -1;
}

static int fake_route(void *ctx, unsigned slot, uint32_t generation)
{
    struct fake *f = ctx;
    if (!f) return -1;
    f->route_calls++;
    if (!f->route_ok) return -1;
    return (slot <= 1 && (f->route_slot_mask & (1u << slot)) &&
            generation == f->route_generation) ? 1 : 0;
}

static uint32_t fake_time(void *ctx)
{
    struct fake *f = ctx;
    return f->now++;
}

static void fake_init(struct fake *f, unsigned route_mask, uint32_t gen)
{
    memset(f, 0, sizeof *f);
    f->reg[T_SYSCFG0 >> 1] = (uint16_t)(JR_R8_BOARD_CFG_CLOCK |
        JR_R8_BOARD_CFG_HOST | JR_R8_BOARD_CFG_PULLDOWN |
        JR_R8_BOARD_CFG_ENABLE);
    f->reg[T_SYSCFG1 >> 1] = 0x000F;
    f->reg[T_PINCFG >> 1] = 0x8000;
    f->reg[T_DMA0CFG >> 1] = 0x2004;
    f->reg[T_INTENB0 >> 1] = 0x00AA;
    f->reg[T_INTENB1 >> 1] = 0x0055;
    f->reg[T_BRDYENB >> 1] = 0x0007;
    f->reg[T_NRDYENB >> 1] = 0x0003;
    f->reg[T_BEMPENB >> 1] = 0x0005;
    f->reg[T_SOFCFG >> 1] = 0x0004;
    f->reg[T_DVSTCTR0 >> 1] = 0x0003;
    f->reg[T_DCPCFG >> 1] = 0x0011;
    f->reg[T_DCPMAXP >> 1] = 0x0042;
    f->reg[T_DCPCTR >> 1] = 0x0001;
    f->reg[T_PIPESEL >> 1] = 3;
    f->reg[T_CFIFOCTR >> 1] = F_CFIFO_FRDY;
    f->pipe_sel = 3;
    for (unsigned p = 1; p <= 9; p++) {
        f->pipe_cfg[p] = (uint16_t)(0x1000u + p);
        f->pipe_buf[p] = (uint16_t)(0x0200u + p);
        f->pipe_maxp[p] = (uint16_t)(0x0040u + p);
        f->pipe_peri[p] = (uint16_t)p;
        f->pipe_ctr[p] = (uint16_t)(0x0200u + p * 4u);
    }
    f->route_slot_mask = route_mask;
    f->route_generation = gen;
    f->route_ok = 1;
    f->drain_busy_pipe = -1;
}

static const uint8_t device_descriptor[18] = {
    18, 1, 0x00, 0x02, 0, 0, 0, 64,
    0xAC, 0x05, 0xA8, 0x12, 0, 1, 0, 0, 0, 1
};

static const uint8_t config_descriptor[32] = {
    9, 2, 32, 0, 1, 1, 0, 0x80, 50,
    9, 4, 0, 0, 2, 0xFF, 0x00, 0x00, 0,
    7, 5, 0x81, 2, 0, 0x02, 0,
    7, 5, 0x02, 2, 0, 0x02, 0
};

static uint8_t string_descriptor[72] = {
    72, 3, 0x41, 0, 0x42, 0, 0x43, 0, 0x44, 0
};

static struct jr_descriptor descriptor_entries[3] = {
    {device_descriptor, sizeof device_descriptor, 0, 0},
    {config_descriptor, sizeof config_descriptor, 0, 0},
    {string_descriptor, sizeof string_descriptor, 0x0409, 1}
};
static const struct jr_descriptor_set descriptor_set = {
    descriptor_entries, 3
};

static void fake_receive_packet(struct fake *f, unsigned pipe,
                                const uint8_t *data, size_t length)
{
    assert(length <= sizeof f->fifo);
    for (size_t i = 0; i < length; i++) f->fifo[i] = data[i];
    f->fifo_len = length;
    f->fifo_pos = 0;
    f->reg[T_CFIFOCTR >> 1] = (uint16_t)(F_CFIFO_FRDY |
                                         (length & F_CFIFO_DTLN));
    f->reg[T_BRDYSTS >> 1] |= (uint16_t)(1u << pipe);
}

static void fake_setup(struct fake *f, uint8_t type, uint8_t request,
                       uint16_t value, uint16_t index, uint16_t length,
                       uint16_t ctsq)
{
    f->reg[T_USBREQ >> 1] = (uint16_t)(type | ((uint16_t)request << 8));
    f->reg[T_USBVAL >> 1] = value;
    f->reg[T_USBINDX >> 1] = index;
    f->reg[T_USBLENG >> 1] = length;
    uint16_t status = f->reg[T_INTSTS0 >> 1];
    status = (uint16_t)((status & F_DVSQ) | F_VBSTS | F_VALID |
                        F_CTRT | (ctsq & F_CTSQ));
    f->reg[T_INTSTS0 >> 1] = status;
}

struct fixture {
    struct fake f;
    struct jr_r8_usb407 dev;
    struct jr_r8_board_device board;
    struct rhb_bridge_v1 bridge;
    struct jr_r8 role;
    struct jr_r8_usb407_config cfg;
};

static int route_always(void *ctx, unsigned slot, uint32_t generation)
{
    (void)ctx;
    (void)slot;
    (void)generation;
    return 1;
}

static uint32_t time_zero(void *ctx)
{
    (void)ctx;
    return 0;
}

static void fixture_init(struct fixture *x, unsigned slot, unsigned mask,
                         uint32_t generation)
{
    memset(x, 0, sizeof *x);
    fake_init(&x->f, mask, generation);
    x->cfg.ctx = &x->f;
    x->cfg.regs = NULL;
    x->cfg.slot = slot;
    x->cfg.slot_mask = mask;
    x->cfg.port0_route = fake_route;
    x->cfg.time_ms = fake_time;
    x->cfg.read16 = fake_read16;
    x->cfg.write16 = fake_write16;
    x->cfg.write8 = fake_write8;
    assert(jr_r8_usb407_init(&x->dev, &x->cfg) == JR_R8_USB407_OK);
    assert(jr_r8_board_init(&x->board, jr_r8_usb407_board_hw(&x->dev),
                            &x->bridge) == 0);
    x->role = (struct jr_r8){
        .ops = &x->board.board,
        .ctx = &x->board,
        .descriptors = &descriptor_set,
        .arm_ep0 = jr_r8_board_arm_ep0
    };
}

static void check_host_state_restored(struct fixture *x)
{
    assert((x->f.reg[T_SYSCFG0 >> 1] &
            (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST |
             JR_R8_BOARD_CFG_PULLDOWN | JR_R8_BOARD_CFG_ENABLE)) ==
           (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST |
            JR_R8_BOARD_CFG_PULLDOWN | JR_R8_BOARD_CFG_ENABLE));
    assert(!(x->f.reg[T_SYSCFG0 >> 1] & JR_R8_BOARD_CFG_PULLUP));
    assert(x->f.reg[T_CFIFOCTR >> 1] == F_CFIFO_FRDY);
    assert(x->f.reg[T_PIPESEL >> 1] == 3);
    assert(x->f.pipe_cfg[3] == 0x1003);
    assert(x->f.pipe_cfg[4] == 0x1004);
    assert(x->f.pipe_ctr[3] == 0x020Cu);
}

static void test_init_and_direct_registers(void)
{
    struct jr_r8_usb407 dev;
    struct jr_r8_usb407_config cfg;
    memset(&cfg, 0, sizeof cfg);
    assert(jr_r8_usb407_init(NULL, &cfg) == JR_R8_USB407_ERR_INPUT);
    assert(jr_r8_usb407_init(&dev, NULL) == JR_R8_USB407_ERR_INPUT);

    uint16_t regs[REG_COUNT];
    memset(regs, 0, sizeof regs);
    cfg.regs = (volatile uint16_t *)regs;
    cfg.slot = 0;
    cfg.port0_route = route_always;
    cfg.time_ms = time_zero;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_OK);
    assert(dev.slot_mask == 1u);
    assert(dev.hw.read16 != NULL && dev.hw.write16 != NULL);
    assert(dev.hw.port0_route_slot != NULL && dev.hw.slot_mask == 1u);
    uint16_t value = 0;
    assert(dev.hw.write16(&dev, 0x40, 0x1234) == 0);
    assert(dev.hw.read16(&dev, 0x40, &value) == 0 && value == 0x1234);
    assert(dev.hw.write16(&dev, 0x00, 0xA55A) == 0);
    assert(dev.hw.read16(&dev, 0x00, &value) == 0 && value == 0xA55A);
    assert(dev.hw.read16(&dev, 0x01, &value) < 0);
    assert(dev.hw.write16(&dev, 0x100, 0) < 0);
    assert(dev.hw.read16(&dev, 0, NULL) < 0);

    memset(&cfg, 0, sizeof cfg);
    cfg.regs = (volatile uint16_t *)regs;
    cfg.slot = 2;
    cfg.port0_route = route_always;
    cfg.time_ms = time_zero;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);

    cfg.slot = 0;
    cfg.port0_route = NULL;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    cfg.port0_route = route_always;
    cfg.time_ms = NULL;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    cfg.time_ms = time_zero;
    cfg.slot_mask = 2u;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    cfg.slot_mask = 4u;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    cfg.slot_mask = 0;
    cfg.regs = (volatile uint16_t *)(void *)((uint8_t *)regs + 1);
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    cfg.regs = NULL;
    cfg.read16 = fake_read16;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_ERR_INPUT);
    struct fake init_fake;
    fake_init(&init_fake, 1u, 7);
    cfg.ctx = &init_fake;
    cfg.write16 = fake_write16;
    assert(jr_r8_usb407_init(&dev, &cfg) == JR_R8_USB407_OK);
    assert(dev.hw.slot_mask == 1u);
}

static void test_two_port_board(void)
{
    for (unsigned slot = 0; slot < 2; slot++) {
        struct fixture x;
        fixture_init(&x, slot, 1u << slot, 7);
        struct rhb_bridge_v1 bridge;
        memset(&bridge, 0, sizeof bridge);
        struct jr_r8_board_device board;
        assert(jr_r8_board_init(&board, jr_r8_usb407_board_hw(&x.dev),
                                &bridge) == 0);
        uint16_t value = 0;
        assert(x.dev.hw.read16(&x.dev, 0, &value) == 0 && value == 0x461);
        assert(board.board.acquire(&board, slot, 7) == 0 && board.owned);
        unsigned other = slot ^ 1u;
        assert(board.board.acquire(&board, other, 7) < 0 && board.owned);
        assert(board.board.alive(&board, slot, 7) == 1);
        assert(board.board.alive(&board, other, 7) == 0);
        assert(board.board.read(&board, 0, &value) == 0 && value == 0x461);
        assert(board.board.read(&board, 0x20, &value) == 0 && value == 0);
        x.f.route_generation = 8;
        assert(board.board.alive(&board, slot, 7) == 0);
        x.f.route_generation = 7;
        assert(board.board.finish(&board) == 0 && !board.owned);
        check_host_state_restored(&x);
        assert(board.board.read(&board, 0, &value) < 0);
    }

    struct fixture x;
    fixture_init(&x, 0, 3u, 11);
    struct jr_r8_board_device board;
    assert(jr_r8_board_init(&board, jr_r8_usb407_board_hw(&x.dev),
                            &x.bridge) == 0);
    assert(board.board.acquire(&board, 0, 11) == 0);
    assert(board.board.finish(&board) == 0);
    assert(board.board.acquire(&board, 1, 11) == 0);
    assert(board.board.alive(&board, 1, 11) == 1);
    assert(board.board.finish(&board) == 0);
}

static void run_device_flow(unsigned slot)
{
    struct fixture x;
    fixture_init(&x, slot, 1u << slot, 7);
    const struct rhb_bridge_v1 *out = NULL;
    assert(jr_r8_roles.begin(&x.role, slot, 7) == 0);
    assert(x.role.owned && x.board.owned);
    uint16_t cfg = x.f.reg[T_SYSCFG0 >> 1];
    assert((cfg & (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST |
                   JR_R8_BOARD_CFG_PULLUP | JR_R8_BOARD_CFG_ENABLE)) ==
           (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_PULLUP |
            JR_R8_BOARD_CFG_ENABLE));
    assert(x.f.reg[T_DCPCFG >> 1] == 0);
    assert(x.f.reg[T_DCPMAXP >> 1] == 64);
    assert(x.f.reg[T_INTENB0 >> 1] == 0x9D00);
    assert((x.f.reg[T_CFIFOSEL >> 1] &
            (F_CFIFO_ISEL | F_CFIFO_MBW_16)) ==
           (F_CFIFO_ISEL | F_CFIFO_MBW_16));

    assert(jr_r8_roles.poll(&x.role, slot, 7, &out) == 0 && !out);
    uint16_t status = x.f.reg[T_INTSTS0 >> 1];
    x.f.reg[T_INTSTS0 >> 1] = (uint16_t)(status | F_VBSTS);
    assert(jr_r8_roles.poll(&x.role, slot, 7, &out) == 0 && !out);
    x.f.reg[T_INTSTS0 >> 1] = (uint16_t)(x.f.reg[T_INTSTS0 >> 1] |
                                         F_DS_CNFG);
    assert(jr_r8_roles.poll(&x.role, slot, 7, &out) == 1 &&
           out == &x.bridge);
    assert(jr_r8_usb407_configured(&x.dev) == 0);
    assert(jr_r8_usb407_attached(&x.dev) == 1);

    /* Bus reset and descriptor enumeration through the installed EP0. */
    x.f.reg[T_BEMPSTS >> 1] = 0;
    x.f.reg[T_BRDYSTS >> 1] = 0;
    x.f.reg[T_INTSTS0 >> 1] = (uint16_t)(F_VBSTS | F_DVST | F_DS_DFLT);
    assert(jr_r8_usb407_service(&x.dev) >= 0);
    assert(x.dev.resets == 1 && x.dev.attached == 1);
    fake_setup(&x.f, 0x80, 6, 0x0100, 0, 18, F_CS_RDDS);
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(x.f.capture_len == 18);
    assert(memcmp(x.f.capture, device_descriptor, 18) == 0);
    assert(x.dev.setups == 1);
    fake_setup(&x.f, 0x00, 5, 5, 0, 0, F_CS_WRND);
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert((x.f.reg[T_USBADDR >> 1] & 0x7Fu) == 5);
    assert(x.dev.control_ends >= 1);
    unsigned ccpl = x.f.ccpl_calls;
    fake_setup(&x.f, 0x80, 6, 0x0200, 0, 32, F_CS_RDDS);
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(x.f.capture_len == 18 + 32);
    assert(memcmp(x.f.capture + 18, config_descriptor, 32) == 0);
    fake_setup(&x.f, 0x80, 6, 0x0301, 0x0409, 200, F_CS_RDDS);
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(x.f.capture_len == 18 + 32 + 72);
    assert(memcmp(x.f.capture + 18 + 32, string_descriptor, 72) == 0);
    assert(x.f.packets >= 4 && x.f.packet_len[2] == 64 &&
           x.f.packet_len[3] == 8);
    fake_setup(&x.f, 0x00, 9, 1, 0, 0, F_CS_WRND);
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(jr_r8_usb407_configured(&x.dev) == 1);
    assert(x.f.pipe_cfg[3] == (F_PIPE_BULK | F_PIPE_DBLB | F_PIPE_DIR | 1));
    assert(x.f.pipe_cfg[4] ==
           (F_PIPE_BULK | F_PIPE_DBLB | F_PIPE_SHTNAK | 2));
    assert((x.f.pipe_maxp[3] & 0x7FF) == 512);
    assert((x.f.pipe_maxp[4] & 0x7FF) == 512);
    assert((x.f.pipe_ctr[4] & F_DCP_PID) == F_PID_BUF);
    assert(x.f.ccpl_calls > ccpl);
    /* RDSS/WRSS status stage completes. */
    uint16_t st = x.f.reg[T_INTSTS0 >> 1];
    x.f.reg[T_INTSTS0 >> 1] = (uint16_t)((st & F_DVSQ) | F_VBSTS |
                                         F_CTRT | F_CS_RDSS);
    assert(jr_r8_usb407_service(&x.dev) >= 1);

    /* Bulk receive path: odd packet, zero-length packet, timeout and detach. */
    const struct jr_device_stream *stream = jr_r8_usb407_stream(&x.dev);
    assert(stream && stream->receive && stream->send);
    uint8_t msg[7] = {1, 2, 3, 4, 5, 6, 7};
    uint8_t buf[1024];
    size_t got = 99;
    fake_receive_packet(&x.f, 4, msg, sizeof msg);
    assert(stream->receive(stream->ctx, buf, sizeof buf, 100, &got) == 0);
    assert(got == sizeof msg && memcmp(buf, msg, sizeof msg) == 0);
    assert((x.f.reg[T_CFIFOSEL >> 1] &
            (F_CFIFO_CURPIPE | F_CFIFO_MBW_16)) ==
           (4u | F_CFIFO_MBW_16));
    assert((x.f.reg[T_BRDYSTS >> 1] & (1u << 4)) == 0);
    fake_receive_packet(&x.f, 4, NULL, 0);
    got = 99;
    assert(stream->receive(stream->ctx, buf, sizeof buf, 20, &got) == 0);
    assert(got == 0);
    got = 99;
    uint32_t before = x.f.now;
    assert(stream->receive(stream->ctx, buf, sizeof buf, 20, &got) == 0);
    assert(got == 0 && x.f.now - before >= 20);

    x.f.capture_len = 0;
    x.f.packets = 0;
    uint8_t out1[9] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
    size_t sent = 0;
    assert(stream->send(stream->ctx, out1, sizeof out1, &sent) == 0);
    assert(sent == sizeof out1 && x.f.capture_len == sizeof out1 &&
           memcmp(x.f.capture, out1, sizeof out1) == 0);
    uint8_t big[1024];
    for (size_t i = 0; i < sizeof big; i++) big[i] = (uint8_t)(i * 7u);
    x.f.capture_len = 0;
    x.f.packets = 0;
    assert(stream->send(stream->ctx, big, sizeof big, &sent) == 0);
    assert(sent == sizeof big && x.f.capture_len == sizeof big &&
           memcmp(x.f.capture, big, sizeof big) == 0);
    assert(x.f.packets == 2 && x.f.packet_len[0] == 512 &&
           x.f.packet_len[1] == 512);

    x.f.reg[T_INTSTS0 >> 1] &= (uint16_t)~F_VBSTS;
    assert(stream->receive(stream->ctx, buf, sizeof buf, 10, &got) == -1);
    assert(stream->send(stream->ctx, out1, sizeof out1, &sent) == -1);
    x.f.reg[T_INTSTS0 >> 1] |= F_VBSTS;

    /* VBUS interrupt detach clears configuration and bulk endpoints. */
    x.f.reg[T_INTSTS0 >> 1] = (uint16_t)(x.f.reg[T_INTSTS0 >> 1] &
                                         ~(uint16_t)F_VBSTS);
    x.f.reg[T_INTSTS0 >> 1] |= F_VBINT;
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(x.dev.attached == 0 && x.dev.detaches == 1);
    assert(jr_r8_usb407_configured(&x.dev) == 0);
    assert(!x.dev.bulk_in.active && !x.dev.bulk_out.active);
    assert(stream->receive(stream->ctx, buf, sizeof buf, 10, &got) == -1);
    x.f.reg[T_INTSTS0 >> 1] |= F_VBSTS;
    x.f.reg[T_INTSTS0 >> 1] |= F_VBINT;
    assert(jr_r8_usb407_service(&x.dev) >= 1);
    assert(x.dev.attached == 1);

    /* Drain failure keeps ownership; retry restores stock host state. */
    x.f.drain_busy_pipe = 4;
    assert(jr_r8_roles.restore(&x.role, slot, 7) < 0);
    assert(x.role.owned && x.board.owned);
    x.f.drain_busy_pipe = -1;
    assert(jr_r8_roles.restore(&x.role, slot, 7) == 0);
    assert(!x.role.owned && !x.board.owned);
    check_host_state_restored(&x);
    assert(jr_r8_usb407_configured(&x.dev) == 0);
}

struct host_fake {
    unsigned submits, completes, quiesces;
    uint8_t setup[8];
    int phase;
    unsigned actual;
};

static struct host_fake swap_host;

static int host_submit(void *ctx, const uint8_t setup[8], uint8_t *data)
{
    (void)ctx;
    struct host_fake *h = &swap_host;
    h->submits++;
    memcpy(h->setup, setup, 8);
    if (h->phase == 0) {
        assert(setup[0] == 0xC0 && setup[1] == 0x53 && data != NULL);
        h->phase = 1;
    } else {
        assert(setup[0] == 0x40 && setup[1] == 0x51 && data == NULL);
        h->phase = 2;
    }
    return 0;
}

static int host_complete(void *ctx, unsigned *actual)
{
    (void)ctx;
    struct host_fake *h = &swap_host;
    h->completes++;
    if (!actual) return -1;
    if (h->phase == 1) {
        *actual = 4;
        h->actual = 4;
        return 1;
    }
    if (h->phase == 2) {
        *actual = 0;
        h->actual = 0;
        return 1;
    }
    return 0;
}

static int host_quiesce(void *ctx)
{
    (void)ctx;
    swap_host.quiesces++;
    return 1;
}

static void test_role_swap(unsigned slot)
{
    struct fixture x;
    fixture_init(&x, slot, 1u << slot, 9);
    memset(&swap_host, 0, sizeof swap_host);
    struct jr_host_control control = {host_submit, host_complete, host_quiesce};
    x.role.host = &control;
    const struct rhb_bridge_v1 *out = NULL;
    assert(jr_r8_roles.begin(&x.role, slot, 9) == 0);
    assert(swap_host.submits == 1 && swap_host.setup[0] == 0xC0 &&
           swap_host.setup[1] == 0x53);
    assert((x.f.reg[T_SYSCFG0 >> 1] & JR_R8_BOARD_CFG_HOST) != 0);
    assert(jr_r8_roles.poll(&x.role, slot, 9, &out) == 0 && !out);
    assert(swap_host.submits == 2 && swap_host.setup[0] == 0x40 &&
           swap_host.setup[1] == 0x51);
    assert((x.f.reg[T_SYSCFG0 >> 1] & JR_R8_BOARD_CFG_HOST) != 0);
    assert(jr_r8_roles.poll(&x.role, slot, 9, &out) == 0 && !out);
    assert(swap_host.quiesces == 0);
    assert(jr_r8_roles.poll(&x.role, slot, 9, &out) == 0 && !out);
    assert(swap_host.quiesces == 1);
    uint16_t cfg = x.f.reg[T_SYSCFG0 >> 1];
    assert((cfg & (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST |
                   JR_R8_BOARD_CFG_PULLUP | JR_R8_BOARD_CFG_ENABLE)) ==
           (JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_PULLUP |
            JR_R8_BOARD_CFG_ENABLE));
    x.f.reg[T_INTSTS0 >> 1] |= F_VBSTS | F_DS_CNFG;
    assert(jr_r8_roles.poll(&x.role, slot, 9, &out) == 0);
    assert(jr_r8_roles.poll(&x.role, slot, 9, &out) == 1 &&
           out == &x.bridge);
    assert(jr_r8_roles.restore(&x.role, slot, 9) == 0);
    assert(!x.role.owned && !x.board.owned);
    check_host_state_restored(&x);
}

int main(void)
{
    test_init_and_direct_registers();
    test_two_port_board();
    run_device_flow(0);
    run_device_flow(1);
    test_role_swap(0);
    test_role_swap(1);
    puts("PASS r8_usb407: 16-bit registers, both PORT0 slots, EP0 descriptors, "
         "pull-up, role swap, bulk stream, drain and host restore");
    return 0;
}
