#include "bridge407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static void copy_phone(struct rhb_phone *dst, const struct rhb_phone *src)
{
    dst->vid = src->vid;
    dst->pid = src->pid;
    dst->bus = src->bus;
    dst->address = src->address;
    dst->mux = src->mux;
    dst->config = src->config;
    for (unsigned i = 0; i < sizeof dst->serial; i++)
        dst->serial[i] = src->serial[i];
}

static struct jr_bridge407 *bridge(void *ctx)
{
    return (struct jr_bridge407 *)ctx;
}

static int cb_preflight(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops) return 0;
    return b->ops->preflight ? (b->ops->preflight(b->ops->ctx) ? 1 : 0) : 1;
}

static void *cb_usb_open(void *ctx, unsigned address, int config,
                         struct rhb_phone *phone)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->open_phone || !phone)
        return NULL;
    struct jr_bridge407_usb *u = &b->usb;
    if (u->used) return NULL;
    clear_bytes(&u->phone, sizeof u->phone);
    clear_bytes(&u->stream, sizeof u->stream);
    u->owner = b;
    u->fenced = 0;
    u->used = 1;
    int opened = b->ops->open_phone(b->ops->ctx, address, config, &u->phone,
                                    &u->stream) == 1;
    if (!opened || !u->stream.receive || !u->stream.send) {
        if (opened && b->ops->close_phone)
            b->ops->close_phone(b->ops->ctx);
        u->used = 0;
        u->fenced = 1;
        u->owner = NULL;
        return NULL;
    }
    copy_phone(phone, &u->phone);
    return u;
}

static int usb_handle(struct jr_bridge407 *b, void *handle)
{
    return b && b->active && b->ops && handle == (void *)&b->usb &&
        b->usb.used && b->usb.owner == b;
}

static int cb_usb_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                       int timeout)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!usb_handle(b, handle) || b->usb.fenced || !buf || !n ||
        timeout < 0 || !b->usb.stream.receive) return -1;
    size_t got = 0;
    int rc = b->usb.stream.receive(b->usb.stream.ctx, buf, n, timeout, &got);
    if (rc != 0 || got > n) {
        b->usb.fenced = 1;
        return -1;
    }
    return (int)got;
}

static int cb_usb_write(void *ctx, void *handle, const uint8_t *data,
                        size_t n)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!usb_handle(b, handle) || b->usb.fenced || (!data && n) ||
        !b->usb.stream.send) return 0;
    size_t done = 0;
    if (!b->usb.stream.send(b->usb.stream.ctx, data, n, &done) ||
        done != n) {
        b->usb.fenced = 1;
        return 0;
    }
    return 1;
}

static void cb_usb_close(void *ctx, void *handle)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->ops || handle != (void *)&b->usb) return;
    struct jr_bridge407_usb *u = &b->usb;
    if (!u->used) return;
    if (b->ops->close_phone) b->ops->close_phone(b->ops->ctx);
    clear_bytes(&u->stream, sizeof u->stream);
    clear_bytes(&u->phone, sizeof u->phone);
    u->used = 0;
    u->fenced = 1;
    u->owner = NULL;
}

static int cb_ncm_prepare(void *ctx, const struct rhb_phone *phone,
                          const char *name, struct rhb_ncm *out)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->ncm_prepare) return 0;
    return b->ops->ncm_prepare(b->ops->ctx, phone, name, out) ? 1 : 0;
}

static int cb_network_mac(void *ctx, const char *name, uint8_t mac[6])
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->network_mac) return 0;
    return b->ops->network_mac(b->ops->ctx, name, mac) ? 1 : 0;
}

static int cb_network_ipv6(void *ctx, const char *name, char *out,
                           size_t cap)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->network_ipv6) return 0;
    return b->ops->network_ipv6(b->ops->ctx, name, out, cap) ? 1 : 0;
}

