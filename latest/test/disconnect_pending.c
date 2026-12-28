#include "pnd_session.h"
#include "radio_io_wire.h"
#include "early_usb.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { TEST_CLOSED=3, TEST_PHONE_OUT=4, TEST_PND_OUT=5, TEST_READY=2 };

static int send_read(struct jr_pnd_session *s,uint8_t *out,size_t cap){
 uint8_t msg[20]={'J','I','O','1',JR_READ,1,129};
 jr_put(msg+8,7);
 return jr_pnd_forward(s,7,out,cap,msg,sizeof msg);
}

static void pnd_out_disconnect(void){
 struct jr_pnd_session s={.generation=7,.state=TEST_READY};
 uint8_t out[36],guard[36];
 assert(send_read(&s,out,sizeof out)==36);
 assert(s.state==TEST_PND_OUT && s.sequence==1 && s.pending==36);
 jr_pnd_stop(&s);
 assert(s.state==TEST_CLOSED);
 memset(guard,0xa5,sizeof guard);
 for(unsigned i=0;i<2;i++)
  assert(send_read(&s,guard,sizeof guard)<0);
 for(unsigned i=0;i<sizeof guard;i++)assert(guard[i]==0xa5);
 assert(s.state==TEST_CLOSED && s.sequence==1 && s.pending==36);
 assert(jr_pnd_forward_done(&s,7,1,36,1)<0 && s.state==TEST_CLOSED && s.consumed==0);
}

static void phone_out_disconnect(void){
 struct jr_pnd_session s={.generation=7,.state=TEST_READY};
 uint8_t w[37]={20,0,0,0,0x52,0x4a,0,0,25},dst[1]={0};
 jr_put(w+12,1);jr_put(w+16,0x4a494f31);
 w[20]=JR_WRITE;w[21]=1;w[22]=2;jr_put(w+24,7);jr_put(w+32,1);w[36]=42;
 assert(jr_pnd_take_write(&s,7,dst,sizeof dst,w,sizeof w)==1 && dst[0]==42);
 assert(s.state==TEST_PHONE_OUT && s.tx==1 && s.pending==1);
 jr_pnd_stop(&s);
 assert(s.state==TEST_CLOSED);
 dst[0]=0;
 assert(jr_pnd_take_write(&s,7,dst,sizeof dst,w,sizeof w)<0);
 assert(dst[0]==0 && s.state==TEST_CLOSED && s.tx==1 && s.pending==1);
 assert(jr_pnd_written(&s,7,1,1,1)<0 && s.state==TEST_CLOSED);
 uint8_t guard[36];
 memset(guard,0x5a,sizeof guard);
 assert(send_read(&s,guard,sizeof guard)<0 && guard[0]==0x5a && s.state==TEST_CLOSED);
}

struct steps { int allow_drain,allow_resume; unsigned drains,resumes; };

static int drain(void *ctx,uint32_t key){
 struct steps *p=ctx;
 assert(key==14);
 ++p->drains;
 return p->allow_drain?0:-1;
}
static int resume(void *ctx,uint32_t key){
 struct steps *p=ctx;
 assert(key==14);
 ++p->resumes;
 return p->allow_resume?0:-1;
}

static void return_only_after_drain(void){
 struct jr_manual_usb mode={0};
 struct steps st={0};
 mode.attachment=14;mode.route=JR_FRONT_NEGOTIATE;mode.armed=1;
 assert(jr_manual_return_stock(&mode,14,drain,resume,&st)==JR_FRONT_WAIT);
 assert(st.drains==1 && st.resumes==0 && mode.route==JR_FRONT_NEGOTIATE);
 st.allow_drain=1;
 assert(jr_manual_return_stock(&mode,14,drain,resume,&st)==JR_FRONT_WAIT);
 assert(st.drains==2 && st.resumes==1 && mode.returning==JR_RESUMING);
 assert(mode.route==JR_FRONT_NEGOTIATE);
 st.allow_resume=1;
 assert(jr_manual_return_stock(&mode,14,drain,resume,&st)==JR_FRONT_STOCK);
 assert(st.drains==2 && st.resumes==2 && mode.route==JR_FRONT_STOCK && !mode.armed);
 assert(jr_manual_return_stock(&mode,14,drain,resume,&st)==JR_FRONT_STOCK);
 assert(st.drains==2 && st.resumes==2);
}

int main(void){
 pnd_out_disconnect();
 phone_out_disconnect();
 return_only_after_drain();
 puts("PASS: pending transfer disconnect closes session, no retry, OEM return waits for drain");
 return 0;
}
