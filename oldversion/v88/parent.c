#include "read.h"
#include "../v84/cores.h"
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


static Engine procs84[24];static int *jobs84,jobn84,mode84,focus87,trans87;static volatile LONG ok84;
static void sync84(Engine *e){
 char buf[8192];fputs("ABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int ask84(Engine *e,int id,int m84,int cap,int budget,int *reply){
 Task *a=tasks88+id;Board b=a->b;int ply=a->ply;
 if(m84<N){put(&b,0,m84);ply++;CHECK(!five(&b,0,m84));}
 
 DWORD begin=GetTickCount();char ev[32]="NA",pv[2048]="";int depth=0,m=NONE;
 int attempt=0;
 again84: sync84(e);depth=0;m=NONE;strcpy(ev,"NA");
   if(e->budget!=cap){fprintf(e->in,"INFO max_moves %d\n",cap);e->budget=cap;}
   fputs("BOARD\n",e->in);
   int ix[2]={0,0};
   for(int j=0;j<ply;j++){
    int c=j&1;while(ix[c]<N&&!has(&b,c,ix[c]))ix[c]++;
    int a=ix[c]++;CHECK(a<N);fprintf(e->in,"%d,%d,%d\n",a%15,a/15,c==(ply&1)?1:2);
   }
   fputs("DONE\n",e->in);CHECK(!fflush(e->in));
   char buf[8192];int first=NONE;
   for(;;){
    CHECK(fgets(buf,sizeof buf,e->out));buf[strcspn(buf,"\r\n")]=0;
    if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){if(++attempt<=8){fputs("STOP\n",e->in);CHECK(!fflush(e->in));Sleep(30);e->budget=0;goto again84;}printf("engine error id=%d %s\n",id,buf);exit(2);}
    int x,y,dep;
    if(sscanf(buf,"%d,%d",&x,&y)==2){CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(free_at(&b,m));break;}
    if(sscanf(buf,"MESSAGE depth %d",&dep)!=1)continue;
    char *v=strstr(buf," ev "),*path=strstr(buf," pv ");
    first=NONE;pv[0]=0;strcpy(ev,"NA");depth=dep;
    if(v)CHECK(sscanf(v+4,"%31s",ev)==1);
    if(path){
     CHECK(strlen(path+4)<sizeof pv&&!strchr(path+4,','));strcpy(pv,path+4);
     const char *s=pv;if(isalpha((unsigned char)s[0])&&isdigit((unsigned char)s[1]))first=token76(&s);
    }
   }

 int total=0,align=first==m;
 if(align&&ev[0]==(ply%2?'-':'+')&&ev[1]=='M'){
  char *end;long d=strtol(ev+2,&end,10);if(!*end&&d>=1&&((ply+d)&1)&&ply+d<=cap)total=ply+d;
 }
 if(total==ply+1&&!five(&b,0,m))total=0;

 if(reply)*reply=m;
 EnterCriticalSection(&lock83);
 fprintf(log83,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%lu,%d\n",id,m84,ply,cap,budget,ev,total,m,first,GetTickCount()-begin,depth);
 if(!(++finished%256))CHECK(!fflush(log83));LeaveCriticalSection(&lock83);
 return total;
}

static unsigned __stdcall work84(void *arg){
 Engine *e=procs84+(intptr_t)arg;
 for(;;){
   int j=InterlockedIncrement(&cur);if(j>=jobn84)break;int k=jobs84[j];Task *r=tasks88+k;
   int d=ask84(e,k,r->m,r->cap,budget,NULL);
   if(d)InterlockedIncrement(&ok84);
 }return 0;
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);timeBeginPeriod(1);CHECK(argc==2);int nt=5;budget=number76(argv[1],200000000);
 reload88(0);tasks88=calloc(count+1,sizeof(Task));jobs84=calloc(count+1,sizeof(int));CHECK(tasks88&&jobs84);
 FILE *f=openfile("map/v87/supplement.csv","r");char buf[1024],*v[20];CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  CHECK(fields76(buf,v)==12);int i=atoi(v[0]),w=point(v[2]),m=point(v[3]);CHECK(i>=0&&i<COUNT83&&w<N&&mv88[i][w]==m&&atoi(v[6])<=bound88[i][w]);int k=leafid[i][w];
  if(k>COUNT83&&atoi(v[6])<=leaf[k].cap)tasks88[k].d=atoi(v[6]);
 }done(f);
 f=fopen(D "parents_ai.csv","r");
 if(f){CHECK(fgets(buf,sizeof buf,f));while(fgets(buf,sizeof buf,f)){
   int k,m,p,c,b,d,play,pv;char ev[30];CHECK(sscanf(buf,"%d,%d,%d,%d,%d,%29[^,],%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&play,&pv)==9);
   Leaf *a=leaf+k;CHECK(p==a->ply&&c==a->cap&&m==a->m);if(d){CHECK(play==pv&&d%2&&d<=c&&!strncmp(ev,"-M",2)&&p+atoi(ev+2)==d);tasks88[k].d=d;}tasks88[k].spent=b;
  }done(f);}
 int total=0;
 for(int k=COUNT83+1;k<=count;k++)if(!leaf[k].won&&!tasks88[k].d){
   total++;if(tasks88[k].spent>=budget)continue;
   Leaf *a=leaf+k;Task *r=tasks88+k;r->b=rows83[a->parent].b;put(&r->b,1,a->w);r->m=a->m;r->cap=a->cap;r->ply=a->ply-1;
   jobs84[jobn84++]=k;
 }
 printf("parents unconfirmed %d jobs=%d\n",total,jobn84);if(!jobn84)return 0;
 log83=openfile(D "parents_ai.csv","ab");CHECK(!fseek(log83,0,SEEK_END));if(!ftell(log83))fputs("leaf,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log83);
 InitializeCriticalSection(&lock83);cur=-1;finished=0;DWORD start=GetTickCount();if(nt>jobn84)nt=jobn84;
 hard=budget>=60000000;group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++){
  Engine *e=procs84+j;launch(e);prefer_rapfi84(e->process,j,nt);fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
 }
 HANDLE th[40];for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,work84,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int next=5000;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);
  if(cur>=next){printf("done %ld ok=%ld wall=%.2f\n",cur,ok84,(GetTickCount()-start)/1000.);next+=5000;}
  for(int j=0;j<nt;j++){
   Engine *e=procs84+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD z;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&z,NULL));}
  }
 }
 done(log83);CloseHandle(group);
 printf("success=%ld queries=%ld elapsed=%.2f\n",ok84,finished,(GetTickCount()-start)/1000.);return 0;
}
