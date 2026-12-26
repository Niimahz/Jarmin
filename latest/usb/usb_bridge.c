#include "usb_table_lifecycle.h"
#include <limits.h>
/* Adapter for recovered engine read/write callback semantics. The backend
 * must independently certify bounded reads; no guessed clock or timeout. */

int jarmin_usb_bridge_read(void *ctx,void *handle,void *buf,unsigned n,int timeout){
 struct jarmin_usb_bridge *b=ctx; size_t got=0;
 if(!b||!handle||handle!=b->handle||!b->session||b->session->state!=1||!b->bounded_read||!buf||!n||n>INT_MAX||timeout<0)return -1;
 if(b->bounded_read(b->session,buf,n,timeout,&got)||got>n)return -1;
 return (int)got;
}
int jarmin_usb_bridge_write(void *ctx,void *handle,const void *buf,unsigned n){
 struct jarmin_usb_bridge *b=ctx; size_t got=0;
 if(!b||!handle||handle!=b->handle||!b->session||b->session->state!=1||n>INT_MAX||(!buf&&n))return 0;
 const unsigned char *p=buf;
 while(n){if(jarmin_usb_transfer(b->session,0,(void*)p,n,&got)||!got)return 0; p+=got;n-=(unsigned)got;}
 return 1;
}

