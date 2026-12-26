#include "assembly.h"
#include "radio_io_wire.h"
int jr_collect(struct jr_assembly *a,struct jr_link *l,const uint8_t *p,size_t n){
    if(!l||l->fenced)return -1;
    if(!a||!p||n<13||n>255||a->count>=3||a->next||!l->generation||
       jr_get(p)!=l->generation||l->sequence==UINT32_MAX||
       jr_get(p+4)!=l->sequence+1||p[8]||p[9]!=a->count)goto bad;
    unsigned total=256u*p[10]+p[11],off=243*a->count;
    if(total<JR_HEADER||total>JR_HEADER+JR_CHUNK||total<=off||
       (a->count&&total!=a->total)||n!=12+(total-off>243?243:total-off))goto bad;
    a->total=total;
    for(size_t j=0;j<n;j++)a->frames[a->count][j]=p[j];
    a->size[a->count++]=(unsigned)n;
    return off+n-12==total;
bad:
    l->fenced=1;
    return -1;
}
int jr_take(struct jr_assembly *a,uint8_t *p,size_t cap,size_t *used){
    if(!used)return -1;
    *used=0;
    if(!a||!p||a->count>3||a->next>=a->count||a->count*243<a->total)return -1;
    unsigned n=a->size[a->next];
    if(n>cap||n>255)return -1;
    for(unsigned j=0;j<n;j++)p[j]=a->frames[a->next][j];
    *used=n;
    if(++a->next==a->count)a->count=a->next=a->total=0;
    return 0;
}
/* Called on the serialized worker by its deadline or detach handler. */
void jr_expire_partial(struct jr_assembly *a,struct jr_link *l){
    if(a&&l&&a->count){
        l->fenced=1;
        a->count=a->next=a->total=0;
    }
}

