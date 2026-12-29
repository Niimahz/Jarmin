#include "../usb/bridge407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct fake {
    int preflight;
    int opened, closed, open_fail;
    unsigned last_address;
    int last_config;
    int sent, received, read_fail, timeout;
    int ncm, mac, ipv6, mdns_started, mdns_stopped;
    int display_allowed, display_restore;
    int poll, state, state_value;
    int video_config, video_frame, video_reset, video_flush;
    int audio_config, audio_frame, audio_reset;
    int present, open_pcm, write_pcm, stop_pcm;
    int net_calls;
    char state_name[32];
};

static int stream_receive(void *ctx, uint8_t *buf, size_t n, int timeout,
                          size_t *used)
{
    struct fake *f = ctx;
    assert(timeout >= 0 && used);
    if (f->read_fail) return -1;
    if (f->timeout) {
        *used = 0;
        return 0;
    }
    if (n < 4) return -1;
    memcpy(buf, "PONG", 4);
    *used = 4;
    f->received++;
    return 0;
}

static int stream_send(void *ctx, const uint8_t *data, size_t n, size_t *done)
{
    struct fake *f = ctx;
    assert(done && n == 4 && !memcmp(data, "PING", 4));
    *done = n;
    f->sent++;
    return 1;
}

static int open_phone(void *ctx, unsigned address, int config,
                      struct rhb_phone *phone, struct jr_device_stream *stream)
{
    struct fake *f = ctx;
    f->opened++;
    f->last_address = address;
    f->last_config = config;
    if (f->open_fail) return 0;
    phone->vid = 0x05ac;
    phone->pid = 0x12a8;
    phone->bus = 1;
    phone->address = 2;
    phone->mux = 0;
    phone->config = 1;
    strcpy(phone->serial, "ipad-test");
    stream->ctx = f;
    stream->receive = stream_receive;
    stream->send = stream_send;
    return 1;
}

static void close_phone(void *ctx)
{
    ((struct fake *)ctx)->closed++;
}

static int preflight(void *ctx)
{
    return ((struct fake *)ctx)->preflight;
}

static void *tcp_listen(void *ctx, const char *host, uint16_t port,
                        uint16_t *bound)
{
    struct fake *f = ctx;
    (void)host;
    assert(port == 8080 && bound);
    *bound = port;
    f->net_calls++;
    return (void *)&f->net_calls;
}

static void *tcp_accept(void *ctx, void *listener, int timeout)
{
    struct fake *f = ctx;
    assert(listener == (void *)&f->net_calls && timeout == 50);
    f->net_calls++;
    return (void *)&f->opened;
}

static int tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->opened && timeout == 25 && n == 4);
    memcpy(buf, "DATA", 4);
    f->net_calls++;
    return 4;
}

static int tcp_write(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->opened && n == 4 &&
           !memcmp(data, "SEND", 4));
    f->net_calls++;
    return 1;
}

static void tcp_stop(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->opened);
    f->net_calls++;
}

static void tcp_close(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->opened);
    f->net_calls++;
}

static void *udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    struct fake *f = ctx;
    assert(port == 5353 && bound);
    *bound = port;
    f->net_calls++;
    return (void *)&f->net_calls;
}

static int udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->net_calls && n == 4 && timeout == 10);
    memcpy(buf, "UDP!", 4);
    f->net_calls++;
    return 4;
}

static int udp_reply(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->net_calls && n == 4 &&
           !memcmp(data, "ACK!", 4));
    f->net_calls++;
    return 1;
}

static void udp_close(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->net_calls);
    f->net_calls++;
}

static int protocol_major(void *ctx)
{
    (void)ctx;
    return 3;
}

static size_t certificate(void *ctx, uint8_t *out, size_t cap)
{
    (void)ctx;
    assert(out && cap >= 4);
    memcpy(out, "CERT", 4);
    return 4;
}

static int sign_digest(void *ctx, const uint8_t digest[32],
                       uint8_t signature[64])
{
    (void)ctx;
    assert(digest);
    memset(signature, 0x5a, 64);
    return 1;
}

static int ncm_prepare(void *ctx, const struct rhb_phone *phone,
                       const char *name, struct rhb_ncm *out)
{
    struct fake *f = ctx;
    assert(phone->vid == 0x05ac && name);
    strcpy(out->ifname, "ncm0");
    f->ncm++;
    return 1;
}

