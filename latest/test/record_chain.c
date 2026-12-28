#include "../radio/early_usb.h"
#include "../radio/pnd_session.h"
#include "../radio/radio_io_wire.h"
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Live synchronized recorder: drive the front USB and PND session paths
 * against one monotonic millisecond clock and write the observations in the
 * replay_chain timeline format. Front packets/results and PND operations are
 * recorded with the same clock, so the resulting file can be replayed by the
 * coordinated replay without hardware. */
struct owner_ctx { uint32_t packet; unsigned configured; };

struct recorder {
    struct jr_manual_usb mode;
    struct jarmin_radio_state remote;
    struct jr_pnd_session pnd;
    struct jr_irq_owner owner;
    struct owner_ctx octx;
    uint8_t pnd_wire[36];
    const uint8_t *dev;
    FILE *out;
    char pending[8192];
    size_t pending_len;
    uint32_t now_ms;
    int last_route;
    int fail_next_probe;
    unsigned checks;
};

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

static int clock_to(struct recorder *c,uint32_t ms){
    if(ms<c->now_ms)return -1;
    c->now_ms=ms;
    return 0;
}

static int flush_pending(struct recorder *c){
    if(c->pending_len&&fwrite(c->pending,1,c->pending_len,c->out)!=c->pending_len)
        return -1;
    c->pending_len=0;
    return 0;
}

static int queue_packet(struct recorder *c,const char *kind,
                        const uint8_t *p,size_t n){
    static const char hexd[]="0123456789abcdef";
    char hex[129];
    if(n*2>=sizeof hex)return -1;
    for(size_t i=0;i<n;i++){
        hex[2*i]=hexd[p[i]>>4];
        hex[2*i+1]=hexd[p[i]&15];
    }
    hex[2*n]='\0';
    int k=snprintf(c->pending+c->pending_len,sizeof c->pending-c->pending_len,
                   "at %u packet %s %s\n",(unsigned)c->now_ms,kind,hex);
    if(k<0||(size_t)k>=sizeof c->pending-c->pending_len)return -1;
    c->pending_len+=(size_t)k;
    /* The exchange consumes radio time before the caller's result is known. */
    c->now_ms+=10;
    return 0;
}

static int emit(struct recorder *c,const char *fmt,...){
    if(flush_pending(c))return -1;
    if(fprintf(c->out,"at %u ",(unsigned)c->now_ms)<0)return -1;
    va_list ap;
    va_start(ap,fmt);
    int n=vfprintf(c->out,fmt,ap);
    va_end(ap);
    if(n<0||fputc('\n',c->out)==EOF)return -1;
    return 0;
}

