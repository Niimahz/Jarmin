#include "../radio/pipe_bind.h"
#include <assert.h>
#include <stdio.h>
static int32_t unused(uint32_t d,uint8_t *p,uint32_t *n){
    (void)d;(void)p;(void)n;assert(0);return -1;
}
int main(void){
    uint8_t cfg[]={9,2,39,0,1,1,0,128,50,9,4,0,0,3,255,0,0,0,
        7,5,4,2,64,0,0,7,5,134,2,64,0,0,7,5,133,3,4,0,10};
    const struct jr_pipe_set ok={7,1,{{0,0x4014,64},{0,0x8085,4},{0,0x4086,64}}};
    for(unsigned i=0;i<=15;i++){
        struct jr_lease l={.slot=1,.ep_in=134,.ep_out=4,.observed_interrupt_in=133,
            .interrupt_packet=4,.port={.generation=7,.configuration=cfg,.length=sizeof cfg}};
        struct jr_oem_irq irq={.generation=7,.device=1,.memory=JR_FIFO_ONLY,
            .kind=JR_ACTUAL,.timeout_ms=20,.receive=unused};
        struct jr_pipe_set s=ok;
        if(i<3)s.channel[i].status=1;
        else if(i<6)s.channel[i-3].config^=1;
        else if(i<9)s.channel[i-6].packet++;
        else if(i==9)s.generation--;
        else if(i==10)s.device++;
        else if(i==11)l.port.length--;
        else if(i==12)l.ep_in++;
        else if(i==13)irq.receive=NULL;
        else if(i==14)l.claimed=1;
        int rc=jr_bind_channels(&l,&irq,&s);
        if(i<15){
            assert(rc<0 && !l.interrupt_read && !l.irq_ctx && !irq.endpoint && !irq.packet);
        }else{
            assert(!rc && l.irq_ctx==&irq && irq.endpoint==133 && irq.packet==4);
            assert(jr_bind_channels(&l,&irq,&s)<0);
        }
    }
    puts("PASS channel binding, duplicate and 15 invalid inputs");
}

