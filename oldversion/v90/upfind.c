#include "graph.h"
typedef struct {int p,w,t,d;} RefUp;
typedef struct {Board b;int node,cap,ply,old,blocked,n;RefUp ref[512];int m,d,kind,us,tree,work;} Up;
static Up u[32];static int un;
static U *patched,*explicitEdge;
static void inputUp(void){
 char line[65536],*v[24];FILE *f=openfile(D90 "variant/pending.csv","r");CHECK(fgets(line,sizeof line,f));
 patched=calloc((size_t)p89*N,1);explicitEdge=calloc((size_t)p89*N,1);CHECK(patched&&explicitEdge);
 FILE *patch=openfile(D90 "variant/replacements.csv","r");CHECK(fgets(line,sizeof line,patch));
 while(fgets(line,sizeof line,patch)){CHECK(split89(line,v)==9);int i=atoi(v[0])?extMap[atoi(v[1])]-1:atoi(v[1]);int w=point(v[2]);patched[(size_t)i*N+w]=1;}done(patch);
 FILE *old=openfile(SRC89 "wl_v87_reselected.csv","r");CHECK(fgets(line,sizeof line,old));
 for(int i=0;i<BASE_COUNT;i++){CHECK(fgets(line,sizeof line,old)&&split89(line,v)==13);const char *s=v[12];while(*s){int w=token76(&s);explicitEdge[(size_t)i*N+w]=1;char *p=strchr(s,' ');if(!p)break;s=p+1;}}done(old);
 int target[32],num=0;
 while(fgets(line,sizeof line,f)){CHECK(split89(line,v)==8);int node=atoi(v[2]);CHECK(node>=1&&node<=n89&&num<32);target[num++]=node;}
 done(f);
 for(int z=0;z<num;z++){
  GraphNode *n=nodes89+target[z];GraphParent *p=parents89+n->sample;
  if(patched[(size_t)n->sample*N+n->w])continue;
  Board b=p->board;put(&b,1,n->w);int t;b=canonical(b,&t);int j;
  for(j=0;j<un;j++)if(same(&u[j].b,&b))break;
  if(j==un){CHECK(un<32);Up *a=u+un++;a->b=b;a->node=target[z];a->cap=n->required;a->ply=p->ply+1;a->old=rot[t][n->b];}
 }
 for(int i=0;i<un;i++){
  Up *a=u+i;
  for(int w=0;w<N;w++)if(has(&a->b,1,w)){
   Board pre=a->b;pre.a[1][w>>6]^=(Q)1<<(w&63);int t;Board can=canonical(pre,&t);int k=findNode(can,0);if(!k)continue;GraphNode *n=nodes89+k;
   if(n->need&&(!n->kind||n->us>100000)&&!n->terminal)a->blocked=1;
   if(!n->parent)continue;int pi=n->parent-1;GraphParent *p=parents89+pi;
   for(int s=0;s<8;s++){
    Board x=turn(&pre,s);if(!same(&x,&p->board))continue;
    int v=rot[s][w];CHECK(p->limit[v]);if(rot[inv[s]][p->move[v]]!=a->old)continue;
    int seen=0;for(int j=0;j<a->n;j++)if(a->ref[j].p==pi&&a->ref[j].w==v)seen=1;if(seen)continue;
    if(patched[(size_t)pi*N+v]||explicitEdge[(size_t)pi*N+v])a->blocked=1;
    CHECK(a->n<512);a->ref[a->n++]=(RefUp){pi,v,s,p->limit[v]};if(p->limit[v]<a->cap)a->cap=p->limit[v];
   }
  }
  printf("up node=%d refs=%d cap=%d blocked=%d ply=%d\n",a->node,a->n,a->cap,a->blocked,a->ply);
 }
}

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



static Engine engUp[20];
static void sync84(Engine *e){
 char buf[8192];fputs("ABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int ask84(Engine *e,int id,Board b,int ply,int m84,int cap,int budget,int *reply,FILE *log,int orientation){
 if(m84<N){put(&b,0,m84);ply++;CHECK(!five(&b,0,m84));}
 
 b=turn(&b,orientation);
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

 m=rot[inv[orientation]][m];if(first<N)first=rot[inv[orientation]][first];
 if(reply)*reply=m;
 fprintf(log,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%lu,%d\n",id,m84,ply,cap,budget,ev,total,m,first,GetTickCount()-begin,depth);
 if(!(InterlockedIncrement(&queries90)%1024))CHECK(!fflush(log));
 return total;
}



static int candidate[32][225],budgetUp;
static unsigned __stdcall findUp(void *arg){
 int worker=(int)(intptr_t)arg;Engine *e=engUp+worker;char path[128];sprintf(path,D90 "upstream_rapfi_%02d.csv",worker);FILE *log=openfile(path,"wb");
 fputs("task,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log);
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=un)break;Up *a=u+i;if(a->blocked||!a->n)continue;
  U tried[N]={0};int found=0;
  for(int t=0;t<8&&found<4;t++){
   int m=NONE;ask84(e,i+1,a->b,a->ply,NONE,a->cap,budgetUp,&m,log,t);
   if(m==a->old||tried[m])continue;tried[m]=1;
   int d=ask84(e,i+1,a->b,a->ply,m,a->cap,budgetUp,NULL,log,t);
   if(d){candidate[i][m]=d;found++;printf("up candidate node=%d m=%s total=%d\n",a->node,coord[m],d);}
  }
  Option opt[N];int n=choices(&a->b,opt,N);
  for(int j=0;j<n&&j<36&&found<4;j++){
   int m=opt[j].m;if(m==a->old||tried[m])continue;tried[m]=1;
   int d=ask84(e,i+1,a->b,a->ply,m,a->cap,budgetUp,NULL,log,0);
   if(d){candidate[i][m]=d;found++;printf("up candidate node=%d m=%s total=%d\n",a->node,coord[m],d);}
  }
  printf("node=%d candidates=%d\n",a->node,found);
 }
 done(log);return 0;
}
int main(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);graph89();getPrevious();inputUp();budgetUp=350000;
 initCPU90();int threads=smaller(un,16);if(!threads)return 0;
 group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int t=0;t<threads;t++){launch(engUp+t);pinEngine90(engUp[t].process,t,threads);fprintf(engUp[t].in,"INFO max_node %d\nINFO time_left 50000000\n",budgetUp);CHECK(!fflush(engUp[t].in));}
 cur=-1;HANDLE th[20];for(int t=0;t<threads;t++){th[t]=(HANDLE)_beginthreadex(NULL,0,findUp,(void*)(intptr_t)t,CREATE_SUSPENDED,NULL);CHECK(th[t]&&SetThreadAffinityMask(th[t],workerMask90(t,threads)));CHECK(ResumeThread(th[t])!=(DWORD)-1);}
 for(;;){DWORD code=WaitForMultipleObjects(threads,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int t=0;t<threads;t++){Engine *e=engUp+t;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 for(int t=0;t<threads;t++)CloseHandle(th[t]);CloseHandle(group);
 FILE *f=openfile(D90 "upstream_rapfi_candidates.csv","wb");fputs("job,node,move,total,cap\n",f);
 for(int i=0;i<un;i++)for(int m=0;m<N;m++)if(candidate[i][m])fprintf(f,"%d,%d,%d,%d,%d\n",i+1,u[i].node,m,candidate[i][m],u[i].cap);done(f);
 return 0;
}