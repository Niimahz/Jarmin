#include "../radio/early_usb.h"
#include "../radio/pnd_session.h"
#include "../radio/radio_io_wire.h"
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct owner_ctx { uint32_t packet; unsigned configured; };

struct replay {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    struct jr_pnd_session pnd;
    struct jr_irq_owner owner;
    struct owner_ctx octx;
    uint8_t pnd_wire[36];
    uint8_t probes[32][64];
    size_t probe_len[32];
    unsigned probe_head,probe_tail;
    uint8_t descs[32][32];
    size_t desc_len[32];
    unsigned desc_head,desc_tail;
    int last_route;
    uint32_t last_time;
    unsigned checks;
    int fail_next_probe;
    const char *fault_cause;
    const char *pnd_fault_cause;
};

struct timeline_row {
    uint32_t time_ms;
    unsigned event;
    const char *domain,*action;
    int result,route;
    uint32_t key;
    int pnd_state;
    uint32_t pnd_sequence,pnd_consumed,pnd_pending;
    int capacity;
};

struct fault_row {
    uint32_t time_ms;
    unsigned event;
    const char *kind,*reason;
    int result;
};

struct recovery_row {
    uint32_t time_ms;
    unsigned event;
    const char *action,*cause;
    int result;
};

static struct timeline_row timeline[128];
static unsigned timeline_count;
static struct fault_row faults[64];
static unsigned fault_count;
static struct recovery_row recoveries[64];
static unsigned recovery_count;

static const uint16_t profile[24]={
    4,0x4311,0x1c28,0x2200, 6,0x8382,4,0x2040,
    3,0x4383,0x1c28,0x2200, 2,0x4781,0x3c08,0x1200, 1,0x4312,0x3c08,0x1200,
    7,0x8083,5, 0x1004
};

static int owner_read(void *context,uint32_t addr,unsigned width,uint32_t *v){
    static const uint32_t base[3]={0x1c096c40,0x1c096ec4,0x1c097148};
    static const uint8_t pipes[2][3]={{1,2,7},{4,3,6}};
    struct owner_ctx *c=context;
    if(!c||!v||width!=2)return -1;
    for(unsigned dev=1;dev<=10;dev++){
        if(addr==0x3809954c+2*dev){*v=dev==2?255u:0u;return 0;}
        int open=dev==2||(dev==1&&c->configured);
        for(unsigned i=0;i<3;i++){
            uint32_t row=base[i]+52*dev;
            if(addr==row){*v=open?1u:0u;return 0;}
            if(open&&addr==row+12){*v=pipes[dev==2?1:0][i];return 0;}
            if(open&&addr==row+14){*v=i!=2?512u:(dev==2?64u:c->packet);return 0;}
        }
    }
    for(unsigned p=1;p<=9;p++)
        if(addr==0x38099bdc+2*p){*v=0;return 0;}
    return -1;
}

static int nibble(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}

static int decode_hex(const char *s,uint8_t *out,size_t cap){
    size_t n=strlen(s);
    if(!n||(n&1)||n/2>cap)return -1;
    for(size_t i=0;i<n;i+=2){
        int a=nibble(s[i]),b=nibble(s[i+1]);
        if(a<0||b<0)return -1;
        out[i/2]=(uint8_t)(a<<4|b);
    }
    return (int)(n/2);
}

static int replay_probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,
                        size_t cap,size_t *used){
    struct replay *c=ctx;
    if(!c||!q||!r||!used)return -1;
    *used=0;
    if(c->fail_next_probe){
        c->fail_next_probe=0;
        return -1;
    }
    if(c->probe_head>=c->probe_tail)return -1;
    size_t len=c->probe_len[c->probe_head];
    if(n==JR_ATTACH_BYTES && len!=JR_SETUP_REPLY_BYTES)return -1;
    if(n==JR_PROBE_BYTES && len!=JR_DECISION_BYTES)return -1;
    if(n!=JR_ATTACH_BYTES&&n!=JR_PROBE_BYTES)return -1;
    if(len>cap)return -1;
    memcpy(r,c->probes[c->probe_head++],len);
    *used=len;
    return 0;
}

