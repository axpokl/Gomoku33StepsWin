#define R5
#include "more.c"
static U *skip5;
static char tag5[32];
static int plenty5,workers5,round5,chunk5=6;
static int cmp5(const void *a,const void *b){return ((Need*)a)->j-((Need*)b)->j;}
static void ignore5(const char *tg,int w){
 for(int i=0;i<w;i++){
  char name[128];logname5(name,tg,i,"dat");FILE *f=openfile(name,"rb");Hit a;
  while(fread(&a,sizeof a,1,f)==1){CHECK(a.id>=0&&a.id<JOBS&&a.d&&!skip5[a.id]);skip5[a.id]=1;}
  CHECK(feof(f));done(f);
 }
}
static int query5(Engine *e,int *last,int budget,int j,int frame,Board b,int ply,int m,int cap,int *out,FILE *log){
 if(*last!=budget){fprintf(e->in,"INFO max_node %d\n",budget);*last=budget;CHECK(!fflush(e->in));}
 return ask84(e,j*8+frame,b,ply,m,cap,budget,out,log);
}
static unsigned __stdcall ai5(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 logname5(fn,tag5,k,"dat");FILE *f=openfile(fn,"wb");logname5(fn,tag5,k,"proof");FILE *pf=openfile(fn,"wb");
 logname5(fn,tag5,k,"csv");FILE *log=openfile(fn,"wb");logname5(fn,tag5,k,"miss");FILE *miss=openfile(fn,"wb");
 Engine *e=activeEngines+k;launch(e);CHECK(SetProcessAffinityMask(e->process,worker_mask(k)));
 fprintf(e->in,"INFO max_memory %d\nINFO time_left 50000000\n",round5==1?2097152:16777216);CHECK(!fflush(e->in));
 int lastb=0,oldid=-1,previous=NONE;
 const int budgets[]={900,5300,28000,145000,700000,3200000,12000000,44000000};
 for(;;){
  int start=InterlockedExchangeAdd(&cursor,chunk5);if(start>=nneed)break;
  for(int ix=start;ix<start+chunk5&&ix<nneed;ix++){
   int j=need5[ix].j,id=j/N,w=j%N;Target *t=targets+id;Board b=t->board;put(&b,1,w);
   CHECK(route[j].rep==j&&!five(&b,1,w));int prior=route[j].old;
   Hit hit={0};int ply=t->ply+1,cap=t->cap;
   if(round5>=3&&prior<N){
    for(int m=0;m<N;m++)if(free_at(&b,m)){
     Answer a=goal5(q,b,ply,cap,m,1);if(!a.total)continue;
     Board c=b;put(&c,0,m);cert(pf,id,w,a,&q->tr,c,ply+1);hit=(Hit){j,a.us,a.work,a.tree,m,a.total,a.kind,0};break;
    }
    prior=NONE;
   }
   if(oldid!=id){oldid=id;previous=NONE;}
   for(int r=round5==1?0:round5==2?3:round5==3?4:6;r<plenty5&&!hit.d;r++){
    int budget=budgets[r];
    for(int turn5=0;turn5<(round5==1?1:round5==2?2:6)&&!hit.d;turn5++){
     int frame=round5==1?0:(r+turn5+id)%8;Board z=turn(&b,frame);
     int m=prior;
     if(m==NONE&&r==0&&previous<N&&free_at(&b,previous))m=previous;
     if(m<N){
      CHECK(free_at(&b,m));int d=query5(e,&lastb,budget,j,frame,z,ply,rot[frame][m],cap,NULL,log);
      if(d){hit=(Hit){j,0,0,0,m,d,4,frame};break;}
      if(prior<N)continue;
     }
     int v=NONE;query5(e,&lastb,budget,j,frame,z,ply,NONE,cap,&v,log);CHECK(v<N&&free_at(&z,v));
     if(m==rot[inv[frame]][v])continue;
     m=rot[inv[frame]][v];Answer a=goal5(q,b,ply,cap,m,1);
     if(a.total){
      Board c=b;put(&c,0,m);cert(pf,id,w,a,&q->tr,c,ply+1);hit=(Hit){j,a.us,a.work,a.tree,m,a.total,a.kind,0};break;
     }
     int d=query5(e,&lastb,budget,j,frame,z,ply,v,cap,NULL,log);if(d)hit=(Hit){j,0,0,0,m,d,4,frame};
    }
   }
   if(hit.d){append5(f,hit);previous=hit.m;InterlockedIncrement(&solved);}
   else {fprintf(miss,"%d,%d,%d,%d\n",j,cap,prior,need5[ix].hint);InterlockedIncrement(&unresolved);}
   if(!(InterlockedIncrement(&completed)%(round5==1?500:10)))printf("tested=%ld/%d solved=%ld missing=%ld queries=%ld\n",completed,nneed,solved,unresolved,queries90);
  }
  CHECK(!fflush(f)&&!fflush(pf)&&!fflush(log)&&!fflush(miss));
 }
 fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(f);done(pf);done(log);done(miss);release(q);return 0;
}
int main(int argc,char **argv){
 CHECK(argc>=5);begin5();read5();skip5=calloc(JOBS,1);CHECK(skip5);ignore5("more",20);
 int off=atoi(argv[1]);round5=atoi(argv[2]);workers5=workerCount=atoi(argv[3]);plenty5=atoi(argv[4]);CHECK(workers5>0&&workers5<=56&&plenty5<=8);
 for(int i=5;i<argc;i+=2){CHECK(i+1<argc);ignore5(argv[i],atoi(argv[i+1]));}
 int n=0;for(int i=0;i<nneed;i++)if(!skip5[need5[i].j]&&(off==2||(need5[i].j/N%2)==off))need5[n++]=need5[i];
 nneed=n;qsort(need5,nneed,sizeof(Need),cmp5);printf("AI tasks %d\n",nneed);if(!nneed)return 0;
 sprintf(tag5,"ai%d%d",round5,off);cursor=0;if(round5>1)chunk5=1;
 group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 HANDLE th[56];long long st=ticks();
 for(int i=0;i<workers5;i++){th[i]=(HANDLE)_beginthreadex(NULL,0,ai5,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],worker_mask(i)));ResumeThread(th[i]);}
 for(;;){DWORD code=WaitForMultipleObjects(workers5,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int j=0;j<workers5;j++){Engine *e=activeEngines+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 CloseHandle(group);CHECK(completed==nneed);printf("finished=%ld solved=%ld missing=%ld queries=%ld seconds=%.3f\n",completed,solved,unresolved,queries90,(ticks()-st)/(double)hz);return 0;
}
