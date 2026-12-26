#include "usb_table_lifecycle.h"
/* LAB entry, not boot entry. Caller certifies exclusive table ownership,
 * matching original open/close handle and synchronous backend. Drain must
 * certify no outstanding engine callbacks before table restoration. */
extern int rhb_bridge_run_managed(const void *,const void *);
extern int rhb_bridge_valid(const void *);
struct jarmin_managed_result { int start, engine, drain, stop; unsigned ran; };
int jarmin_usb_managed_run(struct jarmin_usb_table_lifecycle *l,uint32_t *table,size_t bytes,const void *hooks,const struct jarmin_usb_ops *ops,void *ctx,const uint8_t *d,size_t n,uint8_t iface,uint8_t alt,void *handle,int (*rd)(struct jarmin_usb_session*,void*,size_t,int,size_t*),int (*drain)(void*),struct jarmin_managed_result *r){
 if(!r)return -1;
 *r=(struct jarmin_managed_result){0};
 if(!l||!table||((uintptr_t)table&3)||bytes!=196||table[0]!=2||table[1]!=196||!hooks||!drain||!rhb_bridge_valid(table))return -1;
 r->start=jarmin_usb_table_start(l,table,bytes,ops,ctx,d,n,iface,alt,handle,rd);
 if(r->start)return -2;
 r->ran=1;r->engine=rhb_bridge_run_managed(table,hooks);
 r->drain=drain(ctx);if(r->drain)return -3;
 r->stop=jarmin_usb_table_stop(l);if(r->stop)return -4;
 return r->engine? -5:0;
}

