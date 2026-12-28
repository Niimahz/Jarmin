#ifndef JR_FRONT_AUDIO_H
#define JR_FRONT_AUDIO_H
#include <stdint.h>

struct jr_manual_usb;

/* Modeled CarPlay audio path. Output and microphone channels are opened only
 * for the active CARPLAY attachment and closed safely when returning to OEM. */
struct jr_front_audio {
    int output, microphone;
    uint32_t key;
    unsigned starts, stops;
};

void jr_front_audio_init(struct jr_front_audio *);
/* Sync channels with the current front route and attachment key.
 * Returns 1 when output and microphone are active, 0 when both are closed. */
int jr_front_audio_sync(struct jr_front_audio *, const struct jr_manual_usb *,
                        uint32_t key);
#endif
