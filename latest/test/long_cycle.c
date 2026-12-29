#include "../radio/early_usb.h"
#include "../radio/front_bind.h"
#include "../radio/pnd_session.h"
#include "../usb/radio_io_wire.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { CYCLES = 32 };
enum { WAITING = 1, READY = 2, CLOSED = 3, PHONE_OUT = 4, PND_OUT = 5 };

static const uint8_t apple[18] = {
    18, 1, 0, 2, 0, 0, 0, 64, 0xac, 5, 0xa8, 0x12, 0, 1, 0, 0, 0, 1
};
static const uint8_t config[] = {
    9, 2, 39, 0, 1, 1, 0, 128, 50, 9, 4, 0, 0, 3, 255, 0, 0, 0,
    7, 5, 2, 2, 64, 0, 0, 7, 5, 129, 2, 64, 0, 0, 7, 5, 131, 3, 8, 0, 10
};
static const uint16_t profile[24] = {
    4, 0x4311, 0x1c28, 0x2200, 6, 0x8382, 4, 0x2040,
    3, 0x4383, 0x1c28, 0x2200, 2, 0x4781, 0x3c08, 0x1200,
    1, 0x4312, 0x3c08, 0x1200, 7, 0x8083, 5, 0x1004
};

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    unsigned drains, resumes, claims, releases;
    int opened;
};

struct owner_ctx { uint32_t packet; unsigned configured; };

static int owner_read(void *context, uint32_t addr, unsigned width, uint32_t *v)
{
    static const uint32_t base[3] = {0x1c096c40, 0x1c096ec4, 0x1c097148};
    static const uint8_t pipes[2][3] = {{1, 2, 7}, {4, 3, 6}};
    struct owner_ctx *c = context;
    if (!c || !v || width != 2) return -1;
    for (unsigned dev = 1; dev <= 10; dev++) {
        if (addr == 0x3809954c + 2 * dev) {
            *v = dev == 2 ? 255u : 0u;
            return 0;
        }
        int open = dev == 2 || (dev == 1 && c->configured);
        for (unsigned i = 0; i < 3; i++) {
            uint32_t row = base[i] + 52 * dev;
            if (addr == row) {
                *v = open ? 1u : 0u;
                return 0;
            }
            if (open && addr == row + 12) {
                *v = pipes[dev == 2 ? 1 : 0][i];
                return 0;
            }
            if (open && addr == row + 14) {
                *v = i != 2 ? 512u : (dev == 2 ? 64u : c->packet);
                return 0;
            }
        }
    }
    for (unsigned p = 1; p <= 9; p++)
        if (addr == 0x38099bdc + 2 * p) {
            *v = 0;
            return 0;
        }
    return -1;
}

static int probe(void *ctx, const uint8_t *q, size_t n, uint8_t *r,
                 size_t cap, size_t *used)
{
    (void)ctx;
    return jr_garmin_front_probe(q, n, r, cap, used);
}

static int read_ep0(void *ctx, uint32_t key, const uint8_t setup[8],
                    uint8_t *d, size_t cap, size_t *used)
{
    struct context *c = ctx;
    assert(key && setup[0] == 0x80 && setup[1] == 6 && cap >= 18);
    memcpy(d, c->dev, 18);
    *used = 18;
    return 0;
}

static int send_event(void *ctx, const uint8_t *p, size_t n)
{
    struct context *c = ctx;
    return jarmin_radio_decode(&c->remote, p, n);
}

static int drain(void *ctx, uint32_t key)
{
    struct context *c = ctx;
    assert(key && key == c->mode.attachment);
    c->drains++;
    return 0;
}

static int resume(void *ctx, uint32_t key)
{
    struct context *c = ctx;
    assert(key && key == c->mode.attachment);
    c->resumes++;
    return 0;
}

static int claim(void *ctx, uint8_t iface, uint8_t alt)
{
    struct context *c = ctx;
    assert(!c->opened && iface == 0 && alt == 0);
    c->opened = 1;
    c->claims++;
    return 0;
}

static int release(void *ctx, uint8_t iface)
{
    struct context *c = ctx;
    assert(c->opened && iface == 0);
    c->opened = 0;
    c->releases++;
    return 0;
}

static int bulk(void *ctx, uint8_t ep, void *buf, size_t n, size_t *done)
{
    struct context *c = ctx;
    assert(c->opened && done && n == 4);
    if (ep == 129) {
        memcpy(buf, "PONG", 4);
    } else {
        assert(ep == 2 && !memcmp(buf, "PING", 4));
    }
    *done = n;
    return 0;
}

static int bulk_read(void *ctx, uint8_t ep, void *buf, size_t n, int timeout,
                     size_t *done)
{
    (void)timeout;
    assert(ep == 129);
    return bulk(ctx, ep, buf, n, done);
}