static void *cb_mdns_start(void *ctx, const char *name, uint16_t port,
                           const char *const *records, size_t count)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->mdns_start) return NULL;
    return b->ops->mdns_start(b->ops->ctx, name, port, records, count);
}

static void cb_mdns_stop(void *ctx, void *handle)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops && b->ops->mdns_stop)
        b->ops->mdns_stop(b->ops->ctx, handle);
}

static void stop_media_pcm(struct jr_bridge407 *b)
{
    if (!b || !b->ops) return;
    if (b->media_pcm_open && b->ops->stop_pcm)
        b->ops->stop_pcm(b->ops->ctx);
    b->media_pcm_open = 0;
    b->media_rate = b->media_channels = 0;
}

static void reset_audio(struct jr_bridge407 *b)
{
    if (!b || !b->ops) return;
    if (b->audio_open && b->ops->audio_reset)
        b->ops->audio_reset(b->ops->ctx);
    b->audio_open = 0;
    b->audio_rate = b->audio_channels = 0;
}

static int cb_display_allowed(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->display_allowed) return 0;
    int ok = b->ops->display_allowed(b->ops->ctx) ? 1 : 0;
    if (ok) b->display_owned = 1;
    return ok;
}

static void cb_display_restore(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->ops) return;
    stop_media_pcm(b);
    reset_audio(b);
    if (b->display_owned) {
        if (b->ops->video_reset) b->ops->video_reset(b->ops->ctx);
        if (b->ops->video_flush) b->ops->video_flush(b->ops->ctx);
    }
    b->video_width = b->video_height = b->video_fps = 0;
    b->display_owned = 0;
    if (b->ops->display_restore)
        b->ops->display_restore(b->ops->ctx);
}

static int cb_poll(void *ctx, struct rhb_event *event, unsigned count)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->poll) return 0;
    return b->ops->poll(b->ops->ctx, event, count);
}

static void cb_state(void *ctx, unsigned state, const char *reason)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->active && b->ops && b->ops->state)
        b->ops->state(b->ops->ctx, state, reason);
}

static int cb_video_config(void *ctx, int width, int height, int fps,
                           const uint8_t *extra, size_t extra_length)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->display_owned || !b->ops ||
        !b->ops->video_config || width <= 0 || height <= 0 || fps <= 0 ||
        (!extra && extra_length)) return 0;
    if (!b->ops->video_config(b->ops->ctx, width, height, fps, extra,
                              extra_length)) return 0;
    b->video_width = (unsigned)width;
    b->video_height = (unsigned)height;
    b->video_fps = (unsigned)fps;
    return 1;
}

static int cb_video_frame(void *ctx, const uint8_t *data, size_t length)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->display_owned || !b->ops ||
        !b->ops->video_frame || !data || !length) return 0;
    if (!b->ops->video_frame(b->ops->ctx, data, length)) return 0;
    b->video_frames++;
    return 1;
}

static void cb_video_reset(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->ops) return;
    b->video_width = b->video_height = b->video_fps = 0;
    if (b->ops->video_reset) b->ops->video_reset(b->ops->ctx);
}

static void cb_video_flush(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops && b->ops->video_flush)
        b->ops->video_flush(b->ops->ctx);
}

static int cb_audio_config(void *ctx, int rate, int channels, int format)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->audio_config ||
        rate <= 0 || channels <= 0) return 0;
    reset_audio(b);
    if (!b->ops->audio_config(b->ops->ctx, rate, channels, format))
        return 0;
    b->audio_open = 1;
    b->audio_rate = (unsigned)rate;
    b->audio_channels = (unsigned)channels;
    return 1;
}

static void cb_audio_frame(void *ctx, const uint8_t *data, size_t length,
                           uint32_t timestamp)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->audio_open || !b->ops ||
        !b->ops->audio_frame || !data || !length) return;
    b->ops->audio_frame(b->ops->ctx, data, length, timestamp);
    b->audio_frames++;
}

static void cb_audio_reset(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    reset_audio(b);
}

