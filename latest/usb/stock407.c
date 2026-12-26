#include "profile/native_binding.h"
/* Serialized test loader only. No reuse or concurrent destruction. */
enum { CAPACITY=32 };
static j407_native_gate gate;
static j407_abi_mutex anchor, slots[CAPACITY];
static unsigned next;
int jr_stock_prepare(const j407_native_gate *g){
 if(gate.admit || !j407_bind_mutex(&anchor,g) || !anchor.ops->task())return 0;
 gate=*g;
 return 1;
}
uintptr_t jr_stock_tid(void){
 return gate.admit && gate.admit(gate.ctx)==1 ? anchor.ops->task() : 0;
}
uintptr_t jr_stock_current(void *ctx){(void)ctx;return jr_stock_tid();}
void *jr_stock_create(void){
 if(!jr_stock_tid() || next>=CAPACITY || !j407_bind_mutex(slots+next,&gate))return NULL;
 return slots+next++;
}
static int live(void *p){
 if(!jr_stock_tid())return 0;
 for(unsigned i=0;i<next;i++)if(p==slots+i)return slots[i].ops!=NULL;
 return 0;
}
int jr_stock_try(void *p){return !(live(p) && j407_abi_try(p));}
int jr_stock_unlock(void *p){return !(live(p) && j407_bind_unlock(p,&gate));}
int jr_stock_destroy(void *p){
 j407_abi_mutex *m=p;
 if(!live(p)||m->raw.words[2]||(m->raw.words[5]&65535))return 1;
 m->ops=NULL;
 return 0;
}

#include "profile/native_wait.h"
/* Explicit emulator fixture, never registered as the runtime blocking lock.
 * ticks are relative, uncalibrated. The caller supplies a pinned result. */
struct jr_wait_sample {uint32_t start,end;};
int jr_stock_lab_wait(void *p,uint32_t ticks,struct jr_wait_sample *sample){
 uint32_t status;
 __asm__ volatile("mrs %0,cpsr":"=r"(status));
 if(!sample || ticks>INT32_MAX || (status&0xdf)!=0x1f || !live(p))return -1;
 uintptr_t t=jr_stock_tid();
 if(t<0x23012000u || t>0x23012200u || (t&255u))return -1;
 volatile uint32_t *task=(volatile uint32_t *)t;
 if(*((volatile uint8_t *)t+22)!=1 || (ticks && !task[0]))return -1;
 uint32_t (*now)(void)=(uint32_t (*)(void))(uintptr_t)0x801b06f1u;
 sample->start=now();
 int result=j407_native_wait_ticks(p,(j407_stock_wait_fn)(uintptr_t)0x801b02a5u,ticks);
 sample->end=now();
 return jr_stock_tid()==t ? result : -1;
}

/* Synthetic owner task for the test VM. The runner models the external
 * timer source and reschedule boundary. Only stock code changes scheduler
 * lists, ticks, signals, saved frames and the current-task pointer. */
static int sem_live(void *p);
int jr_stock_lab_sem_signal(void *,uint32_t *);
int jr_stock_lab_owner(void *p,uint32_t pulses){
 const uintptr_t owner=0x23012100u,worker=0x23012200u;
 volatile uint32_t *head=(volatile uint32_t *)0x81135f18u;
 void (*tick)(uint32_t)=(void (*)(uint32_t))(uintptr_t)0x801b0938u;
 void (*dispatch)(uintptr_t)=(void (*)(uintptr_t))(uintptr_t)0x801af945u;
 if(pulses>1024 || jr_stock_tid()!=owner || (!live(p) && !sem_live(p)) || head[4]!=worker)return -1;
 while(pulses--){
  tick(1);
  if(*head==worker){
   dispatch(owner);
   return 1;
  }
  if(*head!=owner)return -1;
 }
 if(sem_live(p))return jr_stock_lab_sem_signal(p,NULL);
 return jr_stock_unlock(p);
}

