#include "pnd_session.h"
#include "radio_io_wire.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int receipt(struct jr_pnd_session *s,uint32_t gen,uint32_t seq){
 uint8_t w[36]={20,0,0,0,0x52,0x4a,0,0,24},dst=77;
 jr_put(w+12,seq);jr_put(w+16,0x4a494f31);
 w[20]=JR_RX_ACK;w[21]=1;jr_put(w+24,gen);
 int rc=jr_pnd_take_write(s,gen,&dst,1,w,sizeof w);
 assert(dst==77);
 return rc;
}
static int send_read(struct jr_pnd_session *s){
 uint8_t msg[20]={'J','I','O','1',JR_READ,1,129},wire[36];
 jr_put(msg+8,7);
 return jr_pnd_forward(s,7,wire,sizeof wire,msg,sizeof msg);
}
int main(void){
 /* Fixture immediately after successful confirmation. */
 struct jr_pnd_session s={.generation=7,.state=2};
 for(unsigned i=1;i<=JR_RX_DEPTH;i++){
  assert(send_read(&s)==36);
  assert(!jr_pnd_forward_done(&s,7,i,36,1));
 }
 assert(!send_read(&s));
 assert(!receipt(&s,7,2));
 assert(send_read(&s)==36);
 struct jr_pnd_session before=s;
 assert(receipt(&s,6,5)<0 && !memcmp(&before,&s,sizeof s));
 assert(receipt(&s,7,8)<0 && !memcmp(&before,&s,sizeof s));
 assert(!receipt(&s,7,5) && s.consumed==5);
 assert(!receipt(&s,7,7) && s.consumed==5);
 assert(!receipt(&s,7,7) && s.pending==36);
 struct jr_pnd_session bad=s;
 assert(jr_pnd_forward_done(&bad,7,7,35,1)<0 && bad.consumed==5);
 assert(receipt(&bad,7,7)<0 && send_read(&bad)<0);
 bad=s;
 jr_pnd_stop(&bad);
 assert(jr_pnd_forward_done(&bad,7,7,36,1)<0 && bad.consumed==5);
 bad=s;
 assert(jr_pnd_forward_done(&bad,7,7,36,0)<0 && bad.consumed==5);
 assert(!jr_pnd_forward_done(&s,7,7,36,1) && s.consumed==7);
 assert(send_read(&s)==36 && !jr_pnd_forward_done(&s,7,8,36,1));
 uint8_t w[37]={20,0,0,0,0x52,0x4a,0,0,25},dst=0;
 jr_put(w+12,1);jr_put(w+16,0x4a494f31);
 w[20]=JR_WRITE;w[21]=1;w[22]=2;jr_put(w+24,7);jr_put(w+32,1);w[36]=42;
 assert(jr_pnd_take_write(&s,7,&dst,1,w,sizeof w)==1 && dst==42);
 assert(!receipt(&s,7,8) && s.consumed==8 && s.pending==1 && s.tx==1);
 assert(!jr_pnd_written(&s,7,1,1,1));
 puts("PASS: full window, overlapping ACK, duplicate, future, short, stop, drain, phone TX");
}