static int network_mac(void *ctx, const char *name, uint8_t mac[6])
{
    struct fake *f = ctx;
    assert(name);
    for (unsigned i = 0; i < 6; i++) mac[i] = (uint8_t)(i + 1);
    f->mac++;
    return 1;
}

static int network_ipv6(void *ctx, const char *name, char *out, size_t cap)
{
    struct fake *f = ctx;
    assert(name && cap >= 8);
    strcpy(out, "fe80::1");
    f->ipv6++;
    return 1;
}

static void *mdns_start(void *ctx, const char *name, uint16_t port,
                        const char *const *records, size_t count)
{
    struct fake *f = ctx;
    assert(name && port == 80 && records && count == 1);
    f->mdns_started++;
    return (void *)&f->mdns_started;
}

static void mdns_stop(void *ctx, void *handle)
{
    struct fake *f = ctx;
    assert(handle == (void *)&f->mdns_started);
    f->mdns_stopped++;
}

static int display_allowed(void *ctx)
{
    struct fake *f = ctx;
    return f->display_allowed;
}

static void display_restore(void *ctx)
{
    ((struct fake *)ctx)->display_restore++;
}

static int poll(void *ctx, struct rhb_event *event, unsigned count)
{
    struct fake *f = ctx;
    assert(count >= 1 && event);
    event[0].kind = 1;
    event[0].phase = 2;
    f->poll++;
    return 1;
}

static void state(void *ctx, unsigned value, const char *reason)
{
    struct fake *f = ctx;
    f->state++;
    f->state_value = (int)value;
    snprintf(f->state_name, sizeof f->state_name, "%s", reason ? reason : "");
}

static int video_config(void *ctx, int w, int h, int fps, const uint8_t *extra,
                        size_t length)
{
    struct fake *f = ctx;
    assert(w == 800 && h == 480 && fps == 30 && !extra && !length);
    f->video_config++;
    return 1;
}

static int video_frame(void *ctx, const uint8_t *data, size_t length)
{
    struct fake *f = ctx;
    assert(data && length == 5 && !memcmp(data, "FRAME", 5));
    f->video_frame++;
    return 1;
}

static void video_reset(void *ctx)
{
    ((struct fake *)ctx)->video_reset++;
}

static void video_flush(void *ctx)
{
    ((struct fake *)ctx)->video_flush++;
}

static int audio_config(void *ctx, int rate, int channels, int format)
{
    struct fake *f = ctx;
    assert(rate == 48000 && channels == 2 && format == 1);
    f->audio_config++;
    return 1;
}

static void audio_frame(void *ctx, const uint8_t *data, size_t length,
                        uint32_t timestamp)
{
    struct fake *f = ctx;
    assert(data && length == 4 && timestamp == 99);
    f->audio_frame++;
}

static void audio_reset(void *ctx)
{
    ((struct fake *)ctx)->audio_reset++;
}

static int present_rgb565(void *ctx, const uint8_t *pixels, unsigned w,
                          unsigned h)
{
    struct fake *f = ctx;
    assert(pixels && w == 800 && h == 480);
    f->present++;
    return 1;
}

static int open_pcm16(void *ctx, int rate, int channels)
{
    struct fake *f = ctx;
    assert(rate == 48000 && channels == 2);
    f->open_pcm++;
    return 1;
}

static int write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                       uint32_t timestamp)
{
    struct fake *f = ctx;
    assert(samples && frames == 2 && timestamp == 44);
    f->write_pcm++;
    return 1;
}

static void stop_pcm(void *ctx)
{
    ((struct fake *)ctx)->stop_pcm++;
}