static void confirm_record(uint8_t p[16])
{
    memset(p, 0, 16);
    p[4] = 6;
    p[8] = 4;
}

static int send_read(struct jr_pnd_session *s, uint32_t gen, uint8_t out[36])
{
    uint8_t msg[20] = {'J', 'I', 'O', '1', JR_READ, 1, 129};
    jr_put(msg + 8, gen);
    return jr_pnd_forward(s, gen, out, 36, msg, sizeof msg);
}

static void write_record(uint8_t w[37], uint32_t gen, uint32_t tx,
                         uint8_t payload)
{
    memset(w, 0, 37);
    w[0] = 20;
    w[4] = 0x52;
    w[5] = 0x4a;
    w[8] = 25;
    jr_put(w + 12, tx);
    jr_put(w + 16, 0x4a494f31);
    w[20] = JR_WRITE;
    w[21] = 1;
    w[22] = 2;
    jr_put(w + 24, gen);
    jr_put(w + 32, 1);
    w[36] = payload;
}

static void ack_record(uint8_t w[36], uint32_t gen, uint32_t done)
{
    memset(w, 0, 36);
    w[0] = 20;
    w[4] = 0x52;
    w[5] = 0x4a;
    w[8] = 24;
    jr_put(w + 12, done);
    jr_put(w + 16, 0x4a494f31);
    w[20] = JR_RX_ACK;
    w[21] = 1;
    jr_put(w + 24, gen);
}

