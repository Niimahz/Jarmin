#include "../radio/chain_health.h"
#include "../radio/chain_recover.h"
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
    const char *path=argc>1?argv[1]:"chain-recovery.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct context c={0};
    c.dev=apple;
    struct jr_lease lease={0};
    struct jr_pnd_session pnd={.generation=7,.epoch=11,.state=2};
    assert(pnd_read(&pnd)==36 && pnd.state==5);

    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,44,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&c.mode,44,0,drain,resume,&c)==JR_FRONT_CARPLAY);

    uint8_t raw_heap[0x1800+16];
    void *heap=(void *)(((uintptr_t)raw_heap+15u)&~(uintptr_t)15u);
    struct jr_chain_health health;
    jr_chain_health_init(&health);
    assert(jr_chain_health_collect(&health,&c.mode,&pnd,0,"jr_front_open",
                                   heap,0x1800)==0);

    /* A healthy chain needs no recovery action. */
    assert(jr_chain_recover(&health,&c.mode,&lease,&pnd,drain,resume,&c)==0);
    assert(health.recovery_count==0);
    assert(c.mode.route==JR_FRONT_CARPLAY && pnd.state==5);

    /* Unhealthy route snapshot returns front to OEM and resets it. */
    health.route=JR_FRONT_WAIT;
    assert(jr_chain_recover(&health,&c.mode,&lease,&pnd,drain,resume,&c)==0);
    assert(c.mode.route==JR_FRONT_STOCK && !c.mode.attachment);
    assert(health.recovery_count==2);
    assert(!strcmp(health.recoveries[0].action,"return-oem") &&
           !strcmp(health.recoveries[0].reason,"route-unhealthy"));
    assert(!strcmp(health.recoveries[1].action,"reset-front"));
    assert(health.route==JR_FRONT_STOCK && health.auth_state==JR_CHAIN_AUTH_NONE);

    /* Bring the front back to CarPlay, then corrupt auth health and close the
     * PND session: both must be recovered automatically. */
    jr_usb_button_pressed(&c.mode);
    assert(jr_manual_front_changed(&c.mode,45,probe,read_ep0,send_event,&c)==JR_FRONT_NEGOTIATE);
    assert(jr_front_service_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_AUTH);
    assert(jr_front_auth_result(&c.mode,45,0,drain,resume,&c)==JR_FRONT_CARPLAY);
    assert(jr_chain_health_collect(&health,&c.mode,&pnd,0,"jr_front_open",
                                   heap,0x1800)==0);
    health.auth_state=JR_CHAIN_AUTH_PENDING;
    health.authenticated=0;
    health.auth_pending=1;
    jr_pnd_stop(&pnd);
    health.pnd_state=3;
    assert(jr_chain_recover(&health,&c.mode,&lease,&pnd,drain,resume,&c)==0);
    assert(c.mode.route==JR_FRONT_STOCK && !c.mode.attachment);
    assert(pnd.state==0 && pnd.generation==0 && pnd.pending==0);
    assert(health.recovery_count==5);
    assert(!strcmp(health.recoveries[2].action,"return-oem") &&
           !strcmp(health.recoveries[2].reason,"auth-unhealthy"));
    assert(!strcmp(health.recoveries[3].action,"reset-front"));
    assert(!strcmp(health.recoveries[4].target,"pnd") &&
           !strcmp(health.recoveries[4].action,"clear-session") &&
           !strcmp(health.recoveries[4].reason,"pnd-unhealthy"));
    assert(health.route==JR_FRONT_STOCK &&
           health.auth_state==JR_CHAIN_AUTH_NONE &&
           health.pnd_state==0);

    char json[4096];
    int n=jr_chain_health_json(&health,json,sizeof json);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,
        "\"event\":1,\"target\":\"front\",\"action\":\"return-oem\","
        "\"reason\":\"route-unhealthy\""));
    assert(strstr(json,
        "\"event\":3,\"target\":\"front\",\"action\":\"return-oem\","
        "\"reason\":\"auth-unhealthy\""));
    assert(strstr(json,
        "\"event\":5,\"target\":\"pnd\",\"action\":\"clear-session\","
        "\"reason\":\"pnd-unhealthy\""));
    assert(strstr(json,"\"pnd\":{\"state\":\"IDLE\",\"state_code\":0"));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS automatic chain recovery: actions=%u report=%s\n",
           health.recovery_count,path);
    return 0;
}
