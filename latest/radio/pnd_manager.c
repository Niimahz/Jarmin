#include "pnd_session.h"
/* Read-only profile for the two CPU0 images under test. The caller must
 * hold the controller reservation throughout. Never infer a lock from idle. */
static int match(const struct jr_irq_owner *o,uint32_t addr,unsigned width,uint32_t expected){
 uint32_t v=~expected;
 return o->read(o->context,addr,width,&v)==0&&v==expected;
}
int jr_pnd_manager(const struct jr_irq_owner *o,unsigned packet,int configured){
 static const uint32_t base[]={0x1c096c40,0x1c096ec4,0x1c097148};
 static const uint8_t pipes[2][3]={{1,2,7},{4,3,6}};
 if(!o||!o->read||!o->epoch||!o->generation||o->exclusive!=1||o->hub_mask||
    o->device!=1||o->pipe!=7||(packet!=4&&packet!=8)||(configured!=0&&configured!=1))return -1;
 for(unsigned dev=1;dev<=10;dev++){
  if(!match(o,0x3809954c+2*dev,2,dev==2?255u:0u))return -1;
  for(unsigned i=0;i<3;i++){
   uint32_t row=base[i]+52*dev;
   unsigned open=dev==2||(dev==1&&configured);
   if(!match(o,row,2,open))return -1;
   if(open&&(!match(o,row+12,2,pipes[dev-1][i])||
      !match(o,row+14,2,i!=2?512u:(dev==2?64u:packet))))return -1;
  }
 }
 /* Completed requests retain their pointer. Check state, require external drain. */
 for(unsigned p=1;p<=9;p++){
  if(!match(o,0x38099bdc+2*p,2,0))return -1;
 }
 return 0;
}

