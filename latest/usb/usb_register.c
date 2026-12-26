#include "usb_table_lifecycle.h"
#include "bridge.h"
#include <stdint.h>
/* Single binding, installed before engine publication. Caller must serialize
 * all operations and ensure original open/close own the same session lifetime. */

extern int jarmin_usb_bridge_read(void*,void*,void*,unsigned,int);
extern int jarmin_usb_bridge_write(void*,void*,const void*,unsigned);
static struct jarmin_usb_bridge *binding;
static void *owner;
int jarmin_usb_bind(void *ctx,struct jarmin_usb_bridge *b){
 if(binding||!b||!b->session||b->session->state!=1||!b->handle||!b->bounded_read)return -1;
 owner=ctx;binding=b;return 0;
}
int jarmin_usb_bound_read(void *ctx,void *h,void *p,unsigned n,int t){return binding&&ctx==owner?jarmin_usb_bridge_read(binding,h,p,n,t):-1;}
int jarmin_usb_bound_write(void *ctx,void *h,const void *p,unsigned n){return binding&&ctx==owner?jarmin_usb_bridge_write(binding,h,p,n):0;}
/* Only after engine stopped and all callbacks drained. */
int jarmin_usb_unbind(void *ctx){if(!binding||ctx!=owner)return -1;binding=0;owner=0;return 0;}
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct rhb_bridge_v1) == 172, "receiver v1 ABI");
_Static_assert(sizeof(struct rhb_bridge_v2) == 196, "receiver v2 ABI");
_Static_assert(offsetof(struct rhb_bridge_v1, usb_read) == 96, "USB read slot");
_Static_assert(offsetof(struct rhb_bridge_v1, usb_write) == 100, "USB write slot");
/* Caller-owned unpublished table, exact recovered ARM ABI. Preserve context
 * and every non-USB slot. Original open/close remain caller responsibility. */
int jarmin_usb_register(void *table,size_t bytes,struct jarmin_usb_bridge *b){
 if(!table||((uintptr_t)table&3)|| (bytes!=172&&bytes!=196))return -1;
 uint32_t *w=table;
 if(w[1]!=bytes||!((w[0]==1&&bytes==172)||(w[0]==2&&bytes==196)))return -1;
 if(!rhb_bridge_valid(table))return -2;
 if(jarmin_usb_bind((void*)(uintptr_t)w[2],b))return -3;
 w[0x60/4]=(uintptr_t)&jarmin_usb_bound_read;
 w[0x64/4]=(uintptr_t)&jarmin_usb_bound_write;
 return 0;
}
#endif

