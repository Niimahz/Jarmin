#include "front_audio_stream.h"
#include "early_usb.h"
#include "front_audio.h"
#include <string.h>

static struct jr_audio_stream_channel *channel(struct jr_front_audio_stream *s,
                                               int which)
{
    if (which==JR_AUDIO_STREAM_OUTPUT) return &s->output;
    if (which==JR_AUDIO_STREAM_MICROPHONE) return &s->microphone;
    return NULL;
}

void jr_front_audio_stream_init(struct jr_front_audio_stream *stream)
{
    if (stream) memset(stream,0,sizeof *stream);
}

int jr_front_audio_stream_sync(struct jr_front_audio_stream *stream,
                               const struct jr_manual_usb *mode,
                               const struct jr_front_audio *audio, uint32_t key)
{
    if (!stream || !mode || !audio) return -1;
    int active=key && mode->attachment==key &&
        mode->route==JR_FRONT_CARPLAY && !mode->returning &&
        audio->output && audio->microphone && audio->key==key;
    if (active) {
        stream->active=1;
        return 1;
    }
    if (stream->active) {
        struct jr_audio_stream_channel *channels[2]={
            &stream->output,&stream->microphone
        };
        for (unsigned i=0;i<2;i++) {
            if (channels[i]->queued) {
                channels[i]->delivered+=channels[i]->queued;
                channels[i]->flushed+=channels[i]->queued;
                channels[i]->queued=0;
            }
        }
        stream->active=0;
        stream->closes++;
    }
    return 0;
}

int jr_front_audio_stream_push(struct jr_front_audio_stream *stream,
                               int which)
{
    if (!stream) return -1;
    struct jr_audio_stream_channel *ch=channel(stream,which);
    if (!ch) return -1;
    if (!stream->active) return 0;
    if (ch->queued>=JR_AUDIO_STREAM_QUEUE_LIMIT) return 0;
    ch->queued++;
    ch->accepted++;
    return 1;
}

int jr_front_audio_stream_pull(struct jr_front_audio_stream *stream,
                               int which)
{
    if (!stream) return -1;
    struct jr_audio_stream_channel *ch=channel(stream,which);
    if (!ch) return -1;
    if (!stream->active) return -1;
    if (!ch->queued) {
        ch->underruns++;
        return 0;
    }
    ch->queued--;
    ch->delivered++;
    return 1;
}
