#include "../radio/early_usb.h"
#include "../radio/pnd_session.h"
#include "../radio/radio_io_wire.h"
#include <stddef.h>
#include <stdint.h>

void *memset(void *dst,int c,size_t n){
    uint8_t *d=dst;
    for(size_t i=0;i<n;i++)d[i]=(uint8_t)c;
    return dst;
}

void *memcpy(void *dst,const void *src,size_t n){
    uint8_t *d=dst;const uint8_t *s=src;
    for(size_t i=0;i<n;i++)d[i]=s[i];
    return dst;
}

void *__aeabi_memcpy(void *dst,const void *src,size_t n){
    return memcpy(dst,src,n);
}

void *__aeabi_memcpy4(void *dst,const void *src,size_t n){
    return memcpy(dst,src,n);
}

void __aeabi_memset(void *dst,size_t n,int c){
    (void)memset(dst,c,n);
}

void __aeabi_memclr(void *dst,size_t n){
    (void)memset(dst,0,n);
}

struct owner_ctx { uint32_t packet; unsigned configured; };

static struct jr_manual_usb mode;
static struct jarmin_radio_state remote;
static struct jr_pnd_session pnd;
static struct jr_irq_owner owner;
static struct owner_ctx octx;
static uint8_t pnd_wire[36];
static uint8_t probes[32][32];
static size_t probe_len[32];
static unsigned probe_head,probe_tail;
static uint8_t descs[32][32];
static size_t desc_len[32];
static unsigned desc_head,desc_tail;
static int fail_next_probe;

volatile uint32_t ar_state[16];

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

static int probe_cb(void *ctx,const uint8_t *q,size_t n,uint8_t *r,size_t cap,
                    size_t *used){
    (void)ctx;
    if(!q||!r||!used)return -1;
    *used=0;
    if(fail_next_probe){fail_next_probe=0;return -1;}
    if(probe_head>=probe_tail)return -1;
    if(n!=JR_ATTACH_BYTES&&n!=JR_PROBE_BYTES)return -1;
    size_t len=probe_len[probe_head];
    if(len>cap)return -1;
    for(size_t i=0;i<len;i++)r[i]=probes[probe_head][i];
    probe_head++;
    *used=len;
    return 0;
}

static int read_cb(void *ctx,uint32_t key,const uint8_t setup[8],uint8_t *d,
                   size_t cap,size_t *used){
    (void)ctx;
    if(!key||!setup||!d||!used||setup[0]!=0x80||setup[1]!=6)return -1;
    *used=0;
    if(desc_head>=desc_tail)return -1;
    size_t len=desc_len[desc_head];
    if(len>cap)return -1;
    for(size_t i=0;i<len;i++)d[i]=descs[desc_head][i];
    desc_head++;
    *used=len;
    return 0;
}

static int send_cb(void *ctx,const uint8_t *p,size_t n){
    (void)ctx;
    return jarmin_radio_decode(&remote,p,n);
}

static int drain_cb(void *ctx,uint32_t key){
    (void)ctx;
    return !key||key!=mode.attachment?-1:0;
}

static int resume_cb(void *ctx,uint32_t key){
    return drain_cb(ctx,key);
}

static void snapshot(void){
    int auth=0;
    if(mode.route==JR_FRONT_CARPLAY)auth=2;
    else if(mode.route==JR_FRONT_AUTH)auth=1;
    uint32_t used=pnd.sequence>=pnd.consumed?pnd.sequence-pnd.consumed:0;
    uint32_t cap=used>=JR_RX_DEPTH?0:JR_RX_DEPTH-used;
    ar_state[0]=(uint32_t)mode.route;
    ar_state[1]=mode.attachment;
    ar_state[2]=(uint32_t)mode.reason;
    ar_state[3]=(uint32_t)mode.returning;
    ar_state[4]=(uint32_t)auth;
    ar_state[5]=(auth==2)?1u:0u;
    ar_state[6]=(auth==1)?1u:0u;
    ar_state[7]=pnd.state;
    ar_state[8]=pnd.generation;
    ar_state[9]=pnd.epoch;
    ar_state[10]=pnd.sequence;
    ar_state[11]=pnd.consumed;
    ar_state[12]=pnd.tx;
    ar_state[13]=pnd.pending;
    ar_state[14]=pnd.irq_packet;
    ar_state[15]=cap;
}

void ar_reset(void){
    memset(&mode,0,sizeof mode);
    memset(&remote,0,sizeof remote);
    memset(&pnd,0,sizeof pnd);
    memset(&owner,0,sizeof owner);
    memset(&octx,0,sizeof octx);
    probe_head=probe_tail=0;
    desc_head=desc_tail=0;
    fail_next_probe=0;
    snapshot();
}

int ar_queue_probe(const uint8_t *data,size_t len){
    if(!data||len>sizeof probes[0]||probe_tail>=32)return -1;
    for(size_t i=0;i<len;i++)probes[probe_tail][i]=data[i];
    probe_len[probe_tail++]=len;
    return 0;
}

