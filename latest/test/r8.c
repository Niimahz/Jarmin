#include "r8_role.h"
#include "radio_io.h"
#include <string.h>
#include <assert.h>
static uint16_t cfg,status;
static int busy,armed,alive=1;
static struct rhb_bridge_v1 bridge;
static int acquire(void *p,unsigned s,uint32_t g){(void)p; return s!=1 || g!=7;}
static int present(void *p,unsigned s,uint32_t g){return !acquire(p,s,g)&&alive;}
static int read16(void *p,unsigned off,uint16_t *v){(void)p; *v=off?status:cfg;return 0;}
static int write16(void *p,unsigned off,uint16_t v){
    (void)p;assert(off==0);if ((cfg^v)&64) assert(!(cfg&48));
    if (v&16) assert(armed && (status&128));
    cfg=v;return 0;
}
static int arm(void *p){(void)p;armed=1;return 0;}
static int finish(void *p){(void)p;assert(!(cfg&16));if(busy)return -1;cfg=0x461;return 0;}
static const struct rhb_bridge_v1 *get(void *p){(void)p;return &bridge;}
static unsigned request, actual;
static int submit(void *ctx,const uint8_t setup[8],uint8_t *data){
    (void)ctx;
    request=setup[1];
    if(data){assert(request==0x53 && setup[0]==0xc0 && setup[6]==4);
        for(unsigned i=0;i<4;i++)data[i]=0;
    }else assert(request==0x51 && setup[0]==0x40 && !setup[6]);
    return 0;
}
static int complete(void *ctx,unsigned *n){(void)ctx;*n=actual;return 1;}
static int quiet(void *ctx){(void)ctx;return 1;}
static int lost_reply;
static int carrier(void *ctx,const uint8_t *q,size_t len,uint8_t *r,size_t cap,size_t *used)
{
    uint8_t request_bytes[JR_HEADER + JR_CHUNK];
    assert(len<=sizeof(request_bytes));
    memcpy(request_bytes,q,len);
    int rc=jr_dispatch(ctx,request_bytes,len,r,cap,used);
    return lost_reply ? -1 : rc;
}
static int install_ep0(void *ctx,const struct jr_descriptor_set *set,
                       int (*handler)(const struct jr_descriptor_set *,const uint8_t *,
                                      unsigned,struct jr_descriptor_reply *))
{
    assert(set && handler==jr_ep0_descriptor);
    return arm(ctx);
}
static unsigned sent;
static int receive_bytes(void *ctx,uint8_t *data,size_t n,int timeout,size_t *actual)
{
    (void)ctx;
    assert(n==8 && timeout==25);
    memcpy(data,"hello",5);
    *actual=5;
    return 0;
}
static int send_bytes(void *ctx,const uint8_t *data,size_t n,size_t *actual)
{
    (void)ctx;
    *actual=n>199 ? 199 : n;
    for (size_t i=0;i<*actual;++i) assert(data[i]==(uint8_t)(sent+i));
    sent+=(unsigned)*actual;
    return 0;
}
int main(void){
    const struct jr_r8_board b={acquire,present,read16,write16,arm,finish,get};
    struct jr_r8 r={.ops=&b};const struct rhb_bridge_v1 *out;
    cfg=0x461;
    assert(jr_r8_roles.begin(&r,0,7)<0 && cfg==0x461);
    assert(!jr_r8_roles.begin(&r,1,7) && cfg==0x401);
    assert(!jr_r8_roles.poll(&r,1,7,&out));
    status=128;assert(!jr_r8_roles.poll(&r,1,7,&out) && cfg==0x411);
    status=0xa0;assert(!jr_r8_roles.poll(&r,1,7,&out));
    status=0xb0;assert(jr_r8_roles.poll(&r,1,7,&out)==1 && out==&bridge);
    alive=0;assert(jr_r8_roles.poll(&r,1,7,&out)<0 && !out);
    busy=1;assert(jr_r8_roles.restore(&r,1,7)<0 && r.owned);
    busy=0;assert(!jr_r8_roles.restore(&r,1,7) && !r.owned && cfg==0x461);
    const struct jr_host_control host={submit,complete,quiet};
    r.host=&host;alive=1;actual=3;
    assert(!jr_r8_roles.begin(&r,1,7) && request==0x53);
    assert(jr_r8_roles.poll(&r,1,7,&out)<0 && cfg==0x461);
    assert(!jr_r8_roles.restore(&r,1,7));
    actual=4;
    assert(!jr_r8_roles.begin(&r,1,7) && request==0x53);
    assert(!jr_r8_roles.poll(&r,1,7,&out) && request==0x51 && cfg==0x461);
    actual=0;
    assert(!jr_r8_roles.poll(&r,1,7,&out) && cfg==0x461);
    assert(!jr_r8_roles.poll(&r,1,7,&out) && cfg==0x401);
    assert(!jr_r8_roles.restore(&r,1,7));
    struct jr_r8_board local=b;
    local.bridge=0;
    r.ops=&local;
    actual=4;
    assert(jr_r8_begin_local(&r,1,8)<0);
    assert(!jr_r8_begin_local(&r,1,7));
    assert(!jr_r8_poll_local(&r,1,7));
    actual=0;
    assert(!jr_r8_poll_local(&r,1,7));
    assert(!jr_r8_poll_local(&r,1,7));
    assert(!jr_r8_poll_local(&r,1,7));
    assert(jr_r8_poll_local(&r,1,7)==1);
    assert(jr_r8_restore_local(&r,0,7)<0 && r.owned);
    assert(!jr_r8_restore_local(&r,1,7));
    const struct jr_descriptor_set descriptors={0};
    r.arm_ep0=install_ep0;
    r.descriptors=&descriptors;
    struct jr_lease lease={.port={.generation=7},.slot=1,.role=&r};
    struct jr_proxy proxy={.generation=7,.slot=1,.exchange=carrier,.channel=&lease};
    struct jr_remote_role remote={.ports={NULL,&proxy},.bridges={NULL,&bridge}};
    const struct jr_device_stream stream={NULL,receive_bytes,send_bytes};
    lease.stream=&stream;
    uint8_t data[700];
    assert(jr_stream_read(NULL,&proxy,data,8,25)<0);
    actual=4;
    for (int path=JR_UNKNOWN; path<=JR_OTHER_PORT; ++path) {
        lease.route=path;
        lease.route_generation=7;
        assert(jr_remote_roles.begin(&remote,1,7)<0 && !r.owned);
    }
    lease.route=JR_PORT0_INDEPENDENT;
    lease.route_generation=6;
    assert(jr_remote_roles.begin(&remote,1,7)<0 && !r.owned);
    lease.route_generation=7;
    lease.stream=NULL;
    assert(jr_remote_roles.begin(&remote,1,7)<0 && !r.owned);
    lease.stream=&stream;
    assert(!jr_remote_roles.begin(&remote,1,7));
    assert(!jr_remote_roles.poll(&remote,1,7,&out));
    actual=0;
    for (int i=0;i<3;++i) assert(!jr_remote_roles.poll(&remote,1,7,&out));
    assert(jr_remote_roles.poll(&remote,1,7,&out)==1 && out==&bridge);
    assert(jr_stream_read(NULL,&proxy,data,8,25)==5 && !memcmp(data,"hello",5));
    for (unsigned i=0;i<sizeof(data);++i) data[i]=(uint8_t)i;
    assert(jr_stream_write(NULL,&proxy,data,sizeof(data)) && sent==sizeof(data));
    alive=0;
    assert(jr_stream_read(NULL,&proxy,data,8,25)<0);
    alive=1;
    lease.route=JR_UNKNOWN;
    assert(!jr_remote_roles.restore(&remote,1,7) && !r.owned);
    lease.route=JR_PORT0_INDEPENDENT;
    lost_reply=1;
    assert(jr_remote_roles.begin(&remote,1,7)<0 && r.owned && proxy.fenced);
    assert(jr_remote_roles.poll(&remote,1,7,&out)<0 && !out);
    /* Radio carrier teardown retires the lease locally after an uncertain reply. */
    assert(!jr_r8_restore_local(&r,1,7) && !r.owned);
}

