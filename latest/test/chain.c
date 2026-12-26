#include "../radio/assembly.h"
#include "../radio/bulk.h"
#include "../radio/front_bind.h"
#include "../radio/pipe_bind.h"
#include "packet_link.h"
#include <assert.h>
#include "../radio/rpc_send.h"
#include <string.h>
static struct jr_lease lease;
static struct jr_oem_irq irq;
static struct jr_link radio;
static struct jr_manual_usb mode;
static struct jarmin_radio_state peer;
static int opened;
static uint8_t dev[]={18,1,0,2,0,0,0,64,0xac,5,0xa8,0x12,0,1,0,0,0,1};
static int readdev(void*c,uint32_t key,const uint8_t*q,uint8_t*b,size_t n,size_t*u){
    (void)c;assert(key==42 && q[1]==6 && n==18);
    memcpy(b,dev,18);*u=18;return 0;
}
static int event(void*c,const uint8_t*q,size_t n){
    (void)c;return jarmin_radio_decode(&peer,q,n);
}
static int claim(void*c,uint8_t i,uint8_t a){
    (void)c;assert(!opened && !i && !a);opened=1;return 0;
}
static int release(void*c,uint8_t i){
    (void)c;assert(opened && !i);opened=0;return 0;
}
static struct jr_bulk bulk;
static const struct jarmin_usb_port_ops ops={{claim,release,jr_bulk_write},jr_bulk_read};
static struct jr_assembly input; static uint8_t data[255];
typedef int (*send_fn)(const uint8_t*,size_t,uint8_t*);
static send_fn send_rpc;
void install_rpc(send_fn fn){send_rpc=fn;}
static struct jr_rpc_tx rpc;
static int submit(void*c,const uint8_t*p,size_t n){
    assert(c==&radio && !input.count && p==rpc.frame && n>=2 && n<=257);
    assert(p[0]==0x42 && p[1]==n-2);
    if(!send_rpc || send_rpc(p,n,data))return 0;
    return 1;
}
static int drained(void*c,uint32_t gen){
    assert(c==&radio && gen==radio.generation);
    return 1; /* model only */
}
static int provide(void*c,uint8_t*p,size_t n,size_t*u){
    (void)c;return jr_take(&input,p,n,u);
}
typedef int (*discover_fn)(uint32_t,const uint8_t*,size_t,struct jr_pipe_set*);
int setup(jr_fifo_fn fifo,discover_fn discover,jr_oem_receive fn,jr_probe_exchange probe,const uint8_t *cfg,size_t n){
    assert(!opened && !lease.slot);
    jr_usb_button_pressed(&mode);
    assert(jr_manual_front_changed(&mode,42,probe,readdev,event,NULL)==JR_FRONT_NEGOTIATE);
    uint32_t gen=peer.generation[1];
    bulk=(struct jr_bulk){.lease=&lease,.generation=gen,.transfer=fifo};
    struct jarmin_phone_port port={.ctx=&bulk,.generation=gen,.ops=&ops,.configuration=cfg,.length=n};
    assert(!jr_bind_front(&mode,42,&port,&lease));
    irq=(struct jr_oem_irq){.generation=gen,.device=1,
        .timeout_ms=20,.kind=JR_ACTUAL,.memory=JR_FIFO_ONLY,.receive=fn};
    struct jr_pipe_set set={0};
    assert(!discover(gen,cfg,n,&set));
    assert(!jr_bind_channels(&lease,&irq,&set));
    assert(jr_bind_channels(&lease,&irq,&set)<0);
    rpc=(struct jr_rpc_tx){.generation=gen,.channel=&radio,.command=0x42,.submit=submit};
    radio=(struct jr_link){.generation=gen,.context=&rpc,.send=jr_rpc_send,.receive=provide};
    return gen;
}
int handle(const uint8_t *msg,size_t n,uint8_t*out){
    (void)out;int ready=jr_collect(&input,&radio,msg,n);
    if(ready<=0)return ready;
    return jr_packet_serve(&radio,&lease)?-1:1;
}
static int idle(void *c,uint32_t g,uint32_t d,unsigned ep){
    (void)c;assert(g==peer.generation[1] && d==1 && ep==lease.observed_interrupt_in);return 0;
}
void finish(int error,jr_probe_exchange probe){
    if(error==2){
        assert(irq.blocked==0 && opened && radio.fenced && !input.count);
        assert(jr_packet_serve(&radio,&lease)<0);
        assert(jr_rpc_retire(&rpc)<0);
        assert(jr_rpc_send(&rpc,rpc.frame+2,rpc.frame[1])<0);
        rpc.idle=drained;
    }else if(error){
        assert(opened && irq.blocked && jr_retire_front(&lease)<0 && opened);
        irq.confirm_idle=idle;
    }else assert(!opened);
    assert(!jr_rpc_retire(&rpc) && jr_rpc_retire(&rpc)<0);
    assert(!jr_retire_front(&lease) && !opened);
    assert(jr_manual_front_changed(&mode,0,probe,readdev,event,NULL)==JR_FRONT_STOCK);
    assert(!peer.generation[1]);
}