/* Known test frames only. Each semaphore lives for a single VM scenario. */
extern int j407_bind_sem_signal(void *,uint32_t *,const j407_native_gate *);
static uint32_t sems[6][8];
static unsigned used;
void *jr_stock_lab_sem_new(void){
 if(used>=6 || jr_stock_tid()!=0x23012000u ||
    *(volatile uint32_t *)0x81135f28u!=0x23012200u)return NULL;
 uint32_t *s=sems[used++];
 void (*init)(void *,uint32_t)=(void (*)(void *,uint32_t))(uintptr_t)0x8028a005u;
 init(s,1);
 return s[6]==0x0af1a323u && s[7]==1 && s[2]==0x23012200u ? s : NULL;
}
static int sem_live(void *p){
 return used && p==sems[used-1] && sems[used-1][6]==0x0af1a323u;
}
int jr_stock_lab_sem_wait(void *p,uint32_t ticks,uint32_t *track){
 uint32_t status;
 __asm__ volatile("mrs %0,cpsr":"=r"(status));
 if((status&0xdf)!=0x1f || !sem_live(p) || jr_stock_tid()!=0x23012000u ||
    !track || *track==UINT32_MAX || ticks>1024)return -1;
 int (*wait_fn)(void *,uint32_t *,uint32_t)=
  (int (*)(void *,uint32_t *,uint32_t))(uintptr_t)0x8028a985u;
 int r=wait_fn(p,track,ticks);
 return r==0 ? 1 : r==2 ? 0 : -1;
}
int jr_stock_lab_sem_signal(void *p,uint32_t *track){
 return sem_live(p) && jr_stock_tid() && j407_bind_sem_signal(p,track,&gate);
}
int jr_stock_lab_sem_close(void *p){
 if(!sem_live(p) || jr_stock_tid()!=0x23012000u || ((volatile uint32_t *)p)[3])return 0;
 void (*close_fn)(void *)=(void (*)(void *))(uintptr_t)0x80289e19u;
 close_fn(p);
 return !sem_live(p);
}

/* Profile callbacks for the ARM scheduler fixture. No concurrent teardown. */
#include "profile/security.h"
void *jr_sync_new(void *ctx){(void)ctx;return jr_stock_create();}
int jr_sync_free(void *ctx,void *p){(void)ctx;return jr_stock_destroy(p);}
int jr_sync_unlock(void *ctx,void *p){(void)ctx;return jr_stock_unlock(p);}
static int frame_ok(void){
 uint32_t status;
 __asm__ volatile("mrs %0,cpsr":"=r"(status));
 uintptr_t t=jr_stock_tid();
 return (status&0xdf)==0x1f && t>=0x23012000u && t<=0x23012300u &&
        !(t&255u) && *(volatile uint32_t *)0x81135f28u==0x23012200u;
}
int jr_sync_lock(void *ctx,void *p){
 (void)ctx;
 if(!live(p))return 22;
 if(!jr_stock_try(p))return 0;
 j407_abi_mutex *m=p;
 if(!frame_ok() || !m->raw.words[2] || m->raw.words[2]==jr_stock_tid())return 16;
 int (*take)(void *,uint32_t,void *,uint32_t)=
 (int (*)(void *,uint32_t,void *,uint32_t))(uintptr_t)0x801b02a5u;
 return take(p,UINT32_MAX,NULL,1)==0 && m->raw.words[2]==jr_stock_tid()?0:16;
}

/* Single-core LAB, two waiters per condition. One counting semaphore per
 * waiter preserves a notification between unlock and sleeping. The active
 * bit remains set through reacquisition. Lifecycle operations serialized. */
