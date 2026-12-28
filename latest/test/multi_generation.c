#include "pnd_session.h"
#include "radio_io_wire.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { WAITING=1, READY=2, CLOSED=3, PHONE_OUT=4, PND_OUT=5 };

static const uint16_t profile[24]={
 4,0x4311,0x1c28,0x2200, 6,0x8382,4,0x2040,
 3,0x4383,0x1c28,0x2200, 2,0x4781,0x3c08,0x1200, 1,0x4312,0x3c08,0x1200,
 7,0x8083,5, 0x1004
};

struct owner_ctx { uint32_t packet; unsigned configured; };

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

static void make_confirm(uint8_t p[16]){
 memset(p,0,16);p[4]=6;p[8]=4;
}

static void begin_session(struct jr_pnd_session *s,struct jr_irq_owner *o,
                          struct owner_ctx *c,uint32_t gen,uint32_t epoch){
 uint8_t out[12];
 memset(s,0,sizeof *s);
 *c=(struct owner_ctx){.packet=4,.configured=1};
 memset(o,0,sizeof *o);
 o->generation=gen;o->epoch=epoch;o->pipe=7;o->device=1;
 o->exclusive=1;o->hub_mask=0;o->read=owner_read;o->context=c;
 assert(jr_pnd_begin(s,gen,o,profile,24,out,sizeof out)==12);
 assert(s->state==WAITING && s->generation==gen && s->epoch==epoch);
 assert(out[4]==5);
 for(unsigned i=0;i<12;i++)if(i!=4)assert(!out[i]);
}

static int send_read(struct jr_pnd_session *s,uint32_t gen,uint8_t out[36]){
 uint8_t msg[20]={'J','I','O','1',JR_READ,1,129};
 jr_put(msg+8,gen);
 return jr_pnd_forward(s,gen,out,36,msg,sizeof msg);
}

static void write_record(uint8_t w[37],uint32_t gen,uint32_t tx,uint8_t payload){
 memset(w,0,37);
 w[0]=20;w[4]=0x52;w[5]=0x4a;w[8]=25;
 jr_put(w+12,tx);jr_put(w+16,0x4a494f31);
 w[20]=JR_WRITE;w[21]=1;w[22]=2;
 jr_put(w+24,gen);jr_put(w+32,1);w[36]=payload;
}

static void ack_record(uint8_t w[36],uint32_t gen,uint32_t done){
 memset(w,0,36);
 w[0]=20;w[4]=0x52;w[5]=0x4a;w[8]=24;
 jr_put(w+12,done);jr_put(w+16,0x4a494f31);
 w[20]=JR_RX_ACK;w[21]=1;jr_put(w+24,gen);
}

struct gen_epoch { uint32_t gen,epoch; };

static void run_pairs(const struct gen_epoch *pairs,unsigned count){
 assert(count==2||count==3);
 for(unsigned i=0;i<count;i++){
  struct jr_pnd_session s;
  struct jr_irq_owner o;
  struct owner_ctx c;
  uint32_t gen=pairs[i].gen;
  uint8_t out[36],ack[16];
  begin_session(&s,&o,&c,gen,pairs[i].epoch);
  if(i){
   struct jr_pnd_session bad;
   struct jr_irq_owner bo;
   struct owner_ctx bc;
   begin_session(&bad,&bo,&bc,gen,pairs[i].epoch);
   make_confirm(ack);
   assert(jr_pnd_confirm(&bad,pairs[i-1].gen,ack,sizeof ack)<0);
   assert(bad.state==CLOSED && bad.generation==gen && bad.epoch==pairs[i].epoch);
  }
  make_confirm(ack);
  assert(!jr_pnd_confirm(&s,gen,ack,sizeof ack) && s.state==READY);
  assert(send_read(&s,gen,out)==36);
  assert(s.state==PND_OUT && s.sequence==1 && s.pending==36);
  assert(!jr_pnd_forward_done(&s,gen,1,36,1) && s.state==READY && !s.pending);
  uint8_t w[37],dst=0;
  write_record(w,gen,1,42);
  assert(jr_pnd_take_write(&s,gen,&dst,1,w,sizeof w)==1 && dst==42);
  assert(s.state==PHONE_OUT && s.tx==1 && s.pending==1);
  assert(!jr_pnd_written(&s,gen,1,1,1) && s.state==READY && !s.pending);
  uint8_t a[36];
  ack_record(a,gen,1);
  assert(jr_pnd_credit(&s,a,sizeof a)==1 && s.consumed==1);
  uint32_t seq=1;
  for(unsigned k=0;k<JR_RX_DEPTH;k++){
   assert(send_read(&s,gen,out)==36);
   ++seq;
   assert(s.sequence==seq);
   assert(!jr_pnd_forward_done(&s,gen,seq,36,1));
  }
  assert(!send_read(&s,gen,out));
  if(i){
   for(unsigned old=0;old<i;old++){
    uint32_t old_gen=pairs[old].gen;
    struct jr_pnd_session before=s;
    uint8_t old_ack[36];
    ack_record(old_ack,old_gen,2);
    assert(jr_pnd_credit(&s,old_ack,sizeof old_ack)<0);
    assert(!memcmp(&before,&s,sizeof s));
    uint8_t old_dst=0x77;
    assert(jr_pnd_take_write(&s,old_gen,&old_dst,1,old_ack,sizeof old_ack)<0);
    assert(old_dst==0x77 && !memcmp(&before,&s,sizeof s));
    assert(!send_read(&s,gen,out) && !memcmp(&before,&s,sizeof s));
    struct jr_pnd_session bad=s;
    uint8_t guard[36];
    memset(guard,0xa5,sizeof guard);
    assert(send_read(&bad,old_gen,guard)<0);
    assert(bad.state==CLOSED && bad.sequence==s.sequence && bad.consumed==s.consumed);
    for(unsigned k=0;k<sizeof guard;k++)assert(guard[k]==0xa5);
    bad=s;
    uint8_t old_w[37];
    write_record(old_w,old_gen,s.tx+1,9);
    old_dst=0x66;
    assert(jr_pnd_take_write(&bad,old_gen,&old_dst,1,old_w,sizeof old_w)<0);
    assert(old_dst==0x66 && bad.state==CLOSED && bad.tx==s.tx);
   }
  }
  ack_record(a,gen,2);
  uint8_t ack_dst=0x55;
  assert(!jr_pnd_take_write(&s,gen,&ack_dst,1,a,sizeof a));
  assert(ack_dst==0x55 && s.consumed==2);
  assert(send_read(&s,gen,out)==36);
  ++seq;
  assert(s.sequence==seq);
  assert(!jr_pnd_forward_done(&s,gen,seq,36,1));
  assert(!send_read(&s,gen,out));
  jr_pnd_stop(&s);
  assert(s.state==CLOSED);
 }
}

int main(void){
 static const struct gen_epoch two[]={{7,11},{8,12}};
 static const struct gen_epoch three[]={{21,31},{22,32},{23,33}};
 run_pairs(two,2);
 run_pairs(three,3);
 puts("PASS: two and three generation/epoch cycles reject stale frames and ACKs without refilling capacity");
 return 0;
}