static int cb_present_rgb565(void *ctx, const uint8_t *pixels,
                             unsigned width, unsigned height)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->display_owned || !b->ops ||
        !b->ops->present_rgb565 || !pixels || !width || !height) return 0;
    return b->ops->present_rgb565(b->ops->ctx, pixels, width, height)
        ? 1 : 0;
}

static int cb_open_pcm16(void *ctx, int rate, int channels)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->open_pcm16 ||
        rate <= 0 || channels <= 0) return 0;
    if (b->media_pcm_open) stop_media_pcm(b);
    if (!b->ops->open_pcm16(b->ops->ctx, rate, channels)) return 0;
    b->media_pcm_open = 1;
    b->media_rate = (unsigned)rate;
    b->media_channels = (unsigned)channels;
    return 1;
}

static int cb_write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                          uint32_t timestamp)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->media_pcm_open || !b->ops ||
        !b->ops->write_pcm16 || (frames && !samples)) return 0;
    if (!b->ops->write_pcm16(b->ops->ctx, samples, frames, timestamp))
        return 0;
    b->media_frames++;
    return 1;
}

static void cb_stop_pcm(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops) stop_media_pcm(b);
}

static void *net_tcp_listen(void *ctx, const char *host, uint16_t port,
                            uint16_t *bound)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.tcp_listen)
        return NULL;
    return b->ops->net.tcp_listen(b->ops->net.ctx, host, port, bound);
}

static void *net_tcp_accept(void *ctx, void *listener, int timeout)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.tcp_accept)
        return NULL;
    return b->ops->net.tcp_accept(b->ops->net.ctx, listener, timeout);
}

static int net_tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                        int timeout)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.tcp_read) return -1;
    return b->ops->net.tcp_read(b->ops->net.ctx, handle, buf, n, timeout);
}

static int net_tcp_write(void *ctx, void *handle, const uint8_t *data,
                         size_t n)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.tcp_write) return 0;
    return b->ops->net.tcp_write(b->ops->net.ctx, handle, data, n) ? 1 : 0;
}

static void net_tcp_stop(void *ctx, void *handle)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops && b->ops->net.tcp_stop)
        b->ops->net.tcp_stop(b->ops->net.ctx, handle);
}

static void net_tcp_close(void *ctx, void *handle)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops && b->ops->net.tcp_close)
        b->ops->net.tcp_close(b->ops->net.ctx, handle);
}

static void *net_udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.udp_bind)
        return NULL;
    return b->ops->net.udp_bind(b->ops->net.ctx, port, bound);
}

static int net_udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                        int timeout)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.udp_recv) return -1;
    return b->ops->net.udp_recv(b->ops->net.ctx, handle, buf, n, timeout);
}

static int net_udp_reply(void *ctx, void *handle, const uint8_t *data,
                         size_t n)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->net.udp_reply) return 0;
    return b->ops->net.udp_reply(b->ops->net.ctx, handle, data, n) ? 1 : 0;
}

static void net_udp_close(void *ctx, void *handle)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (b && b->ops && b->ops->net.udp_close)
        b->ops->net.udp_close(b->ops->net.ctx, handle);
}

static int id_protocol_major(void *ctx)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->identity.protocol_major)
        return 0;
    return b->ops->identity.protocol_major(b->ops->identity.ctx);
}

static size_t id_certificate(void *ctx, uint8_t *out, size_t cap)
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->identity.certificate)
        return 0;
    return b->ops->identity.certificate(b->ops->identity.ctx, out, cap);
}

static int id_sign_digest(void *ctx, const uint8_t digest[32],
                          uint8_t signature[64])
{
    struct jr_bridge407 *b = bridge(ctx);
    if (!b || !b->active || !b->ops || !b->ops->identity.sign_digest)
        return 0;
    return b->ops->identity.sign_digest(b->ops->identity.ctx, digest,
                                        signature) ? 1 : 0;
}