static int record_probe(void *ctx,const uint8_t *q,size_t n,uint8_t *r,
                        size_t cap,size_t *used){
    struct recorder *c=ctx;
    if(c->fail_next_probe){
        c->fail_next_probe=0;
        return -1;
    }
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

static int emit_front_result(struct recorder *c,const char *cmd,int route,
                             int expected){
    const char *name=route_name(route);
    if(!name||route!=expected){
        fprintf(stderr,"%s: route %d expected %d\n",cmd,route,expected);
        return -1;
    }
    if(emit(c,"%s",cmd))return -1;
    c->last_route=route;
    return 0;
}

static int emit_button(struct recorder *c){
    jr_usb_button_pressed(&c->mode);
    return emit(c,"button");
}

static int emit_key(struct recorder *c,uint32_t key,int expected){
    char cmd[64];
    int n=snprintf(cmd,sizeof cmd,"key %u",(unsigned)key);
    if(n<0||(size_t)n>=sizeof cmd)return -1;
    if(c->pending_len)return -1;
    int route=jr_manual_front_changed(&c->mode,key,record_probe,record_read,
                                      record_send_event,c);
    return emit_front_result(c,cmd,route,expected);
}

static int emit_service(struct recorder *c,int ok,int expected){
    const char *cmd=ok?"service ok":"service fail";
    if(c->pending_len)return -1;
    int route=jr_front_service_result(&c->mode,c->mode.attachment,
        ok?0:-1,record_drain,record_resume,c);
    return emit_front_result(c,cmd,route,expected);
}

static int emit_auth(struct recorder *c,int ok,int expected){
    const char *cmd=ok?"auth ok":"auth fail";
    if(c->pending_len)return -1;
    int route=jr_front_auth_result(&c->mode,c->mode.attachment,
        ok?0:-1,record_drain,record_resume,c);
    return emit_front_result(c,cmd,route,expected);
}

static int emit_return(struct recorder *c,int expected){
    if(c->pending_len)return -1;
    int route=jr_manual_return_stock(&c->mode,c->mode.attachment,
                                     record_drain,record_resume,c);
    return emit_front_result(c,"return",route,expected);
}

static int emit_front_expect(struct recorder *c,int expected){
    const char *name=route_name(expected);
    if(!name||c->last_route!=expected||c->mode.route!=expected)return -1;
    if(emit(c,"expect %s",name))return -1;
    c->checks++;
    return 0;
}

static int emit_fault_probe_error(struct recorder *c){
    c->fail_next_probe=1;
    return emit(c,"fault probe-error");
}

static int emit_fault_auth_reject(struct recorder *c,int expected){
    if(c->pending_len)return -1;
    int route=jr_front_auth_result(&c->mode,c->mode.attachment,-1,
                                   record_drain,record_resume,c);
    if(route!=expected){
        fprintf(stderr,"auth-reject: route %d expected %d\n",route,expected);
        return -1;
    }
    if(emit(c,"fault auth-reject"))return -1;
    c->last_route=route;
    return 0;
}

static int emit_fault_disconnect(struct recorder *c,int expected){
    if(c->pending_len)return -1;
    int route=jr_manual_front_changed(&c->mode,0,record_probe,record_read,
                                      record_send_event,c);
    if(route!=expected){
        fprintf(stderr,"disconnect: route %d expected %d\n",route,expected);
        return -1;
    }
    if(emit(c,"fault disconnect"))return -1;
    c->last_route=route;
    return 0;
}

static int emit_fault_ack(struct recorder *c,const char *kind,uint32_t gen,
                          uint32_t done){
    return emit(c,"fault %s %u %u",kind,(unsigned)gen,(unsigned)done);
}

static int emit_pnd_begin(struct recorder *c,uint32_t gen,uint32_t epoch){
    memset(&c->pnd,0,sizeof c->pnd);
    c->octx=(struct owner_ctx){.packet=4,.configured=1};
    memset(&c->owner,0,sizeof c->owner);
    c->owner.generation=gen;
    c->owner.epoch=epoch;
    c->owner.pipe=7;
    c->owner.device=1;
    c->owner.exclusive=1;
    c->owner.hub_mask=0;
    c->owner.read=owner_read;
    c->owner.context=&c->octx;
    uint8_t out[12];
    int rc=jr_pnd_begin(&c->pnd,gen,&c->owner,profile,24,out,sizeof out);
    if(rc!=12){
        fprintf(stderr,"pnd-begin: rc=%d\n",rc);
        return -1;
    }
    return emit(c,"pnd-begin %u %u",(unsigned)gen,(unsigned)epoch);
}

static int emit_pnd_confirm(struct recorder *c,uint32_t gen){
    uint8_t ack[16]={0};
    ack[4]=6;
    ack[8]=4;
    int rc=jr_pnd_confirm(&c->pnd,gen,ack,sizeof ack);
    if(rc){
        fprintf(stderr,"pnd-confirm: rc=%d\n",rc);
        return -1;
    }
    return emit(c,"pnd-confirm %u",(unsigned)gen);
}

static int emit_pnd_forward(struct recorder *c,uint32_t gen,int expected){
    uint8_t msg[20]={'J','I','O','1',JR_READ,1,129};
    jr_put(msg+8,gen);
    int rc=jr_pnd_forward(&c->pnd,gen,c->pnd_wire,sizeof c->pnd_wire,
                          msg,sizeof msg);
    if(rc!=expected){
        fprintf(stderr,"pnd-forward: rc=%d expected %d\n",rc,expected);
        return -1;
    }
    return emit(c,"pnd-forward %u %d",(unsigned)gen,rc);
}

static int emit_pnd_done(struct recorder *c,uint32_t gen,uint32_t seq,
                         uint32_t bytes,int drained){
    int rc=jr_pnd_forward_done(&c->pnd,gen,seq,(size_t)bytes,drained);
    if(rc){
        fprintf(stderr,"pnd-done: rc=%d\n",rc);
        return -1;
    }
    return emit(c,"pnd-done %u %u %u %d",(unsigned)gen,(unsigned)seq,
                (unsigned)bytes,drained);
}

static int emit_pnd_ack(struct recorder *c,uint32_t gen,uint32_t done,
                        int expected){
    uint8_t w[36]={0};
    w[0]=20;
    w[4]=0x52;
    w[5]=0x4a;
    w[8]=24;
    jr_put(w+12,done);
    jr_put(w+16,0x4a494f31);
    w[20]=JR_RX_ACK;
    w[21]=1;
    jr_put(w+24,gen);
    int rc=jr_pnd_credit(&c->pnd,w,sizeof w);
    if(rc!=expected){
        fprintf(stderr,"pnd-ack: rc=%d expected %d\n",rc,expected);
        return -1;
    }
    return emit(c,"pnd-ack %u %u %d",(unsigned)gen,(unsigned)done,rc);
}

static int pnd_capacity(const struct jr_pnd_session *s){
    if(s->sequence<s->consumed)return 0;
    uint32_t used=s->sequence-s->consumed;
    return used>=JR_RX_DEPTH?0:JR_RX_DEPTH-(int)used;
}

static int emit_pnd_expect(struct recorder *c,uint32_t state,uint32_t seq,
                           uint32_t consumed,uint32_t pending,int capacity){
    int actual=pnd_capacity(&c->pnd);
    if(c->pnd.state!=state||c->pnd.sequence!=seq||
       c->pnd.consumed!=consumed||c->pnd.pending!=pending||
       actual!=capacity){
        fprintf(stderr,"pnd-expect: got %u %u %u %u %d expected %u %u %u %u %d\n",
                (unsigned)c->pnd.state,(unsigned)c->pnd.sequence,
                (unsigned)c->pnd.consumed,(unsigned)c->pnd.pending,actual,
                (unsigned)state,(unsigned)seq,(unsigned)consumed,
                (unsigned)pending,capacity);
        return -1;
    }
    if(emit(c,"pnd-expect %u %u %u %u %d",(unsigned)state,(unsigned)seq,
            (unsigned)consumed,(unsigned)pending,actual))return -1;
    c->checks++;
    return 0;
}

static const uint8_t apple[18]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};

