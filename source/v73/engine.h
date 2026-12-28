#include <io.h>
#include <fcntl.h>
typedef struct {int ply,mate,move,depth,limit,ms; char ev[24];} Analysis;
typedef struct {Board b;int k,id,w,ply,cap;Analysis a;} Job73;
static Job73 tasks[200000];
static int budget,ntasks;
static HANDLE group;
static int hard;
typedef struct {FILE *in,*out;HANDLE process;int budget;volatile LONG waiting;HANDLE pipe;} Engine;
static Engine engines[21];

static void launch(Engine *e){
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE ri,wi,ro,wo;
 CHECK(CreatePipe(&ri,&wi,&sa,0)&&SetHandleInformation(wi,HANDLE_FLAG_INHERIT,0));
 CHECK(CreatePipe(&ro,&wo,&sa,0)&&SetHandleInformation(ro,HANDLE_FLAG_INHERIT,0));
 STARTUPINFOA si={0};si.cb=sizeof si;si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=ri;si.hStdOutput=wo;si.hStdError=wo;
 PROCESS_INFORMATION pi;char cmd[]="pbrain-rapfi-windows-avx2.exe";
 CHECK(CreateProcessA("AI\\Rapfi\\pbrain-rapfi-windows-avx2.exe",cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,"AI\\Rapfi",&si,&pi));
 CHECK(AssignProcessToJobObject(group,pi.hProcess));
 CloseHandle(ri);CloseHandle(wo);CloseHandle(pi.hThread);e->process=pi.hProcess;
 e->pipe=wi;
 e->in=_fdopen(_open_osfhandle((intptr_t)wi,_O_WRONLY|_O_BINARY),"wb");
 e->out=_fdopen(_open_osfhandle((intptr_t)ro,_O_RDONLY|_O_BINARY),"rb");CHECK(e->in&&e->out);
 fprintf(e->in,"START 15\nINFO rule 0\nINFO timeout_turn %d\nINFO thread_num %d\n",hard?600000:120000,hard?2:1);fflush(e->in);
 char line[8192];do{CHECK(fgets(line,sizeof line,e->out)&&strncmp(line,"ERROR",5));}while(strncmp(line,"OK",2));
}

static int parse_score(Analysis *p){
 const char *ev=p->ev;
 if((ev[0]!='+'&&ev[0]!='-')||ev[1]!='M')return 0;
 char *end;long d=strtol(ev+2,&end,10);
 CHECK(!*end&&d>0&&d+p->ply<=225&&((d%2==1)==(ev[0]=='+')));
 return (p->ply%2)==(ev[0]=='-')?d:-d;
}
static Board position(int k,int *ply){*ply=tasks[k].ply;return tasks[k].b;}
static Analysis solve_engine(Engine *e,int k){
 Analysis a={0};Board b=position(k,&a.ply);
 DWORD start=GetTickCount();
 char line[8192],ev[20]="";int dep=0,m=-1;
 /* Rapfi may still set thinking=true just after printing its move.
    Require an explicit response to ABOUT before sending another position. */
 fputs("STOP\nABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(line,sizeof line,e->out));}while(!strstr(line,"name="));
 InterlockedExchange(&e->waiting,0);
 if(e->budget!=budget){
  fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);e->budget=budget;
 }
 fputs("BOARD\n",e->in);
 int next[2]={0,0};
 for(int i=0;i<a.ply;i++){
  int color=i&1,u=next[color];
  while(u<N&&!has(&b,color,u))u++;
  CHECK(u<N);next[color]=u+1;
  fprintf(e->in,"%d,%d,%d\n",u%15,u/15,color==(a.ply&1)?1:2);
 }
 CHECK(fputs("DONE\n",e->in)>=0&&!fflush(e->in));
 while(1){
  if(!fgets(line,sizeof line,e->out)||!strncmp(line,"ERROR",5)||!strncmp(line,"UNKNOWN",7)){
   printf("protocol error on %d: %s\n",k,feof(e->out)?"EOF":line);exit(7);
  }
  int x,y;
  if(sscanf(line,"%d,%d",&x,&y)==2){
   CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(free_at(&b,m));break;
  }
  char *t=strstr(line," ev ");
  if(t&&sscanf(line,"MESSAGE depth %d",&dep)==1)CHECK(sscanf(t," ev %19s",ev)==1);
 }
 if(!ev[0])strcpy(ev,"NA");

 a.limit=budget;a.depth=dep;a.move=m;a.ms=GetTickCount()-start;strcpy(a.ev,ev);a.mate=parse_score(&a);
 CHECK(strcmp(a.ev,"+M1")||five(&b,a.ply&1,m));return a;
}
static unsigned __stdcall analyze73(void *arg){
 Engine *eng=engines+(intptr_t)arg;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=ntasks)break;
  Job73 *j=tasks+k;
  if(j->a.mate>0&&j->ply+j->a.mate<=j->cap)continue;
  Analysis a=solve_engine(eng,k);
  if(!j->a.limit||!j->a.mate||(a.mate>0&&a.mate<j->a.mate))j->a=a;
  InterlockedIncrement(&finished);
 }
 return 0;
}
static void analysis73(int nt,int cap){
 budget=cap;cur=-1;finished=0;
 HANDLE th[21];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,analyze73,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 while(1){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,100);
  if(code==WAIT_OBJECT_0)break;
  CHECK(code==WAIT_TIMEOUT);
  for(int i=0;i<nt;i++){
   Engine *e=engines+i;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;
    CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
 }
 for(int i=0;i<nt;i++)CloseHandle(th[i]);

 printf("Rapfi %d: %ld\n",budget,finished);
}
static void engine73(void){
 int nt=12;
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int i=0;i<nt;i++)launch(engines+i);

 analysis73(nt,18000);analysis73(nt,180000);
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
}

static void find_moves(void){
 ntasks=0;
 for(int i=0;i<plan.count;i++){
  Origin p=orig[i];if(!p.num)continue;
  if(!p.reported||p.reported>p.cap)tasks[ntasks++]=(Job73){p.b,-1,i,NONE,p.ply,p.cap,{0}};
  for(int k=p.first;k<p.first+p.num;k++){
   Step73 t=a1[k];if(t.d||hints[i][t.w]!=NONE)continue;
   Board b=p.b;put(&b,1,t.w);
   tasks[ntasks++]=(Job73){b,k,i,t.w,p.ply+1,p.cap,{0}};
  }
 }
 printf("Rapfi candidates %d\n",ntasks);engine73();
 FILE *f=openfile(BASE "_engine.csv","wb");
 fputs("id,white0,black_or_white0,ply,cap,ev,bound,within,budget,ms\n",f);
 for(int n=0;n<ntasks;n++){
  Job73 j=tasks[n];Analysis a=j.a;int d=a.mate>0?j.ply+a.mate:0;
  fprintf(f,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%d\n",j.id,j.w,a.move,j.ply,j.cap,a.ev,d,d&&d<=j.cap,a.limit,a.ms);
 }
 done(f);
}
