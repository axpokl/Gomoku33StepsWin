#include "upstream.h"
#include "compact.h"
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
  if(!t.a.mate||t.a.mate>t.cap)continue;
  
  U seen[N]={0};
  for(int z=-2;z<-1;z++){
   int m=ai;
   if(m>=N||seen[m]++||!free_at(&t.b,m))continue;
   int cap=smaller(t.a.mate,binding(p,a.w,m));
   if(cap<t.ply+3)continue;
   Board pos=t.b;put(&pos,0,m);
   if(five(&pos,0,m))continue;
   int distance=cap-t.ply;
   c.left=distance<=11?2400:260;
   Branch78 *best=attempt78(&c,pos,t.ply+1,cap,2);
   if(!best&&distance>=11){c.left=distance<=13?600:200;best=attempt78(&c,pos,t.ply+1,cap,3);}
   if(best){solution[i]=best;chosen78[i]=m;InterlockedIncrement(&successful);break;}
  }
  if(InterlockedIncrement(&completed)%500==0)printf("tried %ld success %ld\n",completed,successful);
 }
 InterlockedExchangeAdd(&visited,c.tried);InterlockedExchangeAdd(&white78,c.scanned);InterlockedExchangeAdd(&calls78,c.calls78);
 for(int k=1;k<=3;k++)release(c.nil[k]);
 release(c.q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V78 "_r6.proof");Board b0={0};put(&b0,0,112);layout78(0,b0);
 FILE *f=openfile(V78 "_upstream_ai.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  int i,l,c,d;char m[6];CHECK(sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5&&i>=orig75&&i<first75);
  if(!state[i]||!gaps78[i]||refs78[i]!=1||sub78[i]||!d||d>state[i]->limit)continue;
  State77 *s=state[parent78[i]];Answer a=s->edge[slot78[i]];Board z=s->board;put(&z,1,a.w);
  CHECK(l==s->depth+1&&pt77(m)<N&&free_at(&z,pt77(m)));
  Job73 *t=tasks+ntasks++;*t=(Job73){z,i,0,0,l,state[i]->limit,{0}};t->a.move=pt77(m);t->a.mate=d;
 }
 printf("tight trials %d\n",ntasks);
 done(f);vcf_limit=512;nextid=last78+1;DWORD t0=GetTickCount();
 pool(12,reroute78);
 f=openfile(V78 "_r7_changes.csv","wb");
 fputs("old_group,parent,white_stored,old_black,new_black,cap,removed_gaps,extra_groups,height\n",f);
 int count=0,filled=0,swapped=0;
 for(int j=0;j<ntasks;j++){
  int i=tasks[j].k;Branch78 *b=solution[i];if(!b)continue;
  int p=parent78[i],m=chosen78[i];Answer *a=state[p]->edge+slot78[i];
  CHECK(a->ref==i&&a->type==CHILD&&refs78[i]==1&&!sub78[i]&&b->s.limit<=a->limit);
  CHECK(nextid+b->nodes<MAXID);
  filled+=gaps78[i];count++;swapped+=m!=a->b;
  fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d\n",i,p,coord[a->w],coord[a->b],coord[m],b->s.limit,gaps78[i],b->nodes-1,b->height);
  a->b=m;a->limit=b->s.limit;a->tr=0;state[i]=&b->s;b->nid=i;
  for(int k=0;k<b->s.used;k++)if(b->child[k])b->s.edge[k].ref=assign78(b->child[k]);
 }
 done(f);CHECK(count==successful);compact78(V78 "_r7.proof");
 printf("closed %d parents, different moves %d, gaps removed %d, added %d, attacks %ld, boards %ld, white %ld, seconds %.3f\n",count,swapped,filled,nextid-last78-1,calls78,visited,white78,(GetTickCount()-t0)/1000.);
 return 0;
}
