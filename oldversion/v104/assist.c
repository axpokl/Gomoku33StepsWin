#define LIBCOVER
#include "cover.c"
typedef struct {int t,m,w,depth,weight,count;} Hole4;
static Hole4 holes4[40000];static int nh4;
static int by4(const void *a,const void *b){const Hole4 *x=a,*y=b;return x->t==y->t?x->w-y->w:x->t-y->t;}
static void holesload4(void){
 for(int k=0;k<20;k++){
  char name[128],line[512];sprintf(name,D4 "gap_%02d.csv",k);FILE *f=openfile(name,"rb");
  while(fgets(line,sizeof line,f)){Hole4 *a=holes4+nh4++;CHECK(nh4<40000&&sscanf(line,"%d,%d,%d,%d,%d,%d",&a->t,&a->m,&a->w,&a->depth,&a->weight,&a->count)==6);}
  done(f);
 }qsort(holes4,nh4,sizeof(Hole4),by4);
}
static volatile LONG cheap4;
static unsigned __stdcall assist4(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[128];Engine *e=activeEngines+tid;
 sprintf(name,D4 "assist_%02d.csv",tid);FILE *f=openfile(name,"wb");sprintf(name,D4 "assist_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 sprintf(name,D4 "engine_%02d.csv",tid);FILE *log=openfile(name,"wb");
 launch(e);CHECK(SetProcessAffinityMask(e->process,masks[tid]));fprintf(e->in,"INFO max_memory 6291456\nINFO time_left 50000000\n");
 for(;;){
  int k=InterlockedIncrement(&cursor);if(k>=nh4)break;
  Hole4 h=holes4[k];Trial a=jobs4[h.t];Board b=a.b;put(&b,0,h.m);put(&b,1,h.w);Answer ans={NONE};
  CHECK(!five(&b,1,h.w));
  Option list[N];int n=choices(&b,list,N);int force=n==1&&list[0].score>=900000;
  U seen[N]={0};
  for(int ix=0;ix<n+(force?0:N);ix++){
   int m=ix<n?list[ix].m:ix-n;if(seen[m]++||!free_at(&b,m))continue;
   if(fast4(q,b,a.ply+2,m,15000,33,&ans))break;
  }
  int lastm=NONE;
  if(!ans.total){
   const int budgets[]={1000,13000,125000,650000};int turns=h.weight>=100?4:h.weight>=10?3:2;
   for(int j=0;j<turns&&!ans.total;j++){
    int m=NONE;fprintf(e->in,"INFO max_node %d\n",budgets[j]);CHECK(!fflush(e->in));
    ask84(e,k,b,a.ply+1,NONE,33,budgets[j],&m,log);lastm=m;
    CHECK(m<N&&free_at(&b,m));if(try4(q,b,a.ply+2,m,(j+1)&7,33,&ans))break;
    int d=ask84(e,k,b,a.ply+1,m,33,budgets[j],NULL,log);
    if(d)ans=(Answer){m,d,4,0,0,0,0};
   }
  }
  if(ans.total){InterlockedIncrement(&solved);if(ans.kind!=4){Board z=b;put(&z,0,ans.move);cert(pf,h.t,h.w,ans,&q->tr,z,a.ply+2);InterlockedIncrement(&cheap4);}}
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",k,h.t,h.w,ans.move,ans.total,ans.kind,ans.us,ans.tree,lastm);
  CHECK(!fflush(f)&&!fflush(pf)&&!fflush(log));InterlockedIncrement(&completed);
 }
 done(f);done(pf);done(log);release(q);fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);return 0;
}
#ifndef LIBASSIST
int main(void){
 prime4();holesload4();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 long long st=ticks();workers96(assist4);CloseHandle(group);printf("tasks=%ld solved=%ld local=%ld queries=%ld wall=%.3f\n",completed,solved,cheap4,queries90,(ticks()-st)/(double)hz);return 0;
}
#endif
