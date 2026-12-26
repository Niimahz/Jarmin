#include "usb_table_lifecycle.h"
#include "bridge.h"
int jarmin_usb_table_start(struct jarmin_usb_table_lifecycle *l,uint32_t *table,size_t bytes,const struct jarmin_usb_ops *ops,void *ctx,const uint8_t *d,size_t n,uint8_t iface,uint8_t alt,void *handle,int (*rd)(struct jarmin_usb_session*,void*,size_t,int,size_t*)){
 if(!l||l->bound||l->session.state||!table||((uintptr_t)table&3)||!handle||!rd||(bytes!=172&&bytes!=196))return -1;
 if(table[1]!=bytes||!((table[0]==1&&bytes==172)||(table[0]==2&&bytes==196)))return -1;
 if(!rhb_bridge_valid((const struct rhb_bridge_v1 *)table))return -1;
 int rc=jarmin_usb_open(&l->session,ops,ctx,d,n,iface,alt);if(rc)return rc;
 l->bridge.session=&l->session;l->bridge.handle=handle;l->bridge.bounded_read=rd;
 l->saved_read=table[24];l->saved_write=table[25];
 if(jarmin_usb_register(table,bytes,&l->bridge))return jarmin_usb_close(&l->session)?-5:-4;
 l->table=table;l->bound=1;return 0;
}
int jarmin_usb_table_stop(struct jarmin_usb_table_lifecycle *l){
 if(!l)return -1;
 if(l->bound){if(jarmin_usb_unbind((void*)(uintptr_t)l->table[2]))return -2;
 l->table[24]=l->saved_read;l->table[25]=l->saved_write;l->table=0;l->bound=0;}
 return l->session.state?jarmin_usb_close(&l->session):0;
}