static void fill_ops(struct jr_bridge407_ops *ops, struct fake *f)
{
    memset(ops, 0, sizeof *ops);
    ops->ctx = f;
    ops->state_dir = "/tmp/jarmin";
    ops->width = 800;
    ops->height = 480;
    ops->fps = 30;
    ops->open_phone = open_phone;
    ops->close_phone = close_phone;
    ops->preflight = preflight;
    ops->net.tcp_listen = tcp_listen;
    ops->net.tcp_accept = tcp_accept;
    ops->net.tcp_read = tcp_read;
    ops->net.tcp_write = tcp_write;
    ops->net.tcp_stop = tcp_stop;
    ops->net.tcp_close = tcp_close;
    ops->net.udp_bind = udp_bind;
    ops->net.udp_recv = udp_recv;
    ops->net.udp_reply = udp_reply;
    ops->net.udp_close = udp_close;
    ops->net.ctx = f;
    ops->identity.protocol_major = protocol_major;
    ops->identity.certificate = certificate;
    ops->identity.sign_digest = sign_digest;
    ops->identity.ctx = f;
    ops->present_rgb565 = present_rgb565;
    ops->open_pcm16 = open_pcm16;
    ops->write_pcm16 = write_pcm16;
    ops->stop_pcm = stop_pcm;
    ops->pcm_big_endian = 1;
    ops->ncm_prepare = ncm_prepare;
    ops->network_mac = network_mac;
    ops->network_ipv6 = network_ipv6;
    ops->mdns_start = mdns_start;
    ops->mdns_stop = mdns_stop;
    ops->display_allowed = display_allowed;
    ops->display_restore = display_restore;
    ops->poll = poll;
    ops->state = state;
    ops->video_config = video_config;
    ops->video_frame = video_frame;
    ops->video_reset = video_reset;
    ops->video_flush = video_flush;
    ops->audio_config = audio_config;
    ops->audio_frame = audio_frame;
    ops->audio_reset = audio_reset;
}

