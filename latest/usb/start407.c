#include "start407.h"
_Static_assert(sizeof(j407_services)==56 && offsetof(j407_native_profile,tick_hz)==64 &&
 sizeof(struct jr_runtime407)==32 && sizeof(struct jr_boot407)==20,"ARM32 ABI");
struct _reent;
extern int rhb_prepare_runtime(const struct jr_runtime407 *);
extern int j407_scope_reclaim_crypto(struct _reent *);
extern int j407_scope_install(const struct jarmin_task_ops *,const struct jarmin_alloc *,int (*)(struct _reent *));
extern struct _reent *j407_scope_current(void);
static uint32_t word(const unsigned char *b){
 return b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
static int complete(const void *table,unsigned size){
 const unsigned char *b=table;
 if(!b || ((uintptr_t)b&3) || word(b)!=1 || word(b+4)!=size)return 0;
 for(unsigned off=8;off<size;off+=4)if(!word(b+off))return 0;
 return 1;
}
static int check_front(const struct jr_front_config *f){
 struct jarmin_usb_candidate a[32];
 int n=jarmin_usb_candidates(f->config,f->length,a,32),matches=0;
 for(int i=0;i<n;i++)if(a[i].interface_number==f->iface && a[i].alternate==f->alt)matches++;
 return matches==1;
}
/* Trusted loader owns all tables. Single serialized cold start. */
int jr_start407(const j407_native_profile *profile,const struct jr_boot407 *boot,
                struct jr_front_client *client,const struct jr_front_config *front)
{
 if(!profile || !boot || !client || !front || !front->link ||
    !front->config || front->length<9 || !front->generation ||
    front->generation!=front->link->generation || !front->link->send ||
    !front->link->receive || front->link->fenced || front->link->sequence ||
    client->generation || client->failed || client->session.state || client->proxy.fenced)return -10;
 if(j407_ready())return -11;
 if(!profile->tick_hz || !profile->gate.admit || !profile->verify_scheduler ||
    !profile->verify_entropy)return -12;
 if(boot->version!=1 || boot->size!=sizeof *boot || !boot->runtime)return -15;
 const struct jr_runtime407 *b=boot->runtime;
 if(b->version!=1 || b->size!=sizeof *b || !complete(b->runtime,40) ||
    !complete(b->platform,60) || !complete(b->io,44))return -15;
 uintptr_t base=(uintptr_t)b->heap;
 if(!base || (base&15) || b->heap_size<4096 || b->heap_size>INT32_MAX ||
    b->heap_size>UINTPTR_MAX-base)return -16;
 if(!check_front(front))return -17;
 const struct jarmin_task_ops *t=boot->tasks;
 const struct jarmin_alloc *a=boot->allocator;
 if(!t || !t->current || !t->create || !t->wait || !t->destroy_finished ||
    !a || !a->alloc || !a->free)return -18;
 if(!j407_register_profile(profile) || !j407_ready())return -12;
 if(!j407_scope_install(t,a,j407_scope_reclaim_crypto) || !j407_scope_current())return -19;
 if(rhb_prepare_runtime(b))return -13;
 if(jr_front_open(client,front))return -14;
 return 0;
}