static int replay_read(void *ctx,uint32_t key,const uint8_t setup[8],
                       uint8_t *d,size_t cap,size_t *used){
    struct replay *c=ctx;
    if(!c||!key||!setup||!d||!used)return -1;
    *used=0;
    if(setup[0]!=0x80||setup[1]!=6)return -1;
    if(c->desc_head>=c->desc_tail)return -1;
    size_t len=c->desc_len[c->desc_head];
    if(len!=18||len>cap)return -1;
    memcpy(d,c->descs[c->desc_head++],len);
    *used=len;
    return 0;
}

static int send_event(void *ctx,const uint8_t *p,size_t n){
    struct replay *c=ctx;
    if(jarmin_radio_decode(&c->remote,p,n))return -1;
    return 0;
}

static int replay_drain(void *ctx,uint32_t key){
    struct replay *c=ctx;
    return !c||!key||key!=c->mode.attachment?-1:0;
}

static int replay_resume(void *ctx,uint32_t key){
    return replay_drain(ctx,key);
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

static const char *auth_name(int route){
    if(route==JR_FRONT_CARPLAY)return "verified";
    if(route==JR_FRONT_AUTH)return "pending";
    return "none";
}

static const char *pnd_state_name(int state){
    switch(state){
    case 0:return "IDLE";
    case 1:return "WAITING";
    case 2:return "READY";
    case 3:return "CLOSED";
    case 4:return "PHONE_OUT";
    case 5:return "PND_OUT";
    case 6:return "IRQ_IN";
    case 7:return "PND_ACKED";
    default:return "UNKNOWN";
    }
}

static int capacity(const struct jr_pnd_session *s){
    if(s->sequence<s->consumed)return 0;
    uint32_t used=s->sequence-s->consumed;
    return used>=JR_RX_DEPTH?0:JR_RX_DEPTH-(int)used;
}

static void record(struct replay *c,uint32_t time_ms,const char *domain,
                   const char *action,int result){
    assert(timeline_count<128);
    struct timeline_row *row=&timeline[timeline_count];
    row->time_ms=time_ms;
    row->event=++timeline_count;
    row->domain=domain;
    row->action=action;
    row->result=result;
    row->route=c->mode.route;
    row->key=c->mode.attachment;
    row->pnd_state=(int)c->pnd.state;
    row->pnd_sequence=c->pnd.sequence;
    row->pnd_consumed=c->pnd.consumed;
    row->pnd_pending=c->pnd.pending;
    row->capacity=capacity(&c->pnd);
}

static void add_fault(uint32_t time_ms,const char *kind,const char *reason,
                      int result){
    assert(fault_count<64);
    struct fault_row *row=&faults[fault_count];
    row->time_ms=time_ms;
    row->event=++fault_count;
    row->kind=kind;
    row->reason=reason;
    row->result=result;
}

static void add_recovery(uint32_t time_ms,const char *action,const char *cause,
                         int result){
    assert(recovery_count<64);
    struct recovery_row *row=&recoveries[recovery_count];
    row->time_ms=time_ms;
    row->event=++recovery_count;
    row->action=action;
    row->cause=cause;
    row->result=result;
}

static struct timeline_row *find_row(uint32_t time_ms){
    for(unsigned i=0;i<timeline_count;i++)
        if(timeline[i].time_ms==time_ms)return &timeline[i];
    return NULL;
}

static int append(char *out,size_t cap,size_t *used,const char *fmt,...){
    if(*used>=cap)return -1;
    va_list ap;
    va_start(ap,fmt);
    int n=vsnprintf(out+*used,cap-*used,fmt,ap);
    va_end(ap);
    if(n<0||(size_t)n>=cap-*used)return -1;
    *used+=(size_t)n;
    return 0;
}

int main(int argc,char **argv){
    if(argc<2||argc>4){
        fprintf(stderr,"usage: %s <session.timeline> [output.json] [--generic]\n",argv[0]);
        return 2;
    }
    const char *path=NULL;
    int generic=0;
    for(int i=2;i<argc;i++){
        if(!strcmp(argv[i],"--generic")){
            generic=1;
        }else if(!path){
            path=argv[i];
        }else{
            fprintf(stderr,"usage: %s <session.timeline> [output.json] [--generic]\n",argv[0]);
            return 2;
        }
    }
    if(!path)path="chain-replay.json";
    FILE *f=fopen(argv[1],"r");
    if(!f){perror(argv[1]);return 1;}
    struct replay c={0};
    c.last_route=JR_FRONT_STOCK;
    char line[1024];
    int bad=0;
    while(!bad&&fgets(line,sizeof line,f)){
        char *tok=strtok(line," \t\r\n");
        if(!tok||tok[0]=='#')continue;
        if(strcmp(tok,"at")){bad=1;break;}
        char *ms_tok=strtok(NULL," \t\r\n");
        char *cmd=ms_tok?strtok(NULL," \t\r\n"):NULL;
        if(!ms_tok||!cmd){bad=1;break;}
        char *end=NULL;
        unsigned long time=strtoul(ms_tok,&end,0);
        if(!*ms_tok||*end||time>UINT32_MAX||time<c.last_time){bad=1;break;}
        c.last_time=(uint32_t)time;
        if(!strcmp(cmd,"button")){
            jr_usb_button_pressed(&c.mode);
            record(&c,c.last_time,"front","button",0);
        }else if(!strcmp(cmd,"packet")){
            char *kind=strtok(NULL," \t\r\n"),*hex=strtok(NULL," \t\r\n");
            if(!kind||!hex){bad=1;break;}
            if(!strcmp(kind,"probe")){
                if(c.probe_tail>=32){bad=1;break;}
                int n=decode_hex(hex,c.probes[c.probe_tail],sizeof c.probes[0]);
                if(n<0){bad=1;break;}
                c.probe_len[c.probe_tail++]=(size_t)n;
            }else if(!strcmp(kind,"desc")){
                if(c.desc_tail>=32){bad=1;break;}
                int n=decode_hex(hex,c.descs[c.desc_tail],sizeof c.descs[0]);
                if(n!=18){bad=1;break;}
                c.desc_len[c.desc_tail++]=(size_t)n;
            }else{bad=1;break;}
        }else if(!strcmp(cmd,"key")){
            char *arg=strtok(NULL," \t\r\n");
            char *e=NULL;
            unsigned long key=arg?strtoul(arg,&e,0):0;
            if(!arg||!*arg||*e||key>UINT32_MAX){bad=1;break;}
            c.last_route=jr_manual_front_changed(&c.mode,(uint32_t)key,
                replay_probe,replay_read,send_event,&c);
            record(&c,c.last_time,"front","key",c.last_route);
        }else if(!strcmp(cmd,"service")){
            char *arg=strtok(NULL," \t\r\n");
            if(!arg){bad=1;break;}
            int ok=!strcmp(arg,"ok");
            if(!ok&&strcmp(arg,"fail")){bad=1;break;}
            c.last_route=jr_front_service_result(&c.mode,c.mode.attachment,
                ok?0:-1,replay_drain,replay_resume,&c);
            record(&c,c.last_time,"front","service",c.last_route);
        }else if(!strcmp(cmd,"auth")){
            char *arg=strtok(NULL," \t\r\n");
            if(!arg){bad=1;break;}
            int ok=!strcmp(arg,"ok");
            if(!ok&&strcmp(arg,"fail")){bad=1;break;}
            c.last_route=jr_front_auth_result(&c.mode,c.mode.attachment,
                ok?0:-1,replay_drain,replay_resume,&c);
            record(&c,c.last_time,"front","auth",c.last_route);
        }else if(!strcmp(cmd,"return")){
            c.last_route=jr_manual_return_stock(&c.mode,c.mode.attachment,
                                                replay_drain,replay_resume,&c);
            record(&c,c.last_time,"front","return",c.last_route);
            if(c.fault_cause&&c.last_route==JR_FRONT_STOCK){
                add_recovery(c.last_time,"return-oem",c.fault_cause,c.last_route);
                c.fault_cause=NULL;
            }
        }else if(!strcmp(cmd,"expect")){
            char *arg=strtok(NULL," \t\r\n");
            int expected=-99;
            if(arg){
                if(!strcmp(arg,"WAIT"))expected=JR_FRONT_WAIT;
                else if(!strcmp(arg,"STOCK"))expected=JR_FRONT_STOCK;
                else if(!strcmp(arg,"NEGOTIATE"))expected=JR_FRONT_NEGOTIATE;
                else if(!strcmp(arg,"AUTH"))expected=JR_FRONT_AUTH;
                else if(!strcmp(arg,"CARPLAY"))expected=JR_FRONT_CARPLAY;
            }
            if(expected==-99||c.last_route!=expected||c.mode.route!=expected){
                bad=1;break;
            }
            c.checks++;
        }else if(!strcmp(cmd,"pnd-begin")){
            char *g=strtok(NULL," \t\r\n"),*ep=strtok(NULL," \t\r\n");
            char *e1=NULL,*e2=NULL;
            unsigned long gen=g?strtoul(g,&e1,0):0,epoch=ep?strtoul(ep,&e2,0):0;
            if(!g||!ep||!*g||!*ep||*e1||*e2||!gen||!epoch){bad=1;break;}
            memset(&c.pnd,0,sizeof c.pnd);
            c.octx=(struct owner_ctx){.packet=4,.configured=1};
            memset(&c.owner,0,sizeof c.owner);
            c.owner.generation=(uint32_t)gen;c.owner.epoch=(uint32_t)epoch;
            c.owner.pipe=7;c.owner.device=1;c.owner.exclusive=1;
            c.owner.hub_mask=0;c.owner.read=owner_read;c.owner.context=&c.octx;
            uint8_t out[12];
            int rc=jr_pnd_begin(&c.pnd,(uint32_t)gen,&c.owner,profile,24,
                                out,sizeof out);
            assert(rc==12||rc<0);
            record(&c,c.last_time,"pnd","pnd-begin",rc);
            if(rc!=12){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-confirm")){
            char *g=strtok(NULL," \t\r\n");
            char *e=NULL;
            unsigned long gen=g?strtoul(g,&e,0):0;
            if(!g||!*g||*e||!gen){bad=1;break;}
            uint8_t ack[16]={0};ack[4]=6;ack[8]=4;
            int rc=jr_pnd_confirm(&c.pnd,(uint32_t)gen,ack,sizeof ack);
            record(&c,c.last_time,"pnd","pnd-confirm",rc);
            if(rc){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-forward")){
            char *g=strtok(NULL," \t\r\n"),*ex=strtok(NULL," \t\r\n");
            char *e1=NULL,*e2=NULL;
            unsigned long gen=g?strtoul(g,&e1,0):0;
            long expect=ex?strtol(ex,&e2,0):0;
            if(!g||!ex||!*g||!*ex||*e1||*e2||!gen){bad=1;break;}
            uint8_t msg[20]={'J','I','O','1',JR_READ,1,129};
            jr_put(msg+8,(uint32_t)gen);
            int rc=jr_pnd_forward(&c.pnd,(uint32_t)gen,c.pnd_wire,
                                  sizeof c.pnd_wire,msg,sizeof msg);
            record(&c,c.last_time,"pnd","pnd-forward",rc);
            if(rc!=expect){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-done")){
            char *g=strtok(NULL," \t\r\n"),*sq=strtok(NULL," \t\r\n");
            char *by=strtok(NULL," \t\r\n"),*dr=strtok(NULL," \t\r\n");
            char *e1=NULL,*e2=NULL,*e3=NULL,*e4=NULL;
            unsigned long gen=g?strtoul(g,&e1,0):0,seq=sq?strtoul(sq,&e2,0):0;
            unsigned long bytes=by?strtoul(by,&e3,0):0;
            long drained=dr?strtol(dr,&e4,0):0;
            if(!g||!sq||!by||!dr||!*g||!*sq||!*by||!*dr||
               *e1||*e2||*e3||*e4){bad=1;break;}
            int rc=jr_pnd_forward_done(&c.pnd,(uint32_t)gen,(uint32_t)seq,
                                       (size_t)bytes,(int)drained);
            record(&c,c.last_time,"pnd","pnd-done",rc);
            if(rc){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-ack")){
            char *g=strtok(NULL," \t\r\n"),*dn=strtok(NULL," \t\r\n");
            char *ex=strtok(NULL," \t\r\n");
            char *e1=NULL,*e2=NULL,*e3=NULL;
            unsigned long gen=g?strtoul(g,&e1,0):0;
            unsigned long done=dn?strtoul(dn,&e2,0):0;
            long expect=ex?strtol(ex,&e3,0):0;
            if(!g||!dn||!ex||!*g||!*dn||!*ex||*e1||*e2||*e3){bad=1;break;}
            uint8_t w[36]={0};
            w[0]=20;w[4]=0x52;w[5]=0x4a;w[8]=24;
            jr_put(w+12,(uint32_t)done);jr_put(w+16,0x4a494f31);
            w[20]=JR_RX_ACK;w[21]=1;jr_put(w+24,(uint32_t)gen);
            int rc=jr_pnd_credit(&c.pnd,w,sizeof w);
            record(&c,c.last_time,"pnd","pnd-ack",rc);
            if(rc==1&&c.pnd_fault_cause){
                add_recovery(c.last_time,"accept-ack",c.pnd_fault_cause,rc);
                c.pnd_fault_cause=NULL;
            }
            if(rc!=expect){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-take-write")){
            char *g=strtok(NULL," \t\r\n"),*by=strtok(NULL," \t\r\n");
            char *e1=NULL,*e2=NULL;
            unsigned long gen=g?strtoul(g,&e1,0):0;
            unsigned long bytes=by?strtoul(by,&e2,0):0;
            if(!g||!by||!*g||!*by||*e1||*e2||!gen||
               !bytes||bytes>JR_CHUNK){bad=1;break;}
            uint8_t w[36+JR_CHUNK];
            memset(w,0,sizeof w);
            size_t len=36+(size_t)bytes;
            w[0]=20;w[4]=0x52;w[5]=0x4a;
            w[8]=(uint8_t)(len-12);
            w[9]=(uint8_t)((len-12)>>8);
            jr_put(w+12,c.pnd.tx+1);
            jr_put(w+16,0x4a494f31);
            w[20]=JR_WRITE;w[21]=1;w[22]=2;
            jr_put(w+24,(uint32_t)gen);
            jr_put(w+32,(uint32_t)bytes);
            for(unsigned long i=0;i<bytes;i++)w[36+i]=(uint8_t)(0x40+i);
            uint8_t dst[JR_CHUNK];
            int rc=jr_pnd_take_write(&c.pnd,(uint32_t)gen,dst,sizeof dst,w,len);
            record(&c,c.last_time,"pnd","pnd-take-write",rc);
            if(rc!=(int)bytes){bad=1;break;}
        }else if(!strcmp(cmd,"pnd-stop")){
            jr_pnd_stop(&c.pnd);
            record(&c,c.last_time,"pnd","pnd-stop",0);
        }else if(!strcmp(cmd,"pnd-expect")){
            char *a[5];
            int ok=1;
            for(unsigned i=0;i<5;i++)
                if(!(a[i]=strtok(NULL," \t\r\n")))ok=0;
            if(!ok){bad=1;break;}
            unsigned long v[5];char *e[5]={0};
            for(unsigned i=0;i<5;i++){
                v[i]=strtoul(a[i],&e[i],0);
                if(!*a[i]||*e[i])ok=0;
            }
            if(!ok||c.pnd.state!=v[0]||c.pnd.sequence!=v[1]||
               c.pnd.consumed!=v[2]||c.pnd.pending!=v[3]||
               capacity(&c.pnd)!=(int)v[4]){bad=1;break;}
            c.checks++;
        }else if(!strcmp(cmd,"fault")){
            char *kind=strtok(NULL," \t\r\n");
            if(!kind){bad=1;break;}
            if(!strcmp(kind,"probe-error")){
                c.fail_next_probe=1;
                record(&c,c.last_time,"fault","probe-error",0);
                add_fault(c.last_time,"probe-error","probe-failed",0);
                c.fault_cause="probe-error";
            }else if(!strcmp(kind,"auth-reject")){
                if(c.mode.route!=JR_FRONT_AUTH){bad=1;break;}
                c.last_route=jr_front_auth_result(&c.mode,c.mode.attachment,-1,
                                                  replay_drain,replay_resume,&c);
                record(&c,c.last_time,"fault","auth-reject",c.last_route);
                add_fault(c.last_time,"auth-reject","rejected",c.last_route);
                if(c.last_route==JR_FRONT_STOCK){
                    add_recovery(c.last_time,"return-oem","auth-reject",
                                 c.last_route);
                    c.fault_cause=NULL;
                }
            }else if(!strcmp(kind,"disconnect")){
                c.last_route=jr_manual_front_changed(&c.mode,0,replay_probe,
                    replay_read,send_event,&c);
                record(&c,c.last_time,"fault","disconnect",c.last_route);
                add_fault(c.last_time,"disconnect","unplugged",c.last_route);
                if(c.last_route==JR_FRONT_STOCK)
                    add_recovery(c.last_time,"return-oem","disconnect",
                                 c.last_route);
            }else if(!strcmp(kind,"ack-late")||!strcmp(kind,"ack-none")){
                char *g=strtok(NULL," \t\r\n"),*dn=strtok(NULL," \t\r\n");
                char *e1=NULL,*e2=NULL;
                unsigned long gen=g?strtoul(g,&e1,0):0;
                unsigned long done=dn?strtoul(dn,&e2,0):0;
                if(!g||!dn||!*g||!*dn||*e1||*e2||!gen||
                   done>c.pnd.sequence){bad=1;break;}
                const char *cap_kind=!strcmp(kind,"ack-late")?
                    "ack-late":"ack-none";
                const char *reason=!strcmp(kind,"ack-late")?
                    "late":"no-response";
                record(&c,c.last_time,"fault",cap_kind,0);
                add_fault(c.last_time,cap_kind,reason,0);
                c.pnd_fault_cause=cap_kind;
            }else{
                bad=1;
            }
        }else{
            bad=1;
        }
    }
    fclose(f);
    assert(!bad);

    char json[32768];
    size_t used=0;
    int n=snprintf(json,sizeof json,"{\"timeline\":[");
    assert(n>0&&(size_t)n<sizeof json);
    used=(size_t)n;
    for(unsigned i=0;i<timeline_count;i++){
        struct timeline_row *row=&timeline[i];
        if(append(json,sizeof json,&used,
            "%s{\"time_ms\":%u,\"event\":%u,\"domain\":\"%s\","
            "\"action\":\"%s\",\"result\":%d,\"route\":\"%s\","
            "\"auth\":\"%s\",\"key\":%u,\"pnd_state\":\"%s\","
            "\"pnd_state_code\":%d,\"pnd_sequence\":%u,"
            "\"pnd_consumed\":%u,\"pnd_pending\":%u,\"capacity\":%d}",
            i?",":"",row->time_ms,row->event,row->domain,row->action,
            row->result,route_name(row->route),auth_name(row->route),
            (unsigned)row->key,pnd_state_name(row->pnd_state),row->pnd_state,
            (unsigned)row->pnd_sequence,(unsigned)row->pnd_consumed,
            (unsigned)row->pnd_pending,row->capacity)<0) return 1;
    }
    if(append(json,sizeof json,&used,"],\"faults\":[")<0) return 1;
    for(unsigned i=0;i<fault_count;i++){
        const struct fault_row *fr=&faults[i];
        if(append(json,sizeof json,&used,
            "%s{\"event\":%u,\"time_ms\":%u,\"kind\":\"%s\","
            "\"reason\":\"%s\",\"result\":%d}",
            i?",":"",fr->event,fr->time_ms,fr->kind,fr->reason,
            fr->result)<0) return 1;
    }
    if(append(json,sizeof json,&used,"],\"recovery_actions\":[")<0)
        return 1;
    for(unsigned i=0;i<recovery_count;i++){
        const struct recovery_row *rr=&recoveries[i];
        if(append(json,sizeof json,&used,
            "%s{\"event\":%u,\"time_ms\":%u,\"action\":\"%s\","
            "\"cause\":\"%s\",\"result\":%d}",
            i?",":"",rr->event,rr->time_ms,rr->action,rr->cause,
            rr->result)<0) return 1;
    }
    if(append(json,sizeof json,&used,
        "],\"timeline_file\":\"%s\",\"checks\":%u,"
        "\"final\":{\"route\":\"%s\",\"auth\":\"%s\","
        "\"key\":%u,\"pnd_state\":\"%s\",\"pnd_state_code\":%d,"
        "\"sequence\":%u,\"consumed\":%u,\"pending\":%u,\"capacity\":%d},"
        "\"physical\":false}",
        argv[1],c.checks,route_name(c.mode.route),auth_name(c.mode.route),
        (unsigned)c.mode.attachment,pnd_state_name((int)c.pnd.state),
        (int)c.pnd.state,(unsigned)c.pnd.sequence,(unsigned)c.pnd.consumed,
        (unsigned)c.pnd.pending,capacity(&c.pnd))<0) return 1;

    if(!generic){
    assert(c.checks==29);
    assert(c.mode.route==JR_FRONT_STOCK && !c.mode.attachment);
    assert(c.pnd.state==2 && c.pnd.sequence==8 && c.pnd.consumed==8 &&
           c.pnd.pending==0 && capacity(&c.pnd)==6);
    struct timeline_row *r=find_row(500);
    assert(r && r->route==JR_FRONT_AUTH && r->capacity==0 && r->pnd_state==2);
    r=find_row(520);
    assert(r && r->route==JR_FRONT_CARPLAY && r->capacity==0);
    r=find_row(600);
    assert(r && !strcmp(r->action,"pnd-ack") && r->result==1 &&
           r->pnd_consumed==2 && r->capacity==2);
    r=find_row(640);
    assert(r && r->pnd_state==7 && r->capacity==1);
    r=find_row(660);
    assert(r && r->pnd_state==2 && r->pnd_consumed==7 && r->capacity==6);
    r=find_row(700);
    assert(r && r->result==-1 && r->pnd_consumed==7);
    r=find_row(750);
    assert(r && r->route==JR_FRONT_STOCK);
    r=find_row(880);
    assert(r && !strcmp(r->action,"auth-reject") &&
           r->route==JR_FRONT_STOCK);
    r=find_row(1020);
    assert(r && r->route==JR_FRONT_WAIT);
    r=find_row(1040);
    assert(r && r->route==JR_FRONT_STOCK);
    r=find_row(1200);
    assert(r && !strcmp(r->action,"disconnect") &&
           r->route==JR_FRONT_STOCK);
    r=find_row(1320);
    assert(r && r->pnd_consumed==7 && r->capacity==5 && r->result==0);
    r=find_row(1340);
    assert(r && r->pnd_consumed==7 && r->capacity==5 && r->result==0);
    r=find_row(1360);
    assert(r && r->pnd_consumed==8 && r->capacity==6 && r->result==1);
    assert(fault_count==5 && recovery_count==4);
    assert(!strcmp(faults[0].kind,"auth-reject") &&
           !strcmp(faults[0].reason,"rejected"));
    assert(!strcmp(faults[1].kind,"probe-error") &&
           !strcmp(faults[1].reason,"probe-failed"));
    assert(!strcmp(faults[2].kind,"disconnect") &&
           !strcmp(faults[2].reason,"unplugged"));
    assert(!strcmp(faults[3].kind,"ack-late") &&
           !strcmp(faults[3].reason,"late"));
    assert(!strcmp(faults[4].kind,"ack-none") &&
           !strcmp(faults[4].reason,"no-response"));
    assert(!strcmp(recoveries[0].action,"return-oem") &&
           !strcmp(recoveries[0].cause,"auth-reject"));
    assert(!strcmp(recoveries[1].action,"return-oem") &&
           !strcmp(recoveries[1].cause,"probe-error"));
    assert(!strcmp(recoveries[2].action,"return-oem") &&
           !strcmp(recoveries[2].cause,"disconnect"));
    assert(!strcmp(recoveries[3].action,"accept-ack") &&
           !strcmp(recoveries[3].cause,"ack-none"));
    assert(strstr(json,"\"action\":\"pnd-ack\",\"result\":1"));
    assert(strstr(json,"\"pnd_consumed\":2,\"pnd_pending\":0,\"capacity\":2"));
    assert(strstr(json,"\"route\":\"CARPLAY\",\"auth\":\"verified\""));
    assert(strstr(json,"\"kind\":\"probe-error\",\"reason\":\"probe-failed\""));
    assert(strstr(json,"\"kind\":\"ack-none\",\"reason\":\"no-response\""));
    assert(strstr(json,"\"action\":\"accept-ack\",\"cause\":\"ack-none\""));
    assert(strstr(json,"\"checks\":29"));
    }
    FILE *out=fopen(path,"w");
    if(!out){perror(path);return 1;}
    assert(fwrite(json,1,used,out)==used);
    if(fclose(out)){perror(path);return 1;}
    printf("PASS synchronized front+PND replay: events=%u checks=%u faults=%u recoveries=%u report=%s\n",
           timeline_count,c.checks,fault_count,recovery_count,path);
    return 0;
}