int jr_bridge407_init(struct jr_bridge407 *b,
                      const struct jr_bridge407_ops *ops)
{
    if (!b || !ops || !ops->state_dir || !ops->state_dir[0] ||
        ops->width <= 0 || ops->height <= 0 || ops->fps <= 0 ||
        !ops->open_phone || !ops->close_phone ||
        !ops->display_allowed || !ops->display_restore) return -1;
    clear_bytes(b, sizeof *b);
    b->ops = ops;
    b->active = 1;
    struct rhb_bridge_v1 *base = &b->table.base;
    base->version = 2;
    base->size = (uint32_t)sizeof b->table;
    base->ctx = b;
    base->state_dir = ops->state_dir;
    base->width = ops->width;
    base->height = ops->height;
    base->fps = ops->fps;
    base->net.ctx = b;
    base->net.tcp_listen = net_tcp_listen;
    base->net.tcp_accept = net_tcp_accept;
    base->net.tcp_read = net_tcp_read;
    base->net.tcp_write = net_tcp_write;
    base->net.tcp_stop = net_tcp_stop;
    base->net.tcp_close = net_tcp_close;
    base->net.udp_bind = net_udp_bind;
    base->net.udp_recv = net_udp_recv;
    base->net.udp_reply = net_udp_reply;
    base->net.udp_close = net_udp_close;
    base->identity.ctx = b;
    base->identity.protocol_major = id_protocol_major;
    base->identity.certificate = id_certificate;
    base->identity.sign_digest = id_sign_digest;
    base->preflight = cb_preflight;
    base->usb_open = cb_usb_open;
    base->usb_read = cb_usb_read;
    base->usb_write = cb_usb_write;
    base->usb_close = cb_usb_close;
    base->ncm_prepare = cb_ncm_prepare;
    base->network_mac = cb_network_mac;
    base->network_ipv6 = cb_network_ipv6;
    base->mdns_start = cb_mdns_start;
    base->mdns_stop = cb_mdns_stop;
    base->display_allowed = cb_display_allowed;
    base->display_restore = cb_display_restore;
    base->poll = cb_poll;
    base->state = cb_state;
    base->video_config = cb_video_config;
    base->video_frame = cb_video_frame;
    base->video_reset = cb_video_reset;
    base->video_flush = cb_video_flush;
    base->audio_config = cb_audio_config;
    base->audio_frame = cb_audio_frame;
    base->audio_reset = cb_audio_reset;
    b->table.media.ctx = b;
    b->table.media.present_rgb565 = cb_present_rgb565;
    b->table.media.open_pcm16 = cb_open_pcm16;
    b->table.media.write_pcm16 = cb_write_pcm16;
    b->table.media.stop_pcm = cb_stop_pcm;
    b->table.media.pcm_big_endian = ops->pcm_big_endian ? 1 : 0;
    return 0;
}

const struct rhb_bridge_v1 *jr_bridge407_bridge(const struct jr_bridge407 *b)
{
    return b ? &b->table.base : NULL;
}

int jr_bridge407_shutdown(struct jr_bridge407 *b)
{
    if (!b || !b->ops) return -1;
    if (!b->active) return 0;
    if (b->usb.used) cb_usb_close(b, &b->usb);
    cb_display_restore(b);
    b->active = 0;
    return 0;
}

int jr_bridge407_display_owned(const struct jr_bridge407 *b)
{
    return b && b->display_owned;
}

int jr_bridge407_audio_open(const struct jr_bridge407 *b)
{
    return b && b->audio_open;
}

int jr_bridge407_pcm_open(const struct jr_bridge407 *b)
{
    return b && b->media_pcm_open;
}

int jr_bridge407_usb_open(const struct jr_bridge407 *b)
{
    return b && b->usb.used;
}

int jr_bridge407_usb_fenced(const struct jr_bridge407 *b)
{
    return b && b->usb.fenced;
}
