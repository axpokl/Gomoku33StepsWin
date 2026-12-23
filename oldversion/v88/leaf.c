#include "timed.h"
static FILE *pf;
static int tree88(Trace *tr,int k){
 int n=0;for(;k;k=tr->v[k].next)n+=1+tree88(tr,tr->v[k].child);return n;
}
static volatile LONG ok88;
static unsigned __stdcall run88(void *arg){
 Search *q=workspace();
 for(;;){
  int k=COUNT83+1+InterlockedIncrement(&cur);if(k>count)break;
  Leaf *a=leaf+k;
  long long start=ticks();q->deadline=start+hz-hz/500;
  setup(q,&a->b);int d=0;
  if(q->len[5]){d=a->ply;a->kind=1;}
  for(int t=0;t<2&&!d;t++){
   q->vct=t;q->left=t?100000000:14000;q->cut=q->used=0;
   int depth=a->cap-a->ply,step=t&&depth>12?6:depth;
   for(;;){
    int u=white(q,step,NULL,1);
    if(u>=0){
     CHECK(u<=depth&&replay_win(&q->tr,&a->b,1,t,u));a->kind=2+t;d=u+a->ply;break;
    }
    if(q->cut||step==depth)break;step=smaller(step+6,depth);
   }
   a->work+=q->used;if(t&&q->cut)a->timeout=1;
  }
  int tree=d?1+tree88(&q->tr,q->tr.last):0;
  long long dt=ticks()-start;a->us=(dt*1000000+hz-1)/hz;
  if(dt>hz||a->timeout){a->timeout=1;d=a->kind=tree=0;}
  a->won=d;a->tree=tree;
  if(d){
   InterlockedIncrement(&ok88);
   if(a->kind>1){EnterCriticalSection(&lock83);CHECK(fwrite(&k,4,1,pf)==1);encode83(pf,&q->tr,q->tr.last);LeaveCriticalSection(&lock83);}
  }
  if(!(InterlockedIncrement(&finished)%100000))printf("done %ld missing %ld\n",finished,finished-ok88);
 }
 release(q);return 0;
}
static void dump88(void){
 FILE *f=openfile(D "leaves.csv","wb");fprintf(f,"id,parent,w,b,transform,ply,cap,uses,kind,total,proof_nodes,us,search_nodes,timeout\n");
 for(int k=COUNT83+1;k<=count;k++){Leaf *a=leaf+k;
 fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%lld,%d,%d\n",k,a->parent,a->w,a->m,a->t,a->ply,a->cap,a->occ,a->kind,a->won,a->tree,a->us,a->work,a->timeout);}
 done(f);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);read88();InitializeCriticalSection(&lock83);long long start=ticks();
 pf=openfile(D "leaves.proof","wb");pool(16,run88);int end=0;CHECK(fwrite(&end,4,1,pf)==1);done(pf);
 CHECK(finished==count-COUNT83);dump88();printf("ok=%ld missing=%ld elapsed=%.3f\n",ok88,finished-ok88,(ticks()-start)/(double)hz);return 0;
}