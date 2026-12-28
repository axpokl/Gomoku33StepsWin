#include "book.h"
static int *rep,*next_rep;static U *orientation;
static int equivalent(State *s,State *r,int t){
 if(s->n!=r->n||s->total!=r->total||s->win!=r->win)return 0;
 Board d=turn(&s->board,t);if(!same(&d,&r->board))return 0;
 d=turn(&s->tags,t);if(!same(&d,&r->tags))return 0;
 for(int j=0;j<s->n;j++){
  Edge x=base.e[s->first+j],*y=at(&pack,r,rot[t][x.w]);
  if(!y||reply(r,*y)!=rot[t][x.b]||x.estimate!=y->estimate||rep[x.child]!=y->child)return 0;
  if(pack.s[y->child].n&&compose[y->t][t]!=orientation[x.child])return 0;
 }return 1;
}
static int groups,defaults;
static void compress(void){
 memset(heads,0,sizeof heads);
 rep=calloc(base.ns,sizeof(int));orientation=calloc(base.ns,1);next_rep=calloc(base.ns,sizeof(int));CHECK(rep&&orientation&&next_rep);
 for(int i=base.ns-1;i>=0;i--){
  State s=base.s[i];Hash h={0};
  for(int k=0;k<2;k++)for(int j=0;j<N;j++)if(has(&s.board,k,j))h=add(h,k,j);
  int a=(int)h.h[smallest(h)]&(BUCKETS-1);
  for(int p=heads[a];p;p=next_rep[p-1])for(int t=0;t<8;t++)
   if(equivalent(&s,pack.s+p-1,t)){rep[i]=p-1;orientation[i]=t;goto found;}
  Edge e[N];int counts[N]={0},best=1;
  for(int j=0;j<s.n;j++){
   Edge x=base.e[s.first+j];e[j]=(Edge){rep[x.child],x.w,x.b,orientation[x.child],x.estimate};
   if(++counts[x.b]>best){best=counts[x.b];s.def=x.b;}
  }
  if(s.def!=NONE){
   groups++;defaults+=best;
   for(int j=0;j<s.n;j++)if(e[j].b==s.def)e[j].b=NONE;
  }
  rep[i]=append(&pack,s,e);next_rep[rep[i]]=heads[a];heads[a]=rep[i]+1;
  found:;
 }
}
#include "replay.h"
int main(int argc,char **argv){
 init();
 if(argc==2&&!strcmp(argv[1],"check")){verify(0);return 0;}
 CHECK(argc==1);
 CHECK(read_graph(&base,BASE)==0);
 compress();write_graph(&pack,PACK,rep[0]);
 free(base.s);free(base.e);free(pack.s);free(pack.e);
 int p=verify(1);export_graph(&pack,PACK,p);
 FILE *f=openfile(PACK "_audit.txt","wb");
 fprintf(f,"base_states=%d\nbase_pairs=%d\nbase_frontier=%d\npacked_states=%d\npacked_pairs=%d\npacked_rules=%d\ndefault_groups=%d\ndefault_replies=%d\nall_legal_moves_roundtrip=PASS\n",reached,base.ne,tasks,pack.ns,pack.ne,rule_count,groups,defaults);
 done(f);return 0;
}