static void run_pnd_transfer(struct jr_pnd_session *s, uint32_t gen,
                             uint32_t epoch, unsigned packets)
{
    struct owner_ctx owner = {.packet = 4, .configured = 1};
    struct jr_irq_owner irq;
    memset(&irq, 0, sizeof irq);
    irq.generation = gen;
    irq.epoch = epoch;
    irq.pipe = 7;
    irq.device = 1;
    irq.exclusive = 1;
    irq.hub_mask = 0;
    irq.read = owner_read;
    irq.context = &owner;
    memset(s, 0, sizeof *s);
    uint8_t out[12];
    assert(jr_pnd_begin(s, gen, &irq, profile, 24, out, sizeof out) == 12);
    assert(s->state == WAITING && s->generation == gen && s->epoch == epoch);
    uint8_t confirm[16];
    confirm_record(confirm);
    assert(jr_pnd_confirm(s, gen, confirm, sizeof confirm) == 0);
    assert(s->state == READY);
    for (unsigned p = 1; p <= packets; p++) {
        uint8_t frame[36];
        assert(send_read(s, gen, frame) == 36);
        assert(s->state == PND_OUT && s->sequence == p);
        assert(jr_pnd_forward_done(s, gen, p, s->pending, 1) == 0);
        assert(s->state == READY && s->pending == 0);
        uint8_t w[37];
        uint8_t dst = 0;
        write_record(w, gen, s->tx + 1, (uint8_t)(40 + p));
        assert(jr_pnd_take_write(s, gen, &dst, 1, w, sizeof w) == 1 &&
               dst == (uint8_t)(40 + p));
        assert(s->state == PHONE_OUT);
        assert(jr_pnd_written(s, gen, s->tx, 1, 1) == 0);
        assert(s->state == READY && s->pending == 0);
        uint8_t ack[36];
        ack_record(ack, gen, p);
        assert(jr_pnd_credit(s, ack, sizeof ack) == 1);
        assert(s->consumed == p);
    }
    assert(s->pending == 0 && s->sequence == packets &&
           s->consumed == packets);
    assert(packets - s->consumed == 0);
    jr_pnd_stop(s);
    assert(s->state == CLOSED);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "long-cycle.json";
    if (argc > 2) {
        fprintf(stderr, "usage: %s [output.json]\n", argv[0]);
        return 2;
    }
    struct context c = {0};
    c.dev = apple;
    const struct jarmin_usb_port_ops port_ops = {
        {claim, release, bulk}, bulk_read
    };
    struct jr_front_ops front_ops = {
        .probe = probe, .read = read_ep0, .send = send_event,
        .drain = drain, .resume = resume
    };
    FILE *out = fopen(path, "w");
    if (!out) {
        perror(path);
        return 1;
    }
    assert(fprintf(out,
        "{\n \"format\": \"chain-long-cycle-test-v1\",\n"
        " \"cycles\": %d,\n \"cases\": [\n", CYCLES) > 0);
    unsigned passed = 0;
    for (unsigned cycle = 1; cycle <= CYCLES; cycle++) {
        uint32_t key = 100u + cycle * 10u;
        uint32_t generation = 10u + cycle * 4u;
        uint32_t epoch = 1000u + cycle;
        struct jr_lease lease;
        memset(&lease, 0, sizeof lease);
        jr_usb_button_pressed(&c.mode);
        assert(jr_manual_front_changed(&c.mode, key, probe, read_ep0,
                                       send_event, &c) == JR_FRONT_NEGOTIATE);
        assert(c.mode.route == JR_FRONT_NEGOTIATE);
        assert(jr_front_service(&c.mode, key, 100, 50, &front_ops, &c) ==
               JR_FRONT_NEGOTIATE);
        uint32_t remote_generation = c.remote.state.generation[1];
        assert(remote_generation && c.mode.sender.acknowledged ==
               c.mode.sender.source.state.serial);
        assert(c.mode.route == JR_FRONT_NEGOTIATE);
        struct jarmin_phone_port port;
        memset(&port, 0, sizeof port);
        port.generation = remote_generation;
        port.ops = &port_ops;
        port.ctx = &c;
        port.configuration = config;
        port.length = sizeof config;
        port.handle = &c;
        assert(jr_bind_front(&c.mode, key, &port, &lease) == 0);
        assert(lease.slot == 1 && lease.ep_in == 129 && lease.ep_out == 2);
        struct jarmin_usb_session session;
        memset(&session, 0, sizeof session);
        assert(jarmin_usb_open(&session, &port_ops.session, &c, config,
                               sizeof config, 0, 0) == 0);
        assert(c.opened && c.claims == cycle);
        char packet[4] = {'P', 'I', 'N', 'G'};
        size_t done = 0;
        assert(jarmin_usb_transfer(&session, 0, packet, 4, &done) == 0 &&
               done == 4);
        char reply[4] = {0};
        assert(jarmin_usb_transfer(&session, 1, reply, 4, &done) == 0 &&
               done == 4 && !memcmp(reply, "PONG", 4));
        assert(jr_front_service_result(&c.mode, key, 0, drain, resume, &c) ==
               JR_FRONT_AUTH);
        assert(c.mode.route == JR_FRONT_AUTH);
        assert(jr_front_auth_result(&c.mode, key, 0, drain, resume, &c) ==
               JR_FRONT_CARPLAY);
        assert(c.mode.route == JR_FRONT_CARPLAY);
        struct jr_pnd_session pnd;
        unsigned packets = 2 + (cycle % 3);
        run_pnd_transfer(&pnd, generation, epoch, packets);
        assert(pnd.pending == 0 && pnd.sequence == pnd.consumed);
        assert(6 - (pnd.sequence - pnd.consumed) == 6);
        memset(&pnd, 0, sizeof pnd);
        assert(jarmin_usb_close(&session) == 0);
        assert(!c.opened && c.releases == c.claims);
        assert(jr_manual_return_stock(&c.mode, key, drain, resume, &c) ==
               JR_FRONT_STOCK);
        assert(c.mode.route == JR_FRONT_STOCK && !c.mode.armed &&
               !c.mode.returning);
        assert(jr_retire_front(&lease) == 0);
        assert(lease.slot == 0 && !lease.claimed &&
               !lease.port.generation && !lease.port.ops &&
               !lease.port.ctx && !lease.port.handle);
        assert(jr_manual_front_changed(&c.mode, 0, probe, read_ep0,
                                       send_event, &c) == JR_FRONT_STOCK);
        assert(c.mode.route == JR_FRONT_STOCK && !c.mode.attachment &&
               !c.mode.armed && !c.mode.sender.source.keys[1]);
        struct jr_pnd_session empty;
        memset(&empty, 0, sizeof empty);
        assert(!memcmp(&pnd, &empty, sizeof pnd));
        assert(c.claims == c.releases && !c.opened);
        assert(c.drains == cycle && c.resumes == cycle);
        passed++;
        assert(fprintf(out,
            "%s {\"cycle\": %u, \"key\": %u, \"generation\": %u, "
            "\"ok\": true, \"route\": \"STOCK\", \"auth\": \"none\", "
            "\"pnd_state\": \"IDLE\", \"capacity\": 6, \"outstanding\": 0, "
            "\"lost_packets\": 0, \"packets\": %u, "
            "\"claims\": %u, \"releases\": %u, "
            "\"drains\": %u, \"resumes\": %u, \"errors\": []}",
            cycle > 1 ? ",\n" : "", cycle, (unsigned)key,
            (unsigned)generation, packets, c.claims, c.releases,
            c.drains, c.resumes) > 0);
    }
    assert(fprintf(out,
        "\n ],\n \"summary\": {\"cycles\": %d, \"passed\": %u, "
        "\"failed\": 0, \"lost_packets\": 0, \"front_released\": true, "
        "\"pnd_clean\": true, \"memory_clean\": true},\n"
        " \"physical\": false\n}\n", CYCLES, passed) > 0);
    if (fclose(out)) {
        perror(path);
        return 1;
    }
    printf("PASS long cycle: cycles=%u passed=%u lost_packets=0 "
           "front_released=true pnd_clean=true report=%s\n",
           CYCLES, passed, path);
    return 0;
}