static int run_session(struct recorder *c){
    c->dev=apple;

    if(clock_to(c,100)||emit_pnd_begin(c,7,11))return -1;
    if(clock_to(c,110)||emit_pnd_expect(c,1,0,0,0,6))return -1;
    if(clock_to(c,120)||emit_pnd_confirm(c,7))return -1;
    if(clock_to(c,130)||emit_pnd_expect(c,2,0,0,0,6))return -1;

    if(clock_to(c,200)||emit_button(c))return -1;
    if(clock_to(c,210)||emit_key(c,44,JR_FRONT_NEGOTIATE))return -1;
    if(clock_to(c,250)||emit_front_expect(c,JR_FRONT_NEGOTIATE))return -1;

    if(clock_to(c,300)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,310)||emit_pnd_expect(c,5,1,0,36,5))return -1;
    if(clock_to(c,320)||emit_pnd_done(c,7,1,36,1))return -1;
    if(clock_to(c,330)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,340)||emit_pnd_done(c,7,2,36,1))return -1;
    if(clock_to(c,350)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,360)||emit_pnd_done(c,7,3,36,1))return -1;
    if(clock_to(c,370)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,380)||emit_pnd_done(c,7,4,36,1))return -1;
    if(clock_to(c,390)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,400)||emit_pnd_done(c,7,5,36,1))return -1;
    if(clock_to(c,410)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,420)||emit_pnd_done(c,7,6,36,1))return -1;
    if(clock_to(c,430)||emit_pnd_expect(c,2,6,0,0,0))return -1;
    if(clock_to(c,440)||emit_pnd_forward(c,7,0))return -1;
    if(clock_to(c,450)||emit_pnd_expect(c,2,6,0,0,0))return -1;

    if(clock_to(c,500)||emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(clock_to(c,510)||emit_front_expect(c,JR_FRONT_AUTH))return -1;
    if(clock_to(c,520)||emit_auth(c,1,JR_FRONT_CARPLAY))return -1;
    if(clock_to(c,530)||emit_front_expect(c,JR_FRONT_CARPLAY))return -1;

    if(clock_to(c,600)||emit_pnd_ack(c,7,2,1))return -1;
    if(clock_to(c,610)||emit_pnd_expect(c,2,6,2,0,2))return -1;
    if(clock_to(c,620)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,630)||emit_pnd_expect(c,5,7,2,36,1))return -1;
    if(clock_to(c,640)||emit_pnd_ack(c,7,7,1))return -1;
    if(clock_to(c,650)||emit_pnd_expect(c,7,7,2,36,1))return -1;
    if(clock_to(c,660)||emit_pnd_done(c,7,7,36,1))return -1;
    if(clock_to(c,670)||emit_pnd_expect(c,2,7,7,0,6))return -1;
    if(clock_to(c,700)||emit_pnd_ack(c,6,3,-1))return -1;
    if(clock_to(c,710)||emit_pnd_expect(c,2,7,7,0,6))return -1;

    if(clock_to(c,750)||emit_return(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,760)||emit_front_expect(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,770)||emit_key(c,0,JR_FRONT_STOCK))return -1;
    if(clock_to(c,780)||emit_front_expect(c,JR_FRONT_STOCK))return -1;

    if(clock_to(c,800)||emit_button(c))return -1;
    if(clock_to(c,810)||emit_key(c,46,JR_FRONT_NEGOTIATE))return -1;
    if(clock_to(c,850)||emit_front_expect(c,JR_FRONT_NEGOTIATE))return -1;
    if(clock_to(c,860)||emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(clock_to(c,870)||emit_front_expect(c,JR_FRONT_AUTH))return -1;
    if(clock_to(c,880)||emit_fault_auth_reject(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,890)||emit_front_expect(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,900)||emit_key(c,0,JR_FRONT_STOCK))return -1;
    if(clock_to(c,910)||emit_front_expect(c,JR_FRONT_STOCK))return -1;

    if(clock_to(c,1000)||emit_button(c))return -1;
    if(clock_to(c,1010)||emit_fault_probe_error(c))return -1;
    if(clock_to(c,1020)||emit_key(c,47,JR_FRONT_WAIT))return -1;
    if(clock_to(c,1030)||emit_front_expect(c,JR_FRONT_WAIT))return -1;
    if(clock_to(c,1040)||emit_return(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,1050)||emit_front_expect(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,1060)||emit_key(c,0,JR_FRONT_STOCK))return -1;
    if(clock_to(c,1070)||emit_front_expect(c,JR_FRONT_STOCK))return -1;

    if(clock_to(c,1100)||emit_button(c))return -1;
    if(clock_to(c,1110)||emit_key(c,48,JR_FRONT_NEGOTIATE))return -1;
    if(clock_to(c,1150)||emit_front_expect(c,JR_FRONT_NEGOTIATE))return -1;
    if(clock_to(c,1160)||emit_service(c,1,JR_FRONT_AUTH))return -1;
    if(clock_to(c,1170)||emit_front_expect(c,JR_FRONT_AUTH))return -1;
    if(clock_to(c,1180)||emit_auth(c,1,JR_FRONT_CARPLAY))return -1;
    if(clock_to(c,1190)||emit_front_expect(c,JR_FRONT_CARPLAY))return -1;
    if(clock_to(c,1200)||emit_fault_disconnect(c,JR_FRONT_STOCK))return -1;
    if(clock_to(c,1210)||emit_front_expect(c,JR_FRONT_STOCK))return -1;

    if(clock_to(c,1300)||emit_pnd_forward(c,7,36))return -1;
    if(clock_to(c,1310)||emit_pnd_done(c,7,8,36,1))return -1;
    if(clock_to(c,1320)||emit_fault_ack(c,"ack-late",7,8))return -1;
    if(clock_to(c,1330)||emit_pnd_expect(c,2,8,7,0,5))return -1;
    if(clock_to(c,1340)||emit_fault_ack(c,"ack-none",7,8))return -1;
    if(clock_to(c,1350)||emit_pnd_expect(c,2,8,7,0,5))return -1;
    if(clock_to(c,1360)||emit_pnd_ack(c,7,8,1))return -1;
    if(clock_to(c,1370)||emit_pnd_expect(c,2,8,8,0,6))return -1;
    return 0;
}

int main(int argc,char **argv){
    if(argc!=2){
        fprintf(stderr,"usage: %s <output.timeline>\n",argv[0]);
        return 2;
    }
    FILE *out=fopen(argv[1],"w");
    if(!out){perror(argv[1]);return 1;}
    struct recorder c={0};
    c.out=out;
    c.last_route=JR_FRONT_STOCK;
    fputs("# Recorded synchronized front + PND session (timeline v1).\n",out);
    if(run_session(&c)||flush_pending(&c)||fclose(out)){
        fprintf(stderr,"recording failed\n");
        return 1;
    }
    assert(c.checks==29);
    printf("PASS recorded synchronized chain session: checks=%u to %s\n",
           c.checks,argv[1]);
    return 0;
}
