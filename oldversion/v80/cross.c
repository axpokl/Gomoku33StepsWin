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
/* Search same black shape. Different white stones are allowed only
   during candidate generation. Independently replay every actual board. */
typedef struct {int id,next;U ref,move;} Cand;
static Cand *list80;
static int bankHeads80[262144],orient[MAXID],slot80[MAXID],num80;
static Board black80[MAXID];
static void compile80(void){
 list80=calloc(1000000,sizeof(Cand));CHECK(list80);
 for(int i=0;i<=last78;i++)if(state[i]){
  State77 *s=state[i];Board b=s->board;memset(b.a[1],0,sizeof b.a[1]);black80[i]=b;
  for(int t=1;t<8;t++){Board y=turn(&b,t);if(memcmp(&y,&black80[i],sizeof b)<0){black80[i]=y;orient[i]=t;}}
  Q h=13;for(int k=0;k<4;k++){h^=black80[i].a[0][k];h*=1099511628211ULL;h^=h>>29;}
  int slot=slot80[i]=h&262143,prev=bankHeads80[slot];
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];if(a.type!=CERT)continue;
   int q=bankHeads80[slot];while(q!=prev&&(list80[q].move!=a.b||list80[q].ref!=a.ref))q=list80[q].next;
   if(q!=prev)continue;
   CHECK(++num80<1000000);list80[num80]=(Cand){i,bankHeads80[slot],a.ref,a.b};bankHeads80[slot]=num80;
  }
 }
}
typedef struct {int m,freq,ref;Bytes p;Trace tr;} Try80;
static unsigned __stdcall cross80(void *arg){
 (void)arg;int tries=0;
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>last78)break;
  State77 *s=state[i];if(!s||(!gaps78[i]&&!sub78[i]))continue;
  Try80 pool80[192]={0};int n=0,order[192];
  for(int k=bankHeads80[slot80[i]];k&&n<192;k=list80[k].next){
   Cand r=list80[k];if(r.id==i||!same(&black80[r.id],&black80[i]))continue;
   int t=compose[inv[orient[i]]][orient[r.id]],m=rot[t][r.move];
   if(!free_at(&s->board,m))continue;
   Bytes p=state[r.id]->pkt[r.ref],b={0};b.d=p.d;b.mode=p.mode;p.at=0;
   transform77(&b,&p,t);CHECK(p.at==p.n);
   int j=0;for(;j<n;j++){Try80 *q=pool80+j;if(q->m==m&&q->p.d==b.d&&q->p.n==b.n&&q->p.mode==b.mode&&!memcmp(b.p,q->p.p,b.n))break;}
   if(j<n){free(b.p);pool80[j].freq++;continue;}
   pool80[n].m=m;pool80[n].ref=-1;pool80[n].p=b;pool80[n].freq=1;n++;
  }
  for(int j=0;j<n;j++){
   int k=j;while(k>0){
    Try80 *v=pool80+order[k-1];
    if(v->freq>pool80[j].freq||(v->freq==pool80[j].freq&&v->p.d<=pool80[j].p.d))break;
    order[k]=order[k-1];k--;
   }
   order[k]=j;
  }
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=CHILD&&a->type!=GAP)continue;
   Board z=s->board;put(&z,1,a->w);
   for(int k=0;k<n&&k<28;k++){
    Try80 *c=pool80+order[k];if(a->w==c->m)continue;
    Board b=z;put(&b,0,c->m);CHECK(!five(&b,0,c->m));
    if(!c->tr.active){Bytes p=c->p;c->tr.active=1;c->tr.last=step80(&p,&c->tr);CHECK(p.at==p.n);}
    tries++;
    if(!replay_win(&c->tr,&b,1,c->p.mode,c->p.d-s->depth-2))continue;
    if(c->ref<0){CHECK(s->nt<N);c->ref=s->nt;s->pkt[s->nt++]=c->p;}
    Answer prev=*a;*a=(Answer){prev.w,c->m,c->p.d,CERT,0,c->ref};
    change79(i,prev,*a,0);break;
   }
  }
  for(int k=0;k<n;k++){free(pool80[k].tr.v);if(pool80[k].ref<0)free(pool80[k].p.p);}
 }
 InterlockedExchangeAdd(&tested80,tries);return 0;
}
int main(void){
 input79();resume79(BASE79 "_reuse.proof");compile80();printf("bank=%d\n",num80);
 pool(12,cross80);printf("adapted=%ld tested=%ld\n",count79,tested80);
 publish79(BASE79 "_cross");return 0;
}
