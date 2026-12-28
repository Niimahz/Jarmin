#include "../radio/chain_health.h"
#include "../radio/early_usb.h"
#include "../radio/pnd_session.h"
#include "../radio/radio_io_wire.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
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

static int pnd_read(struct jr_pnd_session *s){
    uint8_t msg[20]={'J','I','O','1',JR_READ,1,129},out[36];
    jr_put(msg+8,7);
    return jr_pnd_forward(s,7,out,sizeof out,msg,sizeof msg);
}

static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

int main(int argc,char **argv){
    const char *path=argc>1?argv[1]:"chain-health.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct context c={0};
    c.dev=apple;
    struct jr_front_ops ops={.probe=probe,.read=read_ep0,.send=send_event,
                             .drain=drain,.resume=resume};

    /* Leave the front path in a recorded recovery state, then bring it back to
     * a healthy CarPlay session while retaining the last error. */
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,44,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_service(&c.mode,44,100,10,&ops,&c)==JR_FRONT_AUTH);
    assert(jr_front_service(&c.mode,44,110,10,&ops,&c)==JR_FRONT_STOCK);
    assert(c.mode.reason==JR_FRONT_REASON_AUTH_TIMEOUT);

    struct jr_pnd_session pnd={.generation=7,.epoch=11,.state=2};
    assert(pnd_read(&pnd)==36);
    assert(pnd.state==5 && pnd.sequence==1 && pnd.pending==36);
    struct jr_pnd_session bad=pnd;
    assert(jr_pnd_forward_done(&bad,7,1,35,1)<0 && bad.state==3);

    uint8_t raw_heap[0x1800+16];
    void *heap=(void *)(((uintptr_t)raw_heap+15u)&~(uintptr_t)15u);
    struct jr_chain_health health;
    jr_chain_health_init(&health);
    assert(jr_chain_health_collect(&health,&c.mode,&pnd,0,"jr_front_open",
                                   heap,0x1800)==0);
    assert(health.route==JR_FRONT_STOCK);
    assert(health.auth_state==JR_CHAIN_AUTH_NONE && !health.authenticated);
    assert(health.route_reason && !strcmp(health.route_reason,"auth-timeout"));
    assert(health.error_count==1);
    assert(!strcmp(health.errors[0].source,"front") &&
           health.errors[0].code==-1 &&
           !strcmp(health.errors[0].reason,"auth-timeout"));

    assert(jr_manual_front_changed(&c.mode,0,probe,read_ep0,send_event,&c)==JR_FRONT_STOCK);
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,45,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(jr_chain_health_collect(&health,&c.mode,&pnd,0,"jr_front_open",
                                   heap,0x1800)==0);
    assert(health.route==JR_FRONT_CARPLAY && health.key==45);
    assert(health.auth_state==JR_CHAIN_AUTH_VERIFIED &&
           health.authenticated && !health.auth_pending);
    assert(health.route_reason && !strcmp(health.route_reason,"none"));
    assert(health.pnd_state==5);
    assert(health.pnd_generation==7 && health.pnd_epoch==11 &&
           health.pnd_sequence==1 && health.pnd_consumed==0 &&
           health.pnd_tx==0 && health.pnd_pending==36);
    assert(health.startup_result==0 && health.heap_ok && health.heap_aligned &&
           health.heap_size==0x1800);
    assert(health.error_count==1);
    assert(jr_chain_health_add_error(&health,-1,"pnd","short-drain")==0);
    assert(health.error_count==2);
    assert(!strcmp(health.errors[1].source,"pnd") &&
           !strcmp(health.errors[1].reason,"short-drain"));

    char json[4096];
    int n=jr_chain_health_json(&health,json,sizeof json);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,
        "\"front\":{\"route\":\"CARPLAY\",\"key\":45,\"route_reason\":\"none\","
        "\"returning\":0,\"authentication\":{\"state\":\"verified\","
        "\"authenticated\":true,\"pending\":false}}"));
    assert(strstr(json,
        "\"pnd\":{\"state\":\"PND_OUT\",\"state_code\":5,\"generation\":7,"
        "\"epoch\":11,\"sequence\":1,\"consumed\":0,\"tx\":0,"
        "\"pending\":36,\"irq_packet\":0}"));
    assert(strstr(json,
        "\"startup\":{\"result\":0,\"stage\":\"jr_front_open\"}"));
    assert(strstr(json,"\"heap\":{\"address\":\"0x"));
    assert(strstr(json,"\"size\":6144,\"aligned\":true,\"ok\":true}"));
    assert(strstr(json,
        "\"last_errors\":[{\"source\":\"front\",\"code\":-1,"
        "\"reason\":\"auth-timeout\"},{\"source\":\"pnd\",\"code\":-1,"
        "\"reason\":\"short-drain\"}]"));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS unified chain health report: route/auth/PND/heap/errors -> %s\n",
           path);
    return 0;
}
