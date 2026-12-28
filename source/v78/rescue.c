#include "upstream.h"
#define main prior78
#include "grow.c"
#undef main
static unsigned __stdcall reroute78(void *arg){
 (void)arg;Thread78 c={0};c.q=workspace();
 for(int k=1;k<=3;k++)c.nil[k]=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=ntasks)break;
  Job73 t=tasks[j];int i=t.k,p=parent78[i];Answer a=state[p]->edge[slot78[i]];
  int ai=t.a.move,steps=t.cap-t.ply;
  int timed=t.a.mate>0&&t.a.mate<=t.cap;
  Option v[N];int n=choices(&t.b,v,steps<=15?14:7);U seen[N]={0};
  for(int z=-2;z<n;z++){
   int m=z==-2?ai:z==-1?a.b:v[z].m;
   if(m>=N||seen[m]++||!free_at(&t.b,m))continue;
   int cap=smaller(t.cap,binding(p,a.w,m));
   if(cap<t.ply+3)continue;
   Board pos=t.b;put(&pos,0,m);
   if(five(&pos,0,m))continue;
   c.left=(m==ai&&timed)?90:(m==a.b?38:9);
   Branch78 *best=attempt78(&c,pos,t.ply+1,cap,(z<0||steps<=13)?3:2);
   if(best){solution[i]=best;chosen78[i]=m;InterlockedIncrement(&successful);break;}
  }
  if(InterlockedIncrement(&completed)%500==0)printf("tried %ld success %ld\n",completed,successful);
 }
 InterlockedExchangeAdd(&visited,c.tried);InterlockedExchangeAdd(&white78,c.scanned);InterlockedExchangeAdd(&calls78,c.calls78);
 for(int k=1;k<=3;k++)release(c.nil[k]);
 release(c.q);return 0;
}
int main(void){
 upstream78();
 FILE *f=openfile(V78 "_upstream_ai.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 for(int j=0;j<ntasks;j++){
  Job73 *t=tasks+j;
  int i,l,c,d;char m[6];CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5);
  CHECK(i==t->k&&l==t->ply&&c==t->cap);t->a.move=pt77(m);t->a.mate=d;
  CHECK(t->a.move<N&&free_at(&t->b,t->a.move));
 }
 done(f);vcf_limit=512;nextid=last78+1;DWORD t0=GetTickCount();
 pool(12,reroute78);
 f=openfile(V78 "_r5_changes.csv","wb");
 fputs("old_group,parent,white_stored,old_black,new_black,cap,removed_gaps,extra_groups,height\n",f);
 int count=0,filled=0,swapped=0;
 for(int j=0;j<ntasks;j++){
  int i=tasks[j].k;Branch78 *b=solution[i];if(!b)continue;
  int p=parent78[i],m=chosen78[i];Answer *a=state[p]->edge+slot78[i];
  CHECK(a->ref==i&&a->type==CHILD&&refs78[i]==1&&!sub78[i]&&b->s.limit<=a->limit);
  if(nextid+b->nodes>=MAXID)continue;
  filled+=gaps78[i];count++;swapped+=m!=a->b;
  fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d\n",i,p,coord[a->w],coord[a->b],coord[m],b->s.limit,gaps78[i],b->nodes-1,b->height);
  a->b=m;a->limit=b->s.limit;a->tr=0;state[i]=&b->s;b->nid=i;
  for(int k=0;k<b->s.used;k++)if(b->child[k])b->s.edge[k].ref=assign78(b->child[k]);
 }
 done(f);save77(V78 "_r5.proof");
 printf("closed %d parents, different moves %d, gaps removed %d, added %d, attacks %ld, boards %ld, white %ld, seconds %.3f\n",count,swapped,filled,nextid-last78-1,calls78,visited,white78,(GetTickCount()-t0)/1000.);
 return 0;
}