typedef struct {
 uint32_t sem[2][8];
 atomic_uint active,waiting;
 int alive;
} lab_cv;
static lab_cv conditions[4];
static unsigned count_cv;
static int valid_cv(lab_cv *v){
 for(unsigned i=0;i<count_cv;i++)if(v==conditions+i)return v->alive;
 return 0;
}
void *jr_sync_cv_new(void *ctx){
 (void)ctx;
 if(!frame_ok() || count_cv>=4)return NULL;
 lab_cv *v=conditions+count_cv++;
 void (*init)(void *,uint32_t)=(void (*)(void *,uint32_t))(uintptr_t)0x8028a005u;
 for(unsigned i=0;i<2;i++){
  init(v->sem[i],0);
  if(v->sem[i][6]!=0x0af1a323u || v->sem[i][7])return NULL;
 }
 v->alive=1;
 return v;
}
int jr_sync_cv_free(void *ctx,void *p){
 (void)ctx;
 lab_cv *v=p;
 if(!frame_ok() || !valid_cv(v) || atomic_load(&v->active))return 16;
 void (*close_fn)(void *)=(void (*)(void *))(uintptr_t)0x80289e19u;
 for(unsigned i=0;i<2;i++)if(v->sem[i][3] || v->sem[i][7])return 16;
 v->alive=0;
 for(unsigned i=0;i<2;i++)close_fn(v->sem[i]);
 return 0;
}
int jr_sync_cv_wait(void *ctx,void *p,void *lock){
 lab_cv *v=p;
 j407_abi_mutex *m=lock;
 if(!frame_ok() || !valid_cv(v) || !live(m) || m->raw.words[2]!=jr_stock_tid())return 22;
 unsigned i;
 for(i=0;i<2;i++)if(!(atomic_fetch_or(&v->active,1u<<i)&(1u<<i)))break;
 if(i==2)return 16;
 unsigned bit=1u<<i;
 atomic_fetch_or(&v->waiting,bit);
 if(jr_sync_unlock(ctx,m)){
  atomic_fetch_and(&v->waiting,~bit);
  atomic_fetch_and(&v->active,~bit);
  return 22;
 }
 int (*take)(void *,uint32_t *,uint32_t)=
 (int (*)(void *,uint32_t *,uint32_t))(uintptr_t)0x8028a985u;
 int r=take(v->sem[i],NULL,UINT32_MAX);
 int rc=jr_sync_lock(ctx,m);
 if(r || rc || (atomic_load(&v->waiting)&bit))return 16; /* quarantine */
 atomic_fetch_and(&v->active,~bit);
 return 0;
}
int jr_sync_cv_notify(void *ctx,void *p,int all){
 (void)ctx;
 lab_cv *v=p;
 if(!frame_ok() || !valid_cv(v))return 22;
 unsigned mask=atomic_load(&v->waiting),bits;
 do{bits=all?mask:(mask & (0u-mask));}
 while(!atomic_compare_exchange_weak(&v->waiting,&mask,mask & ~bits));
 for(unsigned i=0;i<2;i++)
  if((bits&(1u<<i)) && !j407_bind_sem_signal(v->sem[i],NULL,&gate))return 16;
 return 0;
}
/* Scheduled ARM tasks for exercising the registered service table. */
int jr_sync_notifier(j407_cv *cv,j407_mutex *m,int all){
 if(j407_mutex_lock(m))return -1;
 if(all){if(j407_cv_broadcast(cv))return -2;}
 else if(j407_cv_signal(cv))return -3;
 return j407_mutex_unlock(m);
}
int jr_sync_second(j407_cv *cv,j407_mutex *m,int all,volatile uint32_t *done){
 if(!all || (jr_stock_tid()!=0x23012000u && j407_mutex_lock(m)) || j407_cv_wait(cv,m))return -1;
 if(((j407_abi_mutex *)m->handle)->raw.words[2]!=jr_stock_tid())return -2;
 if(j407_mutex_unlock(m))return -3;
 *done=1;
 void (*signal)(uintptr_t,uint32_t)=(void (*)(uintptr_t,uint32_t))(uintptr_t)0x801afda8u;
 signal(jr_stock_tid()==0x23012000u ? 0x23012100u : 0x23012000u,1);
 return 0;
}

