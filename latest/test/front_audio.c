#include "../radio/early_usb.h"
#include "../radio/front_audio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    struct jr_front_audio audio;
    unsigned drains,resumes;
    int fail_drain;
    char json[8192];
    size_t used;
    unsigned rows;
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
    return c->fail_drain ? -1 : 0;
}

static int resume(void *ctx,uint32_t key){
    struct context *c=ctx;
    assert(key && key==c->mode.attachment);
    c->resumes++;
    return 0;
}

static const char *route_name(int route){
    switch(route){
    case JR_FRONT_WAIT:return "WAIT";
    case JR_FRONT_STOCK:return "STOCK";
    case JR_FRONT_NEGOTIATE:return "NEGOTIATE";
    case JR_FRONT_AUTH:return "AUTH";
    case JR_FRONT_CARPLAY:return "CARPLAY";
    default:return "UNKNOWN";
    }
}

static const char *returning_name(int returning){
    switch(returning){
    case JR_NORMAL:return "normal";
    case JR_DRAINING:return "draining";
    case JR_RESUMING:return "resuming";
    default:return "unknown";
    }
}

static void append_row(struct context *c,uint32_t key,int active){
    int n=snprintf(c->json+c->used,sizeof c->json-c->used,
        "%s{\"event\":%u,\"route\":\"%s\",\"key\":%u,"
        "\"output\":%s,\"microphone\":%s,\"active\":%s,\"returning\":\"%s\"}",
        c->rows?",":"",c->rows+1,route_name(c->mode.route),(unsigned)key,
        c->audio.output?"true":"false",c->audio.microphone?"true":"false",
        active?"true":"false",returning_name(c->mode.returning));
    assert(n>0 && (size_t)n<sizeof c->json-c->used);
    c->used+=(size_t)n;
    c->rows++;
}

static void observe(struct context *c,uint32_t key,int route,int active,
                    int returning){
    int state=jr_front_audio_sync(&c->audio,&c->mode,key);
    assert(state==active);
    assert(c->mode.route==route);
    assert((int)c->mode.returning==returning);
    assert(c->audio.output==active && c->audio.microphone==active);
    append_row(c,key,state);
}

static const uint8_t nonapple[18]={18,1,0,2,0,0,0,64,0x34,0x12,0x78,0x56,0,1,0,0,0,1};
static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

int main(int argc,char **argv){
    const char *path=argc>1?argv[1]:"front-audio.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct context c={0};
    jr_front_audio_init(&c.audio);
    int init=snprintf(c.json,sizeof c.json,"{\"events\":[");
    assert(init>0 && (size_t)init<sizeof c.json);
    c.used=(size_t)init;

    c.dev=nonapple;
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,43,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);
    observe(&c,43,JR_FRONT_STOCK,0,JR_NORMAL);
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);

    c.dev=apple;
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,44,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    observe(&c,44,JR_FRONT_NEGOTIATE,0,JR_NORMAL);
    assert(jr_front_service_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_AUTH);
    observe(&c,44,JR_FRONT_AUTH,0,JR_NORMAL);
    assert(jr_front_auth_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    observe(&c,44,JR_FRONT_CARPLAY,1,JR_NORMAL);
    observe(&c,44,JR_FRONT_CARPLAY,1,JR_NORMAL);
    assert(jr_manual_return_stock(&c.mode,44,drain,resume,&c)==JR_FRONT_STOCK);
    observe(&c,44,JR_FRONT_STOCK,0,JR_NORMAL);
    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);

    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,45,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    observe(&c,45,JR_FRONT_NEGOTIATE,0,JR_NORMAL);
    assert(jr_front_service_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_AUTH);
    observe(&c,45,JR_FRONT_AUTH,0,JR_NORMAL);
    assert(jr_front_auth_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    observe(&c,45,JR_FRONT_CARPLAY,1,JR_NORMAL);
    c.fail_drain=1;
    assert(jr_front_service_result(&c.mode,45,-1,drain,resume,&c)==JR_FRONT_WAIT);
    observe(&c,45,JR_FRONT_CARPLAY,0,JR_DRAINING);
    c.fail_drain=0;
    assert(jr_front_service_result(&c.mode,45,-1,drain,resume,&c)==JR_FRONT_STOCK);
    observe(&c,45,JR_FRONT_STOCK,0,JR_NORMAL);

    assert(c.audio.starts==2 && c.audio.stops==2);
    assert(c.audio.output==0 && c.audio.microphone==0 && c.audio.key==0);
    int n=snprintf(c.json+c.used,sizeof c.json-c.used,
                   "],\"starts\":%u,\"stops\":%u,\"physical\":false}",
                   c.audio.starts,c.audio.stops);
    assert(n>0 && (size_t)n<sizeof c.json-c.used);
    c.used+=(size_t)n;
    assert(strstr(c.json,"\"route\":\"CARPLAY\",\"key\":44,\"output\":true,\"microphone\":true"));
    assert(strstr(c.json,"\"returning\":\"draining\""));
    assert(strstr(c.json,"\"starts\":2,\"stops\":2"));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(c.json,1,c.used,out)==c.used);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS CarPlay audio/mic gate: events=%u starts=%u stops=%u report=%s\n",
           c.rows,c.audio.starts,c.audio.stops,path);
    return 0;
}
