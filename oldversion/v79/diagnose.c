#include "base.h"
static unsigned __stdcall play78(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=ntasks)break;
  Job73 *j=tasks+k;
  Sleep(3);fprintf(e->in,"INFO MAX_MOVES %d\n",j->cap);CHECK(!fflush(e->in));
  j->a=solve_engine(e,k);InterlockedIncrement(&finished);
 }
 return 0;
}
int main(void){
 input79();DWORD start=GetTickCount();
 int nt=10;budget=28000;cur=-1;finished=0;
 printf("AI jobs %d\n",ntasks);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 FILE *out=openfile(BASE79 "_ai.csv","wb");fputs("job,mode,id,from,white,ply,old_cap,move,score,black_total,ms,direct,unresolved\n",out);
 HANDLE th[16];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,play78,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int saved=0,next=1000;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);
  CHECK(code==WAIT_TIMEOUT||code==WAIT_OBJECT_0);
  for(int j=0;j<nt;j++){
   Engine *e=engines+j;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
  if(finished>=next){printf("done %ld %.2fs\n",finished,(GetTickCount()-start)/1000.);next+=1000;}
  if(code==WAIT_OBJECT_0)break;
 }
 CHECK(finished==ntasks);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);fputs("END\n",engines[j].in);fclose(engines[j].in);}
 for(int j=0;j<nt;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
 CloseHandle(group);
 for(int j=0;j<ntasks;j++){
  Job73 t=tasks[j];Analysis a=t.a;int d=a.mate>0?a.ply+a.mate:0;saved+=d>0&&d<=t.cap;
  fprintf(out,"%d,%d,%d,%d,%s,%d,%d,%s,%s,%d,%d,%d,%d\n",j,side79[j],t.k,t.id,t.w<N?coord[t.w]:"-",t.ply,oldcap[t.k],coord[a.move],a.ev,d,a.ms,gaps78[t.k],open79[t.k]);
 }
 done(out);printf("AI candidates within cap %d, seconds %.2f\n",saved,(GetTickCount()-start)/1000.);
 return 0;
}
