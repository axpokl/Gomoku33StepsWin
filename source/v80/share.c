#include "sync.h"
/* Look up the same black-to-play board after changing the order of white
   placements. Also find proven positions one black stone ahead, even if
   the engine preferred a different stone. Always compare both bitboards. */
typedef struct {Board b; int id,next;U map,extra;} Record80;
static int head80[1<<20],n80,sol80[MAXID],cost80[MAXID];
static Record80 *idx;
static void drop80(Board *b,int c,int m){CHECK(has(b,c,m));b->a[c][m>>6]^=(Q)1<<(m&63);}
static int key80(Board z,int *orient,Board *b){
 *orient=0;*b=z;
 for(int t=1;t<8;t++){Board v=turn(&z,t);if(memcmp(&v,b,sizeof v)<0){*orient=t;*b=v;}}
 Q h=5;for(int k=0;k<2;k++)for(int i=0;i<4;i++){h^=b->a[k][i];h*=1099511628211ULL;h^=h>>29;}
 return h&((1<<20)-1);
}
static void add80(int i,int extra){
 Board z=state[i]->board;if(extra<N)drop80(&z,0,extra);
 Record80 *r=&idx[++n80];CHECK(n80<MAXID*17);
 int t,s=key80(z,&t,&r->b);r->id=i;r->map=t;r->extra=extra;r->next=head80[s];head80[s]=n80;
}
static int best80(int a,int b){
 if(!b||!sol80[b])return 1;
 if(cost80[a]!=cost80[b])return cost80[a]<cost80[b];
 if(refs78[a]!=refs78[b])return refs78[a]>refs78[b];
 if(sol80[a]!=sol80[b])return sol80[a]<sol80[b];
 return a<b;
}
static void reuse80(State77 *s,Answer *a){
 Board z=s->board;put(&z,1,a->w);
 for(int w=0;w<N;w++)if(w!=a->w&&has(&z,1,w)){
  Board y=z,b;drop80(&y,1,w);int t,key=key80(y,&t,&b);
  for(int k=head80[key];k;k=idx[k].next){
   Record80 *r=&idx[k];if(r->extra!=NONE||!same(&b,&r->b))continue;
   int tr=compose[inv[r->map]][t],u=rot[tr][w];
   State77 *v=state[r->id];int j=0;while(j<v->used&&v->edge[j].w!=u)j++;
   CHECK(j<v->used);Answer h=v->edge[j];
   if(h.type!=DONE5&&h.type!=CERT)continue;
   int m=rot[inv[tr]][h.b];CHECK(free_at(&z,m));
   a->type=h.type;a->b=m;a->tr=0;a->ref=0;a->limit=h.limit;
   if(h.type==CERT){
    CHECK(s->nt<N);Bytes *p=&s->pkt[s->nt],src=v->pkt[h.ref];
    p->d=src.d;p->mode=src.mode;src.at=0;transform77(p,&src,inv[tr]);CHECK(src.at==src.n);
    a->ref=s->nt++;
   }
   return;
  }
 }
 Board b;int t,key=key80(z,&t,&b);int pick=a->type==CHILD?a->ref:0;
 for(int k=head80[key];k;k=idx[k].next){
  Record80 *r=&idx[k];if(r->extra==NONE||!same(&b,&r->b)||!best80(r->id,pick))continue;
  int tr=compose[inv[r->map]][t],m=rot[inv[tr]][r->extra];
  Board v=z;put(&v,0,m);CHECK(!five(&v,0,m));v=turn(&v,tr);CHECK(same(&v,&state[r->id]->board));
  pick=r->id;a->b=m;a->tr=tr;a->type=CHILD;a->ref=pick;a->limit=sol80[pick];
 }
}
int main(int argc,char **argv){
 CHECK(argc==2);int complete=!strcmp(argv[1],"proof");int best=!strcmp(argv[1],"best");int last=!strcmp(argv[1],"final");int fin=!strcmp(argv[1],"merged");CHECK(complete||best||last||fin||!strcmp(argv[1],"compact"));
 input79();resume79(complete?BASE79 "_close.proof":best?BASE79 "_cross.proof":last?BASE79 "_guided.proof":fin?BASE79 ".proof":BASE79 "_direct.proof");
 idx=calloc(MAXID*17,sizeof *idx);CHECK(idx);
 for(int i=0;i<=last78;i++)if(state[i])add80(i,NONE);
 int swap=0,shrunk=0,filled=0;
 for(int d=31;d>=1;d-=2)for(int i=0;i<=last78;i++)if(state[i]&&state[i]->depth==d){
  State77 *s=state[i];int worst=0,all=1;long long cost=1;
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j,prev=*a;
   if(a->type==GAP||a->type==CHILD){
    reuse80(s,a);
    if(a->type!=prev.type||a->ref!=prev.ref){
     if(prev.type==GAP)filled++;else if(a->type==CHILD)swap++;else shrunk++;
     change79(i,prev,*a,0);
    }
   }
   int n=0;
   if(a->type==CHILD){n=sol80[a->ref];cost+=cost80[a->ref];}
   else{cost++;if(a->type==CERT)n=s->pkt[a->ref].d;else if(a->type==DONE5)n=d+2;}
   if(!n){all=0;}if(worst<n)worst=n;
  }
  cost80[i]=cost>100000000?100000000:(int)cost;
  if(all){sol80[i]=worst;for(int m=0;m<N;m++)if(has(&s->board,0,m))add80(i,m);}
 }
 printf("changed=%d to_leaf=%d gaps=%d\n",swap,shrunk,filled);
 publish79(complete?BASE79 "_proof":best?BASE79 "_best":last?BASE79 "_final":fin?BASE79 "_merged":BASE79 "_compact");return 0;
}
