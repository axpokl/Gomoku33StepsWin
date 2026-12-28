#include "base.h"
#define OUT81 "map/h8_v81_rapfi33"
static int ids81[200000];static char paths81[5000][200];
static void cases81(void){
 setbuf(stdout,NULL);init();init_lines();char buf[512],kind[20],path[192],w[8],b[8];int id;
 FILE *f=openfile(OUT81 "_missing.csv","r");CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  if(strncmp(buf,"LEAF,",5)||strstr(buf,",WHITE_3,")||strstr(buf,",WHITE_1,"))continue;
  CHECK(sscanf(buf,"%19[^,],%d,%191[^,],%7[^,],%7[^,]",kind,&id,path,w,b)==5);
  char *last=strrchr(path,' ');CHECK(last&&!strcmp(last+1,b));*last=0;CHECK(ntasks<5000);strcpy(paths81[ntasks],path);
  Board z={0};int ply=0;
  for(char *u=strtok(path," ");u;u=strtok(NULL," ")){put(&z,ply%2,pt77(u));ply++;}
  CHECK(!(ply%2));ids81[ntasks]=id;tasks[ntasks++]=(Job73){z,id,0,pt77(b),ply,33,{0}};
 }done(f);
}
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
 cases81();DWORD start=GetTickCount();
 int nt=6;budget=96000;cur=-1;finished=0;
 printf("AI jobs %d\n",ntasks);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 FILE *out=openfile(OUT81 "_replies.csv","wb");fputs("parent,after_white,old_black,rapfi_move,score,black_total,ms\n",out);
 HANDLE th[16];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,play78,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int saved=0,next=250;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);
  CHECK(code==WAIT_TIMEOUT||code==WAIT_OBJECT_0);
  for(int j=0;j<nt;j++){
   Engine *e=engines+j;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
  if(finished>=next){printf("done %ld %.2fs\n",finished,(GetTickCount()-start)/1000.);next+=250;}
  if(code==WAIT_OBJECT_0)break;
 }
 CHECK(finished==ntasks);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);fputs("END\n",engines[j].in);fclose(engines[j].in);}
 for(int j=0;j<nt;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
 CloseHandle(group);
 for(int j=0;j<ntasks;j++){
  Job73 t=tasks[j];Analysis a=t.a;int d=a.mate>0?a.ply+a.mate:0;saved+=d>0&&d<=t.cap;
  fprintf(out,"%d,%s,%s,%s,%s,%d,%d\n",t.k,paths81[j],coord[t.w],coord[a.move],a.ev,d,a.ms);
 }
 done(out);printf("AI candidates within cap %d, seconds %.2f\n",saved,(GetTickCount()-start)/1000.);
 return 0;
}