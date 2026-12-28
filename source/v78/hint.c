#include "core.h"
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
 base78();DWORD start=GetTickCount();
 for(int h=1;h<=6;h++)for(int i=1;i<=amount;i++){
  Task77 *p=work+i;
  if(focus78(i)&&p->hard==h)tasks[ntasks++]=(Job73){p->b,i,0,0,p->ply,p->cap,{0}};
 }
 int nt=10;budget=22000;cur=-1;finished=0;
 printf("AI jobs %d\n",ntasks);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 FILE *out=openfile(V78 "_ai.csv","wb");fputs("task,ply,cap,move,score,total,ms,hard\n",out);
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
  fprintf(out,"%d,%d,%d,%s,%s,%d,%d,%d\n",t.k,t.ply,t.cap,coord[a.move],a.ev,d,a.ms,work[t.k].hard);
 }
 done(out);printf("AI candidates within cap %d, seconds %.2f\n",saved,(GetTickCount()-start)/1000.);
 return 0;
}
