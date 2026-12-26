#define _XOPEN_SOURCE 700
#include "../radio/pnd_claim.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdatomic.h>
enum { N=4, ROUNDS=1000 };
static pthread_barrier_t phase;
static atomic_uint wins, polls, returns;
static uint32_t token=64;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static int fifo(void *ctx,unsigned op,uint32_t *p){
 (void)ctx;
 assert(!pthread_mutex_lock(&mutex));
 int r=0;
 if(op==272){
  ++polls;
  *p=token;token=0;
  if(!*p)r=-50;
 }else{
  assert(op==264&&!token&&*p==64);
  token=*p;++returns;
 }
 assert(!pthread_mutex_unlock(&mutex));
 return r;
}
static int peek(void *ctx,uint32_t a,unsigned width,uint32_t *v){
 (void)ctx;assert(width==2);
 *v=a==0x38099550?255:0;
 const unsigned b[]={0x1c096c40,0x1c096ec4,0x1c097148},p[]={4,3,6};
 for(unsigned i=0;i<3;i++){
  unsigned row=b[i]+104;
  if(a==row)*v=1;
  if(a==row+12)*v=p[i];
  if(a==row+14)*v=i==2?64:512;
 }
 return 0;
}
static void sync_phase(void){
 int rc=pthread_barrier_wait(&phase);
 assert(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD);
}
static void *worker(void *unused){
 (void)unused;
 struct jr_claim c={0};
 struct jr_irq_owner o={7,7,1,0,0,0,peek,NULL};
 for(unsigned i=1;i<=ROUNDS;i++){
  o.epoch=i;
  sync_phase();
  int r=jr_claim_start(&c,fifo,NULL,64,&o,8);
  assert(r==0||r==1);
  if(!r)++wins;
  sync_phase();
  assert(wins==i);
  if(!r){
   assert(jr_claim_release(&c,7,i,0)<0);
   assert(!jr_claim_release(&c,7,i,1));
   assert(jr_claim_release(&c,7,i,1)<0);
  }
 }
 return NULL;
}
int main(void){
 pthread_t t[N];
 assert(!pthread_barrier_init(&phase,NULL,N));
 for(unsigned i=0;i<N;i++)assert(!pthread_create(t+i,NULL,worker,NULL));
 for(unsigned i=0;i<N;i++)assert(!pthread_join(t[i],NULL));
 assert(polls==N*ROUNDS&&wins==ROUNDS&&returns==wins&&token==64);
 assert(!pthread_barrier_destroy(&phase));
 printf("PASS %u host threads: %u attempts, %u claims, %u returns\n",N,polls,wins,returns);
}

