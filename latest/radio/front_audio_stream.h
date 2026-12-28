#ifndef JR_FRONT_AUDIO_STREAM_H
#define JR_FRONT_AUDIO_STREAM_H
#include <stdint.h>

struct jr_manual_usb;
struct jr_front_audio;

enum {
    JR_AUDIO_STREAM_OUTPUT=1,
    JR_AUDIO_STREAM_MICROPHONE=2
};

enum { JR_AUDIO_STREAM_QUEUE_LIMIT=8 };

struct jr_audio_stream_channel {
    unsigned accepted,delivered,queued,underruns,flushed;
};

struct jr_front_audio_stream {
    int active;
    unsigned closes;
    struct jr_audio_stream_channel output,microphone;
};

void jr_front_audio_stream_init(struct jr_front_audio_stream *);
/* Active only for the current CARPLAY attachment with both audio channels on.
 * Closing on disconnect/OEM return flushes queued packets without loss. */
int jr_front_audio_stream_sync(struct jr_front_audio_stream *,
                               const struct jr_manual_usb *,
                               const struct jr_front_audio *, uint32_t key);
int jr_front_audio_stream_push(struct jr_front_audio_stream *, int channel);
int jr_front_audio_stream_pull(struct jr_front_audio_stream *, int channel);
#endif
