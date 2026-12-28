#include "../radio/early_usb.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Recorder entry for the front USB session replay format. The front path runs
 * with live probe/EP0 callbacks; every packet actually returned by those
 * callbacks and every key/service/auth/return event is written to the output
 * file so replay_front can reproduce the route decisions without hardware. */
struct recorder {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    FILE *out;
    char pending[4096];
    size_t pending_len;
    unsigned checks;
};

static int queue_packet(struct recorder *c,const char *kind,
                        const uint8_t *p,size_t n){
    static const char hexd[]="0123456789abcdef";
    char hex[128];
    if(n*2>=sizeof hex)return -1;
    for(size_t i=0;i<n;i++){
        hex[2*i]=hexd[p[i]>>4];
        hex[2*i+1]=hexd[p[i]&15];
    }
    hex[2*n]='\0';
    int k=snprintf(c->pending+c->pending_len,sizeof c->pending-c->pending_len,
                   "packet %s %s\n",kind,hex);
    if(k<0||(size_t)k>=sizeof c->pending-c->pending_len)return -1;
    c->pending_len+=(size_t)k;
    return 0;
}

static int flush_pending(struct recorder *c){
    if(c->pending_len&&fwrite(c->pending,1,c->pending_len,c->out)!=c->pending_len)
        return -1;
    c->pending_len=0;
    return 0;
}

static int record_probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,
                        size_t cap,size_t *used){
    struct recorder *c=ctx;
    if(jr_garmin_front_probe(q,n,r,cap,used))return -1;
    return queue_packet(c,"probe",r,*used);
}

static int record_read(void *ctx,uint32_t key,const uint8_t setup[8],
                       uint8_t *d,size_t cap,size_t *used){
    struct recorder *c=ctx;
    if(!c||!key||!setup||!d||!used||cap<18)return -1;
    if(setup[0]!=0x80||setup[1]!=6)return -1;
    memcpy(d,c->dev,18);
    *used=18;
    return queue_packet(c,"desc",d,18);
}

static int record_send_event(void *ctx,const uint8_t *p,size_t n){
    struct recorder *c=ctx;
    return jarmin_radio_decode(&c->remote,p,n);
}

static int record_step(void *ctx,uint32_t key){
    struct recorder *c=ctx;
    if(!c||!key||key!=c->mode.attachment)return -1;
    return 0;
}

static int record_drain(void *ctx,uint32_t key){
    return record_step(ctx,key);
}

static int record_resume(void *ctx,uint32_t key){
    return record_step(ctx,key);
}

static const char *route_name(int route){
    switch(route){
    case JR_FRONT_WAIT:return "WAIT";
    case JR_FRONT_STOCK:return "STOCK";
    case JR_FRONT_NEGOTIATE:return "NEGOTIATE";
    case JR_FRONT_AUTH:return "AUTH";
    case JR_FRONT_CARPLAY:return "CARPLAY";
    default:return NULL;
    }
}

static int emit_result(struct recorder *c,const char *cmd,int route,int expected){
    const char *name=route_name(route);
    if(!name||route!=expected){
        fprintf(stderr,"%s: route %d expected %d\n",cmd,route,expected);
        return -1;
    }
    if(flush_pending(c))return -1;
    if(fprintf(c->out,"%s\n",cmd)<0)return -1;
    if(fprintf(c->out,"expect %s\n",name)<0)return -1;
    c->checks++;
    return 0;
}

static int emit_button(struct recorder *c){
    jr_usb_button_pressed(&c->mode);
    return fputs("button\n",c->out)<0?-1:0;
}

static int emit_key(struct recorder *c,uint32_t key,int expected){
    char cmd[64];
    if(snprintf(cmd,sizeof cmd,"key %u",(unsigned)key)<0)return -1;
    c->pending_len=0;
    int route=jr_manual_front_changed(&c->mode,key,record_probe,record_read,
                                      record_send_event,c);
    return emit_result(c,cmd,route,expected);
}

static int emit_service(struct recorder *c,int ok,int expected){
    const char *cmd=ok?"service ok":"service fail";
    int route=jr_front_service_result(&c->mode,c->mode.attachment,
        ok?0:-1,record_drain,record_resume,c);
    return emit_result(c,cmd,route,expected);
}

static int emit_auth(struct recorder *c,int ok,int expected){
    const char *cmd=ok?"auth ok":"auth fail";
    int route=jr_front_auth_result(&c->mode,c->mode.attachment,
        ok?0:-1,record_drain,record_resume,c);
    return emit_result(c,cmd,route,expected);
}

static int emit_return(struct recorder *c,int expected){
    int route=jr_manual_return_stock(&c->mode,c->mode.attachment,
                                     record_drain,record_resume,c);
    return emit_result(c,"return",route,expected);
}

static const uint8_t nonapple[18]={18,1,0,2,0,0,0,64,0x34,0x12,0x78,0x56,0,1,0,0,0,1};
static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

static int run_session(struct recorder *c){
    c->dev=nonapple;
    if(emit_button(c))return -1;
    if(emit_key(c,43,JR_FRONT_STOCK))return -1;
    if(emit_key(c,0,JR_FRONT_STOCK))return -1;

    c->dev=apple;
    if(emit_button(c))return -1;
    if(emit_key(c,44,JR_FRONT_NEGOTIATE))return -1;
    if(emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(emit_auth(c,1,JR_FRONT_CARPLAY))return -1;
    if(emit_return(c,JR_FRONT_STOCK))return -1;
    if(emit_key(c,0,JR_FRONT_STOCK))return -1;

    if(emit_button(c))return -1;
    if(emit_key(c,45,JR_FRONT_NEGOTIATE))return -1;
    if(emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(emit_auth(c,0,JR_FRONT_STOCK))return -1;
    if(emit_key(c,0,JR_FRONT_STOCK))return -1;

    if(emit_button(c))return -1;
    if(emit_key(c,46,JR_FRONT_NEGOTIATE))return -1;
    if(emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(emit_key(c,0,JR_FRONT_STOCK))return -1;
    return 0;
}

int main(int argc,char **argv){
    if(argc!=2){
        fprintf(stderr,"usage: %s <output.replay>\n",argv[0]);
        return 2;
    }
    FILE *out=fopen(argv[1],"w");
    if(!out){perror(argv[1]);return 1;}
    struct recorder c={0};
    c.out=out;
    fputs("# Recorded front USB session (text recording v1).\n",out);
    if(run_session(&c)||flush_pending(&c)||fclose(out)){
        fprintf(stderr,"recording failed\n");
        return 1;
    }
    printf("PASS recorded front session: checks=%u to %s\n",c.checks,argv[1]);
    return 0;
}