int main(void)
{
    struct fake f;
    memset(&f, 0, sizeof f);
    struct jr_bridge407_ops ops;
    fill_ops(&ops, &f);
    struct jr_bridge407 b;
    memset(&b, 0, sizeof b);
    assert(jr_bridge407_init(NULL, &ops) < 0);
    assert(jr_bridge407_init(&b, NULL) < 0);
    struct jr_bridge407_ops bad = ops;
    bad.state_dir = NULL;
    assert(jr_bridge407_init(&b, &bad) < 0);
    bad = ops;
    bad.width = 0;
    assert(jr_bridge407_init(&b, &bad) < 0);
    bad = ops;
    bad.open_phone = NULL;
    assert(jr_bridge407_init(&b, &bad) < 0);
    bad = ops;
    bad.display_allowed = NULL;
    assert(jr_bridge407_init(&b, &bad) < 0);
    assert(jr_bridge407_init(&b, &ops) == 0);
    const struct rhb_bridge_v1 *base = jr_bridge407_bridge(&b);
    assert(base == &b.table.base);
    assert(base->version == 2 &&
           base->size == (uint32_t)sizeof(struct rhb_bridge_v2));
    assert(base->ctx == &b && base->state_dir == ops.state_dir);
    assert(base->width == 800 && base->height == 480 && base->fps == 30);
    assert(base->preflight && base->usb_open && base->usb_read &&
           base->usb_write && base->usb_close && base->ncm_prepare &&
           base->network_mac && base->network_ipv6 && base->mdns_start &&
           base->mdns_stop && base->display_allowed &&
           base->display_restore && base->poll && base->state &&
           base->video_config && base->video_frame && base->video_reset &&
           base->video_flush && base->audio_config && base->audio_frame &&
           base->audio_reset);
    assert(base->net.tcp_listen && base->net.tcp_accept &&
           base->net.tcp_read && base->net.tcp_write &&
           base->net.tcp_stop && base->net.tcp_close &&
           base->net.udp_bind && base->net.udp_recv &&
           base->net.udp_reply && base->net.udp_close);
    assert(base->identity.protocol_major && base->identity.certificate &&
           base->identity.sign_digest);
    assert(b.table.media.present_rgb565 && b.table.media.open_pcm16 &&
           b.table.media.write_pcm16 && b.table.media.stop_pcm &&
           b.table.media.pcm_big_endian == 1);

    f.preflight = 1;
    assert(base->preflight(base->ctx) == 1);
    f.preflight = 0;
    assert(base->preflight(base->ctx) == 0);

    assert(base->identity.protocol_major(base->identity.ctx) == 3);
    uint8_t buf[128];
    assert(base->identity.certificate(base->identity.ctx, buf, sizeof buf)
           == 4 && !memcmp(buf, "CERT", 4));
    assert(base->identity.sign_digest(base->identity.ctx, buf, buf + 32)
           == 1 && buf[32] == 0x5a);

    uint16_t bound = 0;
    void *listener = base->net.tcp_listen(base->net.ctx, "0.0.0.0", 8080,
                                          &bound);
    assert(listener && bound == 8080);
    void *conn = base->net.tcp_accept(base->net.ctx, listener, 50);
    assert(conn);
    assert(base->net.tcp_read(base->net.ctx, conn, buf, 4, 25) == 4 &&
           !memcmp(buf, "DATA", 4));
    assert(base->net.tcp_write(base->net.ctx, conn,
                               (const uint8_t *)"SEND", 4) == 1);
    base->net.tcp_stop(base->net.ctx, conn);
    base->net.tcp_close(base->net.ctx, conn);
    void *udp = base->net.udp_bind(base->net.ctx, 5353, &bound);
    assert(udp && bound == 5353);
    assert(base->net.udp_recv(base->net.ctx, udp, buf, 4, 10) == 4 &&
           !memcmp(buf, "UDP!", 4));
    assert(base->net.udp_reply(base->net.ctx, udp,
                               (const uint8_t *)"ACK!", 4) == 1);
    base->net.udp_close(base->net.ctx, udp);
    assert(f.net_calls == 10);

    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_read(base->ctx, NULL, buf, 8, 10) == -1);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle && f.opened == 1 && f.last_address == 7 &&
           f.last_config == 1);
    assert(phone.vid == 0x05ac && phone.pid == 0x12a8 &&
           !strcmp(phone.serial, "ipad-test"));
    assert(jr_bridge407_usb_open(&b) && !jr_bridge407_usb_fenced(&b));
    assert(base->usb_open(base->ctx, 8, 1, &phone) == NULL &&
           f.opened == 1);
    assert(base->usb_write(base->ctx, handle,
                           (const uint8_t *)"PING", 4) == 1 && f.sent == 1);
    assert(base->usb_read(base->ctx, handle, buf, 8, 25) == 4 &&
           !memcmp(buf, "PONG", 4) && f.received == 1);
    f.timeout = 1;
    assert(base->usb_read(base->ctx, handle, buf, 8, 25) == 0);
    f.timeout = 0;
    f.read_fail = 1;
    assert(base->usb_read(base->ctx, handle, buf, 8, 25) == -1);
    assert(jr_bridge407_usb_fenced(&b));
    assert(base->usb_write(base->ctx, handle,
                           (const uint8_t *)"PING", 4) == 0);
    base->usb_close(base->ctx, handle);
    assert(f.closed == 1 && !jr_bridge407_usb_open(&b));
    base->usb_close(base->ctx, handle);
    assert(f.closed == 1);
    f.read_fail = 0;
    handle = base->usb_open(base->ctx, 9, 1, &phone);
    assert(handle && f.opened == 2 && !jr_bridge407_usb_fenced(&b));
    base->usb_close(base->ctx, handle);
    assert(f.closed == 2);
    f.open_fail = 1;
    assert(base->usb_open(base->ctx, 10, 1, &phone) == NULL);
    assert(!jr_bridge407_usb_open(&b) && jr_bridge407_usb_fenced(&b));
    f.open_fail = 0;

    f.display_allowed = 0;
    assert(base->display_allowed(base->ctx) == 0 &&
           !jr_bridge407_display_owned(&b));
    assert(base->video_config(base->ctx, 800, 480, 30, NULL, 0) == 0);
    assert(base->video_frame(base->ctx, (const uint8_t *)"FRAME", 5) == 0);
    assert(b.table.media.present_rgb565(b.table.media.ctx,
                                        (const uint8_t *)"RGB", 800, 480)
           == 0);
    f.display_allowed = 1;
    assert(base->display_allowed(base->ctx) == 1 &&
           jr_bridge407_display_owned(&b));
    assert(base->video_config(base->ctx, 800, 480, 30, NULL, 0) == 1 &&
           f.video_config == 1 && b.video_width == 800 &&
           b.video_height == 480 && b.video_fps == 30);
    assert(base->video_frame(base->ctx, (const uint8_t *)"FRAME", 5) == 1 &&
           f.video_frame == 1 && b.video_frames == 1);
    base->video_flush(base->ctx);
    assert(f.video_flush == 1);
    base->video_reset(base->ctx);
    assert(f.video_reset == 1 && b.video_width == 0 && b.video_fps == 0);
    assert(b.table.media.present_rgb565(b.table.media.ctx,
                                        (const uint8_t *)"RGB", 800, 480)
           == 1 && f.present == 1);

    assert(!jr_bridge407_audio_open(&b));
    base->audio_frame(base->ctx, (const uint8_t *)"PCM!", 4, 99);
    assert(f.audio_frame == 0);
    assert(base->audio_config(base->ctx, 48000, 2, 1) == 1 &&
           jr_bridge407_audio_open(&b) && b.audio_rate == 48000 &&
           b.audio_channels == 2 && f.audio_config == 1);
    base->audio_frame(base->ctx, (const uint8_t *)"PCM!", 4, 99);
    assert(f.audio_frame == 1 && b.audio_frames == 1);
    base->audio_reset(base->ctx);
    assert(!jr_bridge407_audio_open(&b) && f.audio_reset == 1);
    base->audio_frame(base->ctx, (const uint8_t *)"PCM!", 4, 99);
    assert(f.audio_frame == 1);

    const int16_t pcm[4] = {1, 2, 3, 4};
    assert(b.table.media.write_pcm16(b.table.media.ctx, pcm, 2, 44) == 0);
    assert(b.table.media.open_pcm16(b.table.media.ctx, 48000, 2) == 1 &&
           jr_bridge407_pcm_open(&b) && f.open_pcm == 1);
    assert(b.table.media.write_pcm16(b.table.media.ctx, pcm, 2, 44) == 1 &&
           f.write_pcm == 1 && b.media_frames == 1);
    b.table.media.stop_pcm(b.table.media.ctx);
    assert(!jr_bridge407_pcm_open(&b) && f.stop_pcm == 1);
    assert(b.table.media.write_pcm16(b.table.media.ctx, pcm, 2, 44) == 0);

    struct rhb_ncm ncm;
    memset(&ncm, 0, sizeof ncm);
    assert(base->ncm_prepare(base->ctx, &phone, "en0", &ncm) == 1 &&
           f.ncm == 1 && !strcmp(ncm.ifname, "ncm0"));
    uint8_t mac[6];
    assert(base->network_mac(base->ctx, "en0", mac) == 1 &&
           f.mac == 1 && mac[0] == 1 && mac[5] == 6);
    char ipv6[80];
    assert(base->network_ipv6(base->ctx, "en0", ipv6, sizeof ipv6) == 1 &&
           f.ipv6 == 1 && !strcmp(ipv6, "fe80::1"));
    const char *records[1] = {"_allplay._tcp"};
    void *mdns = base->mdns_start(base->ctx, "Jarmin", 80, records, 1);
    assert(mdns && f.mdns_started == 1);
    base->mdns_stop(base->ctx, mdns);
    assert(f.mdns_stopped == 1);
    struct rhb_event events[1];
    assert(base->poll(base->ctx, events, 1) == 1 && f.poll == 1 &&
           events[0].kind == 1 && events[0].phase == 2);
    base->state(base->ctx, 4, "carplay");
    assert(f.state == 1 && f.state_value == 4 &&
           !strcmp(f.state_name, "carplay"));

    assert(base->audio_config(base->ctx, 48000, 2, 1) == 1);
    assert(b.table.media.open_pcm16(b.table.media.ctx, 48000, 2) == 1);
    assert(base->video_config(base->ctx, 800, 480, 30, NULL, 0) == 1);
    base->display_restore(base->ctx);
    assert(!jr_bridge407_display_owned(&b) &&
           !jr_bridge407_audio_open(&b) && !jr_bridge407_pcm_open(&b));
    assert(f.display_restore == 1 && f.video_reset == 2 &&
           f.video_flush == 2 && f.audio_reset == 2 && f.stop_pcm == 2);
    assert(base->video_frame(base->ctx, (const uint8_t *)"FRAME", 5) == 0);

    f.preflight = 1;
    handle = base->usb_open(base->ctx, 2, 0, &phone);
    assert(handle);
    f.display_allowed = 1;
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->audio_config(base->ctx, 48000, 2, 1) == 1);
    assert(b.table.media.open_pcm16(b.table.media.ctx, 48000, 2) == 1);
    int closed_before = f.closed;
    assert(jr_bridge407_shutdown(&b) == 0);
    assert(f.closed == closed_before + 1);
    assert(!jr_bridge407_usb_open(&b) && !jr_bridge407_display_owned(&b) &&
           !jr_bridge407_audio_open(&b) && !jr_bridge407_pcm_open(&b));
    int restored_before = f.display_restore;
    assert(jr_bridge407_shutdown(&b) == 0);
    assert(f.display_restore == restored_before);
    assert(base->preflight(base->ctx) == 0);
    assert(base->video_config(base->ctx, 800, 480, 30, NULL, 0) == 0);
    assert(base->usb_open(base->ctx, 3, 0, &phone) == NULL);
    assert(base->identity.protocol_major(base->identity.ctx) == 0);

    puts("PASS bridge407: table ABI, USB stream fencing, display/audio ownership, "
         "net/identity forwarding and clean shutdown");
    return 0;
}
