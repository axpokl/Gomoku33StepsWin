#include "sync.h"
static int step80(Bytes *p,Trace *t){
 CHECK(p->at<p->n);int n=p->p[p->at++],head=0;
 for(int k=0;k<n;k++){
  CHECK(p->at+2<=p->n);int w=p->p[p->at++],b=p->p[p->at++];
  int tail=step80(p,t);
  int z=link_step(t,b,tail,0);head=link_step(t,w,z,head);
 }
 return head;
}
static volatile LONG tested80;
static unsigned __stdcall replay80(void *arg){
 (void)arg;int tested=0;
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>last78)break;
  State77 *s=state[i];if(!s||!s->nt||(!gaps78[i]&&!sub78[i]))continue;
  Trace t[N]={0};int list[N],n=0;
  for(int j=0;j<s->used;j++)if(s->edge[j].type==CERT){
   Answer a=s->edge[j];int k=0;
   for(;k<n;k++)if(s->edge[list[k]].ref==a.ref&&s->edge[list[k]].b==a.b)break;
   if(k<n)continue;
   while(k>0&&s->edge[list[k-1]].limit>a.limit){list[k]=list[k-1];k--;}
   list[k]=j;n++;
  }
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP&&a->type!=CHILD)continue;
   Board z=s->board;put(&z,1,a->w);
   for(int k=0;k<n;k++){
    Answer x=s->edge[list[k]];if(x.b==a->w)continue;
    Board q=z;put(&q,0,x.b);CHECK(!five(&q,0,x.b));
    Bytes p=s->pkt[x.ref];Trace *h=t+x.ref;
    if(!h->active){h->active=1;h->last=step80(&p,h);CHECK(p.at==p.n);}
    tested++;
    if(!replay_win(h,&q,1,p.mode,p.d-s->depth-2))continue;
    Answer prev=*a;x.w=a->w;*a=x;change79(i,prev,*a,0);break;
   }
  }
  for(int j=0;j<s->nt;j++)free(t[j].v);
 }
 InterlockedExchangeAdd(&tested80,tested);return 0;
}
int main(void){
 input79();resume79(BASE79 "_final.proof");
 pool(10,replay80);printf("reused=%ld tested=%ld\n",count79,tested80);
 if(count79)publish79(BASE79 "_reuse");
 return 0;
}
