#include "bulk.h"
static int current(struct jr_bulk *b,uint8_t ep,int in){
    struct jr_lease *l=b->lease;
    return l && l->port.ctx==b && l->slot<=1 && l->claimed && b->generation &&
        l->port.generation==b->generation && l->interrupt_read &&
        (!l->irq_pending || !l->irq_pending(l->irq_ctx)) &&
        (ep&15) && !(ep&112) && (ep>>7)==in && ep==(in?l->ep_in:l->ep_out);
}
static int io(struct jr_bulk *b,uint8_t ep,uint8_t *p,size_t n,int t,size_t *used,int in){
    if(!used)return -1;
    *used=0;
    if(!b||!b->transfer||b->busy||b->failed||!p||!n||n>JR_CHUNK||
       (in?t<=0:t!=0)||!current(b,ep,in))return -1;
    if(b->serial==UINT32_MAX){b->failed=1;return -1;}
    const uint32_t serial=++b->serial,gen=b->generation;
    struct jr_bulk_result result={0};
    b->busy=1;
    for(size_t i=0;i<n;i++)b->buf[i]=in?0:p[i];
    size_t got=0;
    int rc=b->transfer(b->generation,ep,b->buf,n,t,&got,serial,&result);
    if(rc||result.drained!=1||result.generation!=gen||result.serial!=serial||
       result.endpoint!=ep||b->generation!=gen||b->serial!=serial||
       got>n||(!in&&got!=n)||!current(b,ep,in))b->failed=1;
    else{
        if(in)for(size_t i=0;i<got;i++)p[i]=b->buf[i];
        *used=got;
    }
    b->busy=0;
    return b->failed?-1:0;
}
int jr_bulk_write(void*c,uint8_t ep,void*p,size_t n,size_t*u){return io(c,ep,p,n,0,u,0);}
int jr_bulk_read(void*c,uint8_t ep,void*p,size_t n,int t,size_t*u){return io(c,ep,p,n,t,u,1);}

int jr_bulk_completion(uint8_t ep,unsigned pipe,uint32_t status,uint32_t count,
                       size_t requested,size_t *used){
    if(!used)return -1;
    *used=0;
    if(!(ep&15)||(ep&112)||!requested||requested>JR_CHUNK||count>requested)return -1;
    if(ep&128){
        if(pipe!=2||status!=2)return -1;
    }else if(pipe!=1||status!=0||count!=requested)return -1;
    *used=count;
    return 0;
}

