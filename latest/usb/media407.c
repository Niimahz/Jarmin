#include "media407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int valid_format(int rate, int channels)
{
    return rate >= 8000 && rate <= 192000 && channels >= 1 &&
        channels <= 8;
}

static int big_endian(const struct jr_media407 *d)
{
    return d->pcm_big_endian ? 1 : 0;
}

int jr_media407_init(struct jr_media407 *d,
                     const struct jr_media407_ops *ops)
{
    if (!d || !ops || !ops->sink_open || !ops->sink_write ||
        !ops->sink_close || !ops->mic_open || !ops->mic_read ||
        !ops->mic_close || !ops->pcm_scratch || !ops->pcm_scratch_size)
        return -1;
    clear_bytes(d, sizeof *d);
    d->ops = ops;
    d->pcm_big_endian = ops->pcm_big_endian ? 1 : 0;
    d->scratch = ops->pcm_scratch;
    d->scratch_size = ops->pcm_scratch_size;
    d->active = 1;
    return 0;
}

int jr_media407_pcm_big_endian(const struct jr_media407 *d)
{
    return d && d->active ? big_endian(d) : 0;
}

int jr_media407_open_pcm16(void *ctx, int rate, int channels)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops || !valid_format(rate, channels))
        return 0;
    if (d->pcm_open) jr_media407_stop_pcm(d);
    if (!d->ops->sink_open(d->ops->ctx, rate, channels, big_endian(d)))
        return 0;
    d->pcm_open = 1;
    d->rate = (unsigned)rate;
    d->channels = (unsigned)channels;
    d->expected_ts = 0;
    d->have_ts = 0;
    return 1;
}

int jr_media407_write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                            uint32_t timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->pcm_open || !d->ops) return 0;
    if (frames == 0) return 1;
    if (!samples) return 0;
    if (frames > ((size_t)-1 >> 4)) return 0;
    size_t unit = (size_t)d->channels * 2;
    size_t bytes = frames * unit;
    if (!unit || bytes > d->scratch_size) return 0;
    int resync = 0;
    uint32_t gap = 0;
    if (d->have_ts) {
        int32_t delta = (int32_t)(timestamp - d->expected_ts);
        if (delta < 0) {
            d->rtp_late++;
            return 0;
        }
        if (delta > 0) {
            resync = 1;
            gap = (uint32_t)delta;
        }
    }
    size_t count = frames * (size_t)d->channels;
    uint8_t *p = d->scratch;
    int be = big_endian(d);
    for (size_t i = 0; i < count; i++) {
        uint16_t v = (uint16_t)samples[i];
        if (be) {
            p[i * 2] = (uint8_t)(v >> 8);
            p[i * 2 + 1] = (uint8_t)(v & 0xff);
        } else {
            p[i * 2] = (uint8_t)(v & 0xff);
            p[i * 2 + 1] = (uint8_t)(v >> 8);
        }
    }
    if (d->ops->sink_write(d->ops->ctx, p, frames, timestamp) != 1) {
        d->pcm_errors++;
        return 0;
    }
    if (resync) {
        d->rtp_gaps++;
        d->rtp_gap_frames += gap;
    }
    d->have_ts = 1;
    d->expected_ts = timestamp + (uint32_t)frames;
    d->pcm_packets++;
    d->pcm_frames += (unsigned)frames;
    return 1;
}

void jr_media407_stop_pcm(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return;
    if (d->pcm_open) d->ops->sink_close(d->ops->ctx);
    d->pcm_open = 0;
    d->rate = d->channels = 0;
    d->expected_ts = 0;
    d->have_ts = 0;
}

int jr_media407_mic_start(void *ctx, int rate, int channels,
                          uint32_t timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops || !valid_format(rate, channels))
        return 0;
    if (d->mic_open) jr_media407_mic_stop(d);
    if (!d->ops->mic_open(d->ops->ctx, rate, channels, big_endian(d))) {
        d->mic_errors++;
        return 0;
    }
    d->mic_open = 1;
    d->mic_rate = (unsigned)rate;
    d->mic_channels = (unsigned)channels;
    d->mic_ts = timestamp;
    return 1;
}

int jr_media407_mic_read(void *ctx, int16_t *samples, size_t cap_frames,
                         size_t *frames, uint32_t *timestamp)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->mic_open || !d->ops || !samples ||
        !frames || !timestamp || !cap_frames) return 0;
    *frames = 0;
    size_t got = 0;
    if (d->ops->mic_read(d->ops->ctx, (uint8_t *)samples, cap_frames,
                         &got) != 1) {
        d->mic_errors++;
        return 0;
    }
    if (got > cap_frames) {
        d->mic_errors++;
        return 0;
    }
    int be = big_endian(d);
    size_t count = got * (size_t)d->mic_channels;
    for (size_t i = 0; i < count; i++) {
        unsigned char *p = (unsigned char *)(samples + i);
        uint16_t v;
        if (be)
            v = (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
        else
            v = (uint16_t)(((uint16_t)p[1] << 8) | p[0]);
        samples[i] = (int16_t)v;
    }
    *timestamp = d->mic_ts;
    *frames = got;
    if (got) {
        d->mic_packets++;
        d->mic_frames += (unsigned)got;
        d->mic_ts += (uint32_t)got;
    }
    return 1;
}

void jr_media407_mic_stop(void *ctx)
{
    struct jr_media407 *d = ctx;
    if (!d || !d->active || !d->ops) return;
    if (d->mic_open) d->ops->mic_close(d->ops->ctx);
    d->mic_open = 0;
    d->mic_rate = d->mic_channels = 0;
    d->mic_ts = 0;
}
