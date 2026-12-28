#include "../radio/early_usb.h"
#include "../radio/front_report.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct context {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    const uint8_t *dev;
    struct jr_front_report report;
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

static int step(void *ctx,uint32_t key){
    struct context *c=ctx;
    return !key || key!=c->mode.attachment ? -1 : 0;
}

static int drain(void *ctx,uint32_t key){
    return step(ctx,key);
}

static int resume(void *ctx,uint32_t key){
    return step(ctx,key);
}

static int attach(struct context *c,uint32_t key,const uint8_t dev[18],
                  int expected){
    c->dev=dev;
    int route=jr_manual_front_changed(&c->mode,key,probe,read_ep0,
                                      send_event,c);
    assert(route==expected);
    return jr_front_report_add(&c->report,route,JR_REPORT_REASON_ATTACH,key);
}

static int detach(struct context *c,uint32_t old_key){
    int route=jr_manual_front_changed(&c->mode,0,probe,read_ep0,send_event,c);
    assert(route==JR_FRONT_STOCK);
    return jr_front_report_add(&c->report,route,
                               JR_REPORT_REASON_DISCONNECT,old_key);
}

static int service(struct context *c,int ok,int expected){
    int route=jr_front_service_result(&c->mode,c->mode.attachment,ok?0:-1,
                                      drain,resume,c);
    assert(route==expected);
    return jr_front_report_add(&c->report,route,
                               ok?JR_REPORT_REASON_SERVICE:JR_REPORT_REASON_ERROR,
                               c->mode.attachment);
}

static int auth(struct context *c,int ok,int expected){
    int route=jr_front_auth_result(&c->mode,c->mode.attachment,ok?0:-1,
                                   drain,resume,c);
    assert(route==expected);
    return jr_front_report_add(&c->report,route,
                               ok?JR_REPORT_REASON_AUTH:JR_REPORT_REASON_ERROR,
                               c->mode.attachment);
}

static const uint8_t nonapple[18]={18,1,0,2,0,0,0,64,0x34,0x12,0x78,0x56,0,1,0,0,0,1};
static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

int main(int argc,char **argv){
    const char *path=argc>1 ? argv[1] : "front-routes.json";
    if(argc>2){
        fprintf(stderr,"usage: %s [output.json]\n",argv[0]);
        return 2;
    }
    struct context c={0};
    jr_front_report_init(&c.report);

    jr_usb_button_pressed(&c.mode);
    assert(!attach(&c,43,nonapple,JR_FRONT_STOCK));
    assert(!detach(&c,43));

    jr_usb_button_pressed(&c.mode);
    assert(!attach(&c,44,apple,JR_FRONT_NEGOTIATE));
    assert(!service(&c,1,JR_FRONT_AUTH));
    assert(!auth(&c,1,JR_FRONT_CARPLAY));
    assert(!detach(&c,44));

    jr_usb_button_pressed(&c.mode);
    assert(!attach(&c,45,apple,JR_FRONT_NEGOTIATE));
    assert(!service(&c,1,JR_FRONT_AUTH));
    assert(!auth(&c,0,JR_FRONT_STOCK));
    assert(!detach(&c,45));

    static const struct {
        int route,reason;
        uint32_t key;
    } expected[]={
        {JR_FRONT_STOCK,JR_REPORT_REASON_ATTACH,43},
        {JR_FRONT_STOCK,JR_REPORT_REASON_DISCONNECT,43},
        {JR_FRONT_NEGOTIATE,JR_REPORT_REASON_ATTACH,44},
        {JR_FRONT_AUTH,JR_REPORT_REASON_SERVICE,44},
        {JR_FRONT_CARPLAY,JR_REPORT_REASON_AUTH,44},
        {JR_FRONT_STOCK,JR_REPORT_REASON_DISCONNECT,44},
        {JR_FRONT_NEGOTIATE,JR_REPORT_REASON_ATTACH,45},
        {JR_FRONT_AUTH,JR_REPORT_REASON_SERVICE,45},
        {JR_FRONT_STOCK,JR_REPORT_REASON_ERROR,45},
        {JR_FRONT_STOCK,JR_REPORT_REASON_DISCONNECT,45}
    };
    assert(c.report.events==sizeof expected/sizeof expected[0]);
    for(unsigned i=0;i<c.report.events;i++){
        assert(c.report.rows[i].event==i+1);
        assert(c.report.rows[i].route==expected[i].route);
        assert(c.report.rows[i].reason==expected[i].reason);
        assert(c.report.rows[i].key==expected[i].key);
    }
    char json[4096];
    int n=jr_front_report_json(&c.report,json,sizeof json);
    assert(n>0 && (size_t)n<sizeof json);
    assert(strstr(json,"\"route\":\"CARPLAY\",\"reason\":\"auth\",\"key\":44"));
    assert(strstr(json,"\"reason\":\"disconnect\""));
    assert(strstr(json,"\"reason\":\"error\""));
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,(size_t)n,out)==(size_t)n);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS front route report: events=%u json=%s\n",c.report.events,path);
    return 0;
}