int ar_queue_desc(const uint8_t *data,size_t len){
    if(!data||len!=18||desc_tail>=32)return -1;
    for(size_t i=0;i<len;i++)descs[desc_tail][i]=data[i];
    desc_len[desc_tail++]=len;
    return 0;
}

int ar_button(void){
    jr_usb_button_pressed(&mode);
    snapshot();
    return 0;
}

int ar_key(uint32_t key){
    int rc=jr_manual_front_changed(&mode,key,probe_cb,read_cb,send_cb,0);
    snapshot();
    return rc;
}

int ar_service(int ok){
    int rc=jr_front_service_result(&mode,mode.attachment,ok?0:-1,
                                   drain_cb,resume_cb,0);
    snapshot();
    return rc;
}

int ar_auth(int ok){
    int rc=jr_front_auth_result(&mode,mode.attachment,ok?0:-1,
                                drain_cb,resume_cb,0);
    snapshot();
    return rc;
}

int ar_return(void){
    int rc=jr_manual_return_stock(&mode,mode.attachment,drain_cb,resume_cb,0);
    snapshot();
    return rc;
}

int ar_fault_probe(void){
    fail_next_probe=1;
    snapshot();
    return 0;
}

int ar_fault_auth_reject(void){
    if(mode.route!=JR_FRONT_AUTH)return -1;
    int rc=jr_front_auth_result(&mode,mode.attachment,-1,
                                drain_cb,resume_cb,0);
    snapshot();
    return rc;
}

int ar_fault_disconnect(void){
    int rc=jr_manual_front_changed(&mode,0,probe_cb,read_cb,send_cb,0);
    snapshot();
    return rc;
}

int ar_fault_ack_late(uint32_t gen,uint32_t done){
    (void)gen;(void)done;
    snapshot();
    return 0;
}

int ar_fault_ack_none(uint32_t gen,uint32_t done){
    (void)gen;(void)done;
    snapshot();
    return 0;
}

int ar_pnd_begin(uint32_t gen,uint32_t epoch){
    memset(&pnd,0,sizeof pnd);
    memset(&owner,0,sizeof owner);
    octx.packet=4;octx.configured=1;
    owner.generation=gen;owner.epoch=epoch;
    owner.pipe=7;owner.device=1;owner.exclusive=1;owner.hub_mask=0;
    owner.read=owner_read;owner.context=&octx;
    uint8_t out[12];
    int rc=jr_pnd_begin(&pnd,gen,&owner,profile,24,out,sizeof out);
    snapshot();
    return rc;
}

int ar_pnd_confirm(uint32_t gen){
    uint8_t ack[16];
    for(unsigned i=0;i<sizeof ack;i++)ack[i]=0;
    ack[4]=6;ack[8]=4;
    int rc=jr_pnd_confirm(&pnd,gen,ack,sizeof ack);
    snapshot();
    return rc;
}

int ar_pnd_forward(uint32_t gen){
    uint8_t msg[20];
    for(unsigned i=0;i<sizeof msg;i++)msg[i]=0;
    msg[0]='J';msg[1]='I';msg[2]='O';msg[3]='1';
    msg[4]=JR_READ;msg[5]=1;msg[6]=129;
    jr_put(msg+8,gen);
    int rc=jr_pnd_forward(&pnd,gen,pnd_wire,sizeof pnd_wire,msg,sizeof msg);
    snapshot();
    return rc;
}

int ar_pnd_done(uint32_t gen,uint32_t seq,uint32_t bytes,uint32_t drained){
    int rc=jr_pnd_forward_done(&pnd,gen,seq,bytes,(int)drained);
    snapshot();
    return rc;
}

int ar_pnd_credit(uint32_t gen,uint32_t done){
    uint8_t w[36];
    for(unsigned i=0;i<sizeof w;i++)w[i]=0;
    w[0]=20;w[4]=0x52;w[5]=0x4a;w[8]=24;
    jr_put(w+12,done);jr_put(w+16,0x4a494f31);
    w[20]=JR_RX_ACK;w[21]=1;jr_put(w+24,gen);
    int rc=jr_pnd_credit(&pnd,w,sizeof w);
    snapshot();
    return rc;
}

int ar_pnd_take_write(uint32_t gen,uint32_t bytes){
    if(!bytes||bytes>JR_CHUNK){snapshot();return -1;}
    uint8_t w[36+JR_CHUNK];
    memset(w,0,sizeof w);
    size_t len=36+(size_t)bytes;
    w[0]=20;w[4]=0x52;w[5]=0x4a;
    w[8]=(uint8_t)(len-12);
    w[9]=(uint8_t)((len-12)>>8);
    jr_put(w+12,pnd.tx+1);
    jr_put(w+16,0x4a494f31);
    w[20]=JR_WRITE;w[21]=1;w[22]=2;
    jr_put(w+24,gen);
    jr_put(w+32,bytes);
    for(uint32_t i=0;i<bytes;i++)w[36+i]=(uint8_t)(0x40+i);
    uint8_t dst[JR_CHUNK];
    int rc=jr_pnd_take_write(&pnd,gen,dst,sizeof dst,w,len);
    snapshot();
    return rc;
}

int ar_pnd_stop(void){
    jr_pnd_stop(&pnd);
    snapshot();
    return 0;
}
