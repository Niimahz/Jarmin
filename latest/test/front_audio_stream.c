#include "../radio/early_usb.h"
#include "../radio/front_audio.h"
#include "../radio/front_audio_stream.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    struct jr_front_audio audio;
    struct jr_front_audio_stream stream;
    unsigned drains,resumes;
};

static int probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,
                 size_t *used){
    (void)ctx;
    return jr_garmin_front_probe(q,n,r,cap,used);
}

static int read_ep0(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,
                    size_t cap,size_t *used){
    struct context *c=ctx;
    assert(key && setup[0]==0x80 && setup[1]==6 && cap>=18);
    memcpy(d,c->dev,18);
    *used=18;
    return 0;
}

static int send_event(void *ctx,const uint8_t *p,size_t n){
    struct context *c=ctx;
    return jarmin_radio_decode(&c->remote,p,n);
}

static int drain(void *ctx,uint32_t key){
    struct context *c=ctx;
    assert(key && key==c->mode.attachment);
    c->drains++;
    return 0;
}

static int resume(void *ctx,uint32_t key){
    struct context *c=ctx;
    assert(key && key==c->mode.attachment);
    c->resumes++;
    return 0;
}

static int sync_stream(struct context *c,uint32_t key){
    int audio=jr_front_audio_sync(&c->audio,&c->mode,key);
    int stream=jr_front_audio_stream_sync(&c->stream,&c->mode,&c->audio,key);
    assert(audio==stream);
    return stream;
}

static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

int main(int argc,char **argv){
    const char *path=argc>1?argv[1]:"audio-stream.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct context c={0};
    c.dev=apple;
    jr_front_audio_init(&c.audio);
    jr_front_audio_stream_init(&c.stream);

    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,44,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(sync_stream(&c,44)==0);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_OUTPUT)==0);
    assert(c.stream.output.accepted==0);

    assert(jr_front_service_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(sync_stream(&c,44)==0);
    assert(jr_front_auth_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(sync_stream(&c,44)==1);
    assert(c.stream.active);

    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_OUTPUT)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_OUTPUT)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_OUTPUT)==1);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==0);
    assert(c.stream.microphone.underruns==1);

    /* Disconnect while one output packet is queued: flush without loss. */
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);
    assert(sync_stream(&c,44)==0);
    assert(!c.stream.active && c.stream.closes==1);
    assert(c.stream.output.accepted==2 && c.stream.output.delivered==2 &&
           c.stream.output.queued==0 && c.stream.output.flushed==1 &&
           c.stream.output.underruns==0);
    assert(c.stream.microphone.accepted==3 &&
           c.stream.microphone.delivered==3 &&
           c.stream.microphone.queued==0 && c.stream.microphone.flushed==0 &&
           c.stream.microphone.underruns==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_OUTPUT)==0);
    assert(jr_front_audio_stream_pull(&c.stream,JR_AUDIO_STREAM_OUTPUT)==-1);

    /* Return to OEM from a second CarPlay session with queued packets. */
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,45,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(sync_stream(&c,45)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_OUTPUT)==1);
    assert(jr_front_audio_stream_push(&c.stream,JR_AUDIO_STREAM_MICROPHONE)==1);
    assert(jr_manual_return_stock(&c.mode,45,drain,resume,&c)==JR_FRONT_STOCK);
    assert(sync_stream(&c,45)==0);
    assert(!c.stream.active && c.stream.closes==2);
    assert(c.stream.output.accepted==3 && c.stream.output.delivered==3 &&
           c.stream.output.queued==0 && c.stream.output.flushed==2);
    assert(c.stream.microphone.accepted==4 &&
           c.stream.microphone.delivered==4 &&
           c.stream.microphone.queued==0 && c.stream.microphone.flushed==1 &&
           c.stream.microphone.underruns==1);

    char json[2048];
    int n=snprintf(json,sizeof json,
        "{\"active\":%s,\"closes\":%u,"
        "\"channels\":{"
        "\"output\":{\"accepted\":%u,\"delivered\":%u,\"queued\":%u,"
        "\"underruns\":%u,\"flushed\":%u},"
        "\"microphone\":{\"accepted\":%u,\"delivered\":%u,\"queued\":%u,"
        "\"underruns\":%u,\"flushed\":%u}}}",
        c.stream.active?"true":"false",c.stream.closes,
        c.stream.output.accepted,c.stream.output.delivered,
        c.stream.output.queued,c.stream.output.underruns,
        c.stream.output.flushed,
        c.stream.microphone.accepted,c.stream.microphone.delivered,
        c.stream.microphone.queued,c.stream.microphone.underruns,
        c.stream.microphone.flushed);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,
        "\"output\":{\"accepted\":3,\"delivered\":3,\"queued\":0,"
        "\"underruns\":0,\"flushed\":2}"));
    assert(strstr(json,
        "\"microphone\":{\"accepted\":4,\"delivered\":4,\"queued\":0,"
        "\"underruns\":1,\"flushed\":1}"));
    assert(strstr(json,"\"active\":false,\"closes\":2"));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS CarPlay audio stream continuity: packets=%u/%u underruns=%u report=%s\n",
           c.stream.output.delivered,c.stream.microphone.delivered,
           c.stream.microphone.underruns,path);
    return 0;
}
