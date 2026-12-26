/* Garmin 4.07 lab only. Caller supplies a serialized, verified profile
 * and a persistent zeroed context. Retry only after verified retirement. */
#include <stdint.h>
struct jr_registration {
 uint32_t (*open)(const uint8_t *,uint32_t,uint32_t,uint32_t);
 volatile uint8_t *clients,*ports,*usb;
 uint32_t state,client,port;
 uint32_t before_c,before_p;
 void (*drop)(volatile uint8_t *,volatile uint8_t *);
 void (*reset)(volatile uint8_t *);
 void (*stop_usb)(void);
};
static unsigned half(volatile uint8_t *p){return p[0]+256u*p[1];}
static int available(volatile uint8_t *table,unsigned stride,unsigned flag){
 unsigned count=0;
 for(unsigned i=0;i<16;i++)count+=table[stride*i+flag]!=0;
 return count<16&&count==half(table);
}
static unsigned mask(volatile uint8_t *t,unsigned step,unsigned off){
 unsigned bits=0;
 for(unsigned i=0;i<16;i++)if(t[i*step+off])bits|=1u<<i;
 return bits;
}
static unsigned first(unsigned bits){
 for(unsigned i=0;i<16;i++)if(!(bits&(1u<<i)))return i;
 return 16;
}
int jr_register407(struct jr_registration *r){
 if(!r||r->state||!r->open||!r->clients||!r->ports||!r->usb)return -1;
 if(*r->usb!=1||!available(r->clients,92,68)||!available(r->ports,116,94))return -2;
 r->before_c=mask(r->clients,92,68);
 r->before_p=mask(r->ports,116,94);
 r->state=1;
 uint8_t endpoint[2]={2,1};
 unsigned c=r->open(endpoint,0,1,0);
 if(c>=16){r->state=3;return -3;}
 volatile uint8_t *client=r->clients+4+92*c;
 unsigned p=half(client+66);
 if(p>=16||client[64]!=1||client[65]!=1||*r->usb||half(r->usb+2)!=p)return -4;
 volatile uint8_t *port=r->ports+4+116*p;
 if(port[90]!=1||port[91]!=1||port[84]!=2||port[85]!=1||half(port+96)!=1||
    half(port+98)!=c)return -5;
 r->client=c;r->port=p;r->state=2;
 return 0;
}
/* Lab: caller serializes all table writers and confirms no USB activity.
 * Only handle the two observed orphan layouts and clean first-allocation
 * failure. Never infer completion of the asynchronous stop from its return. */
static unsigned word(volatile uint8_t *p){return half(p)|(half(p+2)<<16);}
static int baseline(struct jr_registration *r){
 return *r->usb==1 && mask(r->clients,92,68)==r->before_c &&
  mask(r->ports,116,94)==r->before_p&&available(r->clients,92,68)&&available(r->ports,116,94);
}
int jr_recover407(struct jr_registration *r,unsigned quiet){
 if(!r||r->state!=3||quiet!=1)return -1;
 unsigned i=first(r->before_c),j=first(r->before_p);
 if(i>=16||j>=16)return -1;
 volatile uint8_t *c=r->clients+4+92*i,*p=r->ports+4+116*j;
 if(baseline(r)&&!word(c+52)&&!c[64]&&half(c+66)==65535){r->state=0;return 0;}
 if(!r->drop||!r->reset||!r->stop_usb||*r->usb||half(r->usb+2)!=j||
    mask(r->clients,92,68)!=(r->before_c|(1u<<i))||
    mask(r->ports,116,94)!=(r->before_p|(1u<<j))||
    c[64]!=1||c[65]!=1||half(c+66)!=65535||c[16]!=1||
    !word(c+52)||!word(c+56)||word(c+48)||
    p[90]!=1||p[91]!=1||p[84]!=2||p[85]!=1||p[88]!=1||
    half(p+92)!=j||half(p+96)||word(p+8)||word(p+36)||word(p+72)||
    word(p+76)||word(p+80)||!!word(p+40)!=!!word(p+44))return -2;
 unsigned nc=0,np=0;
 for(unsigned k=0;k<16;k++){nc+=(r->before_c>>k)&1;np+=(r->before_p>>k)&1;}
 if(half(r->clients)!=nc+1||half(r->ports)!=np+1)return -2;
 r->state=4;
 r->drop(c+56,c+52);
 if(word(c+52))return -3;
 r->reset(c);
 if(c[64]||half(r->clients)!=nc+1)return -3;
 *(volatile uint16_t *)(void *)r->clients=(uint16_t)nc;
 r->state=5;
 r->stop_usb();
 return 1;
}
int jr_recovered407(struct jr_registration *r,unsigned drained){
 if(!r||r->state!=5||drained!=1||!baseline(r))return -1;
 volatile uint8_t *p=r->ports+4+116*first(r->before_p);
 if(word(p+40)||word(p+76)||p[90]||p[91])return -1;
 r->state=0;return 0;
}

/* 4.07 VM only. The scheduler adapter must defer this to a serialized
 * worker AFTER the original USB task processes its initialization event.
 * Never repost event 0x10 to retry: it reinitializes both USB rings. */
struct jr_start407 {
 volatile uint32_t *task,*rx,*tx,*rx_lock,*tx_lock;
 uint32_t handle,phase;
};
static int ready_ring(volatile uint32_t *q,uint32_t storage){
 return q&&q[0]==0&&q[1]==storage&&!q[2]&&!q[3]&&q[4]==32&&q[5]==8&&!q[6];
}
int jr_start407(struct jr_registration *r,struct jr_start407 *s,uint32_t events,uint32_t handle){
 if(!r||!s||!handle||!s->task||!s->rx_lock||!s->tx_lock||!r->usb||
    s->phase||r->state||events!=0x10||s->task[1]!=handle)return -1;
 /* Static task layout observed in the verified 4.07 VM profile only. */
 if(handle!=0x81b94b40u)return -2;
 volatile uint32_t *t=(volatile uint32_t *)(uintptr_t)handle;
 if(t[1]||t[6]!=7||t[7]!=0x0ed1a247||t[8]!=0x807cdd58)return -2;
 if(s->task[0]||s->task[2]||r->usb[0]!=1||
    !ready_ring(s->rx,0x81b930b4)||!ready_ring(s->tx,0x81b931b4)||
    s->rx_lock[4]!=0x80569cc0||s->tx_lock[4]!=0x80569cd4)return -2;
 s->phase=1;s->handle=handle;
 int rc=jr_register407(r);
 s->phase=rc?3:2;
 return rc;
}

