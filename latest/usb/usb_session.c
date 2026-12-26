#include "usb_session.h"
int jarmin_usb_open(struct jarmin_usb_session*s,const struct jarmin_usb_ops*o,void*c,const uint8_t*d,size_t n,uint8_t iface,uint8_t alt){
 struct jarmin_usb_candidate a[32]; int k,found=-1;
 if(!s||s->state||!o||!o->claim||!o->release||!o->bulk)return -1;
 k=jarmin_usb_candidates(d,n,a,32); if(k<0)return k;
 for(int i=0;i<k;i++)if(a[i].interface_number==iface&&a[i].alternate==alt){if(found>=0)return -1;found=i;}
 if(found<0)return -1;
 s->state=2; s->ops=o;s->ctx=c;s->ep=a[found];
 if(o->claim(c,iface,alt)){s->state=0;s->ops=0;return -3;}
 s->state=1;return 0;
}
int jarmin_usb_transfer(struct jarmin_usb_session*s,int in,void*p,size_t n,size_t*done){
 if(!done)return -1;
 *done=0;
 if(!s||s->state!=1||!p||!n||(in!=0&&in!=1))return -1;
 size_t got=0;s->state=2;int rc=s->ops->bulk(s->ctx,in?s->ep.bulk_in:s->ep.bulk_out,p,n,&got);s->state=1;
 if(got>n){s->state=3;return -4;}*done=got;return rc;
}
int jarmin_usb_close(struct jarmin_usb_session*s){
 if(!s|| (s->state!=1&&s->state!=3))return -1;
 s->state=2;if(s->ops->release(s->ctx,s->ep.interface_number)){s->state=3;return -3;}
 s->state=0;s->ops=0;s->ctx=0;return 0;
}

