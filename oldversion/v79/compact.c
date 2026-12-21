#include "sync.h"
#define main grow78_main
#include "../v78/grow.c"
#undef main
static int proof79[MAXID],sizes79[MAXID],score79[MAXTASK],bestTotal[MAXTASK],equiv79[MAXTASK];
static void sizes(void){
 for(int d=31;d>=1;d-=2)for(int i=0;i<=initial79;i++)if(state[i]&&state[i]->depth==d){
  State77 *s=state[i];int all=1,cost=1,high=0;
  for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];
   if(a.type==GAP)all=0;
   else if(a.type==CHILD){
    if(!proof79[a.ref])all=0;
    if(refs78[a.ref]==1)cost+=sizes79[a.ref];
   }else cost++;
   if(a.limit>high)high=a.limit;
  }
  proof79[i]=all?high:0;sizes79[i]=cost;
 }
}
static int scoreNode(Branch78 *b,int *high){
 State77 *s=&b->s;int cost=1;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];
  if(a.type==CHILD){cost+=scoreNode(b->child[j],high);continue;}
  CHECK(a.type==DONE5||a.type==CERT);
  cost++;int d=a.type==DONE5?s->depth+2:s->pkt[a.ref].d;
  if(*high<d)*high=d;
 }
 return cost;
}
static void pick79(int i,int m,Branch78 *b){
 if(!b)return;
 int high=0,cost=scoreNode(b,&high);
 if((proof79[i]&&cost>=sizes79[i])||
   (!proof79[i]&&b->nodes>28&&cost>=sizes79[i])||
   (solution[i]&&(cost>score79[i]||(cost==score79[i]&&high>=bestTotal[i])))){
  discard78(b);return;
 }
 discard78(solution[i]);solution[i]=b;chosen78[i]=m;score79[i]=cost;bestTotal[i]=high;
}
static unsigned __stdcall smaller79(void *arg){
 (void)arg;Thread78 c={0};c.q=workspace();
 for(int k=1;k<=3;k++)c.nil[k]=workspace();
 for(;;){
  int pos=InterlockedIncrement(&cur);if(pos>=number78)break;
  int i=list78[pos],p=parent78[i];State77 *s=state[p];Answer a=s->edge[slot78[i]];
  int old=proof79[i],ply=s->depth+1;
  Board z=s->board;put(&z,1,a.w);
  int ai=NONE,ad=0,wd=0;
  if(!before[i]){
   Job73 t=tasks[aiup[i]];
   if(same(&z,&t.b)){ai=t.a.move;ad=t.a.mate;}
   wd=tasks[rep79[i]].a.mate;
  }
  Option opts[N];int count=choices(&z,opts,old?4:7);
  U seen[N]={0};
  for(int k=-2;k<count;k++){
   int m=k==-2?a.b:k==-1?ai:opts[k].m;
   if(m>=N||seen[m]++||!free_at(&z,m)||(m!=a.b&&refs78[i]>1))continue;
   Board trial=z;put(&trial,0,m);if(five(&trial,0,m))continue;
   if(refs78[i]>1)trial=state[i]->board;
   int marked=m==a.b&&wd?wd:m==ai?ad:0;
   int proposed=marked?marked:old?old:oldcap[i];
   int targets[]={33,proposed+2,proposed,ply+13};
   U used[34]={0};
   for(int r=0;r<(k<0&&!old?4:2);r++){
    int cap=targets[r];
    if(cap>33||cap<ply+3||used[cap]++)continue;
    c.left=1;pick79(i,m,attempt78(&c,trial,ply+1,cap,1));
    if(solution[i]&&solution[i]->nodes==1)break;
   }
   if(solution[i]&&solution[i]->nodes==1)break;
   if(k>=0&&(old||k>=2))continue;
   int limits[]={marked?marked:smaller(33,proposed+4),33};
   for(int r=0;r<2;r++){
    int cap=limits[r];if(cap>33||cap<ply+5||(r==1&&limits[0]==33))continue;
    if(old&&sizes79[i]<500)continue;
    c.left=old?7:(k<0?28:9);
    pick79(i,m,attempt78(&c,trial,ply+1,cap,2));
    if(!old&&k<0&&(!solution[i]||solution[i]->nodes>4)){
     c.left=marked?66:18;pick79(i,m,attempt78(&c,trial,ply+1,cap,3));
    }
   }
  }
  if(solution[i])InterlockedIncrement(&successful);
  if(InterlockedIncrement(&completed)%500==0)printf("groups=%ld candidates=%ld\n",completed,successful);
 }
 InterlockedExchangeAdd(&visited,c.tried);InterlockedExchangeAdd(&white78,c.scanned);
 for(int k=1;k<=3;k++){release(c.nil[k]);}release(c.q);return 0;
}
int main(void){
 input79();hints79();resume79(BASE79 "_direct.proof");sizes();nextid=initial79+1;
 for(int i=1;i<=initial79;i++)if(state[i]&&(!proof79[i]||(refs78[i]==1&&sub78[i]>=3)))list78[number78++]=i;
 DWORD t0=GetTickCount();vcf_limit=512;printf("optimization jobs %d\n",number78);
 pool(12,smaller79);
 FILE *f=openfile(BASE79 "_compact_choices.csv","wb");
 fputs("previous_id,new_id,old_proven_total,old_cap,new_total,old_exclusive_size,new_size,child_groups\n",f);
 for(int i=1;i<=initial79;i++)if(solution[i]){
  Branch78 *b=solution[i];CHECK(nextid+b->nodes<MAXID);
  int k=assign78(b);fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d\n",i,k,proof79[i],oldcap[i],bestTotal[i],sizes79[i],score79[i],b->nodes);
 }
 done(f);
 for(int i=0;i<=initial79;i++)if(state[i]){
  State77 *s=state[i];for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=CHILD||!solution[a->ref])continue;
   Answer olda=*a;int k=a->ref;
   if(refs78[k]==1){a->b=chosen78[k];a->tr=0;}
   a->ref=solution[k]->nid;a->limit=bestTotal[k];change79(i,olda,*a,solution[k]->nodes);
  }
 }
 publish79(BASE79 "_compact");printf("trial groups=%ld scanned white=%ld seconds %.2f\n",visited,white78,(GetTickCount()-t0)/1000.);
 return 0;
}
