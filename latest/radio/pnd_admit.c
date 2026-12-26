#include "pnd_admit.h"
int jr_admit(struct jr_window *w,const struct jr_post *p){
 if(p->queue!=4100||p->op!=7||!w->active||!p->pipe)return 0;
 /* Only the platform can certify independent buffers and routing.
  * Never exempt pipe 8: its hub template shares buffer 5 with 7. */
 if(w->active==1&&p->isolated==1&&p->device>=3&&p->device<=10&&
    (p->pipe==5||p->pipe==9))return 0;
 if(w->active!=1||!w->ticket||w->ticket!=p->ticket||
    !w->worker||w->worker!=p->worker||!w->epoch||w->epoch!=p->epoch||
    !w->address||w->address!=p->address||w->device!=p->device||
    w->pipe!=p->pipe)return -1;
 w->ticket=0;
 return 1;
}

