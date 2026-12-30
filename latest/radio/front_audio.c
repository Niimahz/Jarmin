#include "front_audio.h"
#include "early_usb.h"

void jr_front_audio_init(struct jr_front_audio *audio)
{
    if (!audio) return;
    audio->output=audio->microphone=0;
    audio->key=0;
    audio->starts=audio->stops=0;
}

int jr_front_audio_sync(struct jr_front_audio *audio,
                        const struct jr_manual_usb *mode, uint32_t key)
{
    if (!audio || !mode) return -1;
    unsigned slot=mode->dashboard ? 0u : 1u;
    int active=key && mode->attachment==key &&
        mode->route==JR_FRONT_CARPLAY && !mode->returning &&
        mode->armed && mode->sender.source.keys[slot]==key &&
        mode->sender.source.state.generation[slot] &&
        mode->sender.acknowledged==mode->sender.source.state.serial;
    if (active) {
        if (audio->output && audio->microphone && audio->key==key) return 1;
        if (audio->output || audio->microphone) audio->stops++;
        audio->output=audio->microphone=1;
        audio->key=key;
        audio->starts++;
        return 1;
    }
    if (audio->output || audio->microphone) {
        audio->output=audio->microphone=0;
        audio->key=0;
        audio->stops++;
    }
    return 0;
}
