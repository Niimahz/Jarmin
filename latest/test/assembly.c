#include "../radio/assembly.h"
#include "radio_io_wire.h"
#include "garmin_tx.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 uint8_t p[3][255]={{0}},out[255];size_t used;
 for(unsigned i=0;i<3;i++){
  jr_put(p[i],7);jr_put(p[i]+4,1);p[i][9]=i;p[i][10]=2;p[i][11]=20;
 }
 for(unsigned i=0;i<9;i++){
  struct jr_link l={.generation=7};
  struct jr_assembly a={0};
  assert(!jr_collect(&a,&l,p[0],255));
  assert(jr_take(&a,out,sizeof out,&used)<0&&!used);
  if(i==0)jr_expire_partial(&a,&l);
  else if(i==1)assert(jr_collect(&a,&l,p[2],58)<0);
  else if(i==2)assert(jr_collect(&a,&l,p[0],255)<0);
  else if(i==3){
   assert(!jr_collect(&a,&l,p[1],255));
   jr_expire_partial(&a,&l);
  }else{
   uint8_t bad[255];memcpy(bad,p[1],255);
   unsigned indices[]={3,7,8,11};
   if(i<8)bad[indices[i-4]]^=1;
   assert(jr_collect(&a,&l,bad,i==8?254:255)<0);
  }
  assert(l.fenced&&jr_collect(&a,&l,p[1],255)<0);
 }
 struct jr_garmin_link q={.inbox={.command=66,.generation=7},.count=1};
 q.replies[0].command=66;q.replies[0].generation=8;
 assert(jr_garmin_next(&q,out,255,&used)<0&&!used&&q.busy);
 puts("PASS 9 partial/malformed request cases and stale Garmin reply");
}

