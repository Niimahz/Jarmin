#include "packet_link.h"
#include <assert.h>
#include <string.h>
typedef int (*cross_fn)(const uint8_t *,size_t,uint8_t *);
struct queue {uint8_t data[3][255];size_t n[3];unsigned wr,rd;};
static struct queue req,rep;
static struct jr_link server;
static struct jr_lease lease;
static int fault;
static unsigned writes;
static cross_fn cross,back;
static int send_frame(void *ctx,const uint8_t *p,size_t n){
    struct queue *q=ctx;
    assert(q->wr<3 && n<=255);
    unsigned i=q->wr++;
    q->n[i]=n;
    if(cross && q==&req)return cross(p,n,q->data[i]);
    if(back && q==&rep)return back(p,n,q->data[i]);
    memcpy(q->data[i],p,n);
    return 0;
}
static int receive_frame(void *ctx,uint8_t *p,size_t cap,size_t *n){
    struct queue *q=ctx==&req?&rep:&req;
    if(q==&rep && !q->wr && jr_packet_serve(&server,&lease))return -1;
    unsigned i=q->rd++;
    if(i>=q->wr||q->n[i]>cap)return -1;
    *n=q->n[i];memcpy(p,q->data[i],*n);
    if(q==&req && i==1 && fault){
        if(fault==1)p[9]=0;
        if(fault==2)p[7]^=1;
        if(fault==3)p[3]^=1;
        if(fault==4)(*n)--;
    }
    return 0;
}
static int write_bytes(void *ctx,uint8_t ep,void *b,size_t n,size_t *used){
    (void)ctx;assert(ep==2);
    for(size_t i=0;i<n;i++)assert(((uint8_t*)b)[i]==(uint8_t)i);
    *used=n;writes++;return 0;
}
static int read_bytes(void *ctx,uint8_t ep,void *b,size_t n,int ms,size_t *used){
    (void)ctx;assert(ep==129&&ms==20);
    for(size_t i=0;i<n;i++)((uint8_t*)b)[i]=(uint8_t)(255-i);
    *used=n;return 0;
}
int exercise_link(cross_fn fn,cross_fn reply,int error,size_t n){
    cross=fn;back=reply;fault=error;writes=0;
    const struct jarmin_usb_port_ops ops={.session={.bulk=write_bytes},.bulk_read=read_bytes};
    lease=(struct jr_lease){.slot=1,.claimed=1,.port={.generation=7,.ops=&ops},.ep_in=129,.ep_out=2};
    struct jr_link client={.generation=7,.context=&req,.send=send_frame,.receive=receive_frame};
    server=client;server.context=&rep;
    struct jr_proxy proxy={.slot=1,.generation=7,.channel=&client,.exchange=jr_packet_exchange};
    uint8_t data[512];size_t done=0;
    assert(n<=512);
    for(size_t i=0;i<n;i++)data[i]=(uint8_t)i;
    req.rd=req.wr=rep.rd=rep.wr=0;
    int rc=jr_proxy_ops.session.bulk(&proxy,2,data,n,&done);
    if(error){
        assert(rc && !writes && !done && server.fenced && client.fenced && proxy.fenced);
        return 0;
    }
    assert(!rc && done==n && writes==1);
    req.rd=req.wr=rep.rd=rep.wr=0;
    assert(!jr_proxy_ops.bulk_read(&proxy,129,data,n,20,&done) && done==n);
    for(size_t i=0;i<n;i++)assert(data[i]==(uint8_t)(255-i));
    return 0;
}

