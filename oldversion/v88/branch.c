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

#undef D
#define D "map/v88/variant/"
static U changed[COUNT83][N];
static void variant(void){
 FILE *f=openfile("map/v88/trial.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 int *chosen=calloc(nn+1,4),*dist=calloc(nn+1,4),*orig=calloc(nn+1,4),*trial=calloc(nn+1,4),ix=0,n=0,b=0;
 while(fgets(buf,sizeof buf,f)){
  int k,m,p,c,g,d,play,first;char ev[32];ix++;
  CHECK(sscanf(buf,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d",&k,&m,&p,&c,&g,ev,&d,&play,&first)==9&&k>0&&k<=nn);
  Task *r=tasks88+k;CHECK(r->lock&&r->cap==c);
  if(!d||m==NONE||r->d)continue;
  CHECK(d<=c&&d%2&&d>p&&p==r->ply+1&&play==first&&play!=m&&free_at(&r->b,play)&&free_at(&r->b,m)&&!strncmp(ev,"-M",2)&&p+number76(ev+2,33)==d);
  if((bad88[k].bits[m/64]>>(m%64))&1)continue;
  chosen[k]=m;dist[k]=d;trial[k]=ix+1;
 }
 done(f);
 for(int pass=0;pass<=1;pass++){
 FILE *out=pass?openfile(D "replace.csv","wb"):NULL;
 if(pass)fputs("v87,white,old_black,new_black,old_limit,total,task,trial_line,old_leaf,was_pending\n",out);
 for(int i=0;i<COUNT83;i++)for(int w=0;w<N;w++)if(bound88[i][w]){
  Board a=rows83[i].b,z;put(&a,1,w);int t=canonical84(a,&z),k=heads[hash84(z)];
  while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
  if(!k||!dist[k])continue;
  Task *r=tasks88+k;int l=leafid[i][w];
  if(!pass){
   if(ref88[i][w]||l<=COUNT83||dist[k]>bound88[i][w]){dist[k]=0;b++;continue;}
   orig[k]=r->m;
  }else{
   if(rot[t][mv88[i][w]]!=orig[k]){
    for(t=0;t<8;t++){Board q=turn(&a,t);if(same(&z,&q)&&rot[t][mv88[i][w]]==orig[k])break;}CHECK(t<8);
   }
   int m=rot[inv[t]][chosen[k]];CHECK(free_at(&a,m)&&dist[k]<=bound88[i][w]&&!ref88[i][w]);
   fprintf(out,"%d,%s,%s,%s,%d,%d,%d,%d,%d,%d\n",i,coord[w],coord[mv88[i][w]],coord[m],bound88[i][w],dist[k],k,trial[k],l,!leaf[l].won);
   mv88[i][w]=m;bound88[i][w]=dist[k];changed[i][w]=1;n++;
   r->d=dist[k];r->m=chosen[k];r->how=6;
  }
 }
 if(pass)done(out);
 }
 printf("variant changed=%d excluded=%d\n",n,b);
 free(dist);free(orig);free(chosen);free(trial);
}
static int cross[2][225],mapt[2][225],oldm[2]={68,99},mapped[2],leafrot[2];
static Board updated[2];static int baseCount;
static void branch(void){
 baseCount=nn;CHECK(pars[13483].id==802014&&leaf[802014].occ==1);
 for(int j=0;j<2;j++){
  int m=oldm[j];Board u=rows83[4172].b,b;put(&u,1,point("k6"));canonical84(u,&b);
  for(int k=heads[hash84(b)];k;k=tasks88[k].next)if(same(&b,&tasks88[k].b))CHECK(tasks88[k].m==NONE||tasks88[k].i==13483);
  put(&u,0,m);leafrot[j]=canonical84(u,updated+j);
  for(int k=1;k<=count;k++)CHECK(!same(&leaf[k].b,updated+j));
  for(int w=0;w<N;w++)if(free_at(&u,w)){
   Board a=u,z;put(&a,1,w);CHECK(!five(&a,1,w));int t=canonical84(a,&z),h=hash84(z),k=heads[h];while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
   if(!k){k=++nn;CHECK(nn<na);tasks88[k]=(Task){z,heads[h],13483,w,t,10,23,NONE,0,0,0,0,NONE,NONE};heads[h]=k;}
   else mapped[j]++;
   cross[j][w]=k;mapt[j][w]=t;
  }
 }
 for(int i=0;i<COUNT83;i++)if(rows83[i].ply==9){
  Board x=rows83[i].b;memset(x.a[1],0,sizeof x.a[1]);Board y;canonical84(x,&y);
  int match=0;for(int j=0;j<2;j++){Board z=updated[j],b;memset(z.a[1],0,sizeof z.a[1]);canonical84(z,&b);match+=same(&b,&y);}
  if(!match)continue;
  for(int w=0;w<N;w++)if(bound88[i][w]){
   Board b=rows83[i].b,z;put(&b,1,w);int t=canonical84(b,&z),k=heads[hash84(z)];while(k&&!same(&tasks88[k].b,&z))k=tasks88[k].next;
   if(k>baseCount){Task *a=tasks88+k;int m=rot[t][mv88[i][w]];CHECK(a->m==NONE||a->m==m);a->m=m;a->lock=1;}
  }
 }
 printf("new tasks %d matches %d/%d\n",nn-baseCount,mapped[0],mapped[1]);
}

static unsigned __stdcall work84(void *arg){
 Engine *e=procs84+(intptr_t)arg;
 for(;;){
 int j=InterlockedIncrement(&cur);if(j>=jobn84)break;int k=jobs84[j];Task *r=tasks88+k;int m=r->m;
 if(m==NONE)ask84(e,k,NONE,23,budget,&m);
 Board z=r->b;put(&z,0,m);CHECK(!five(&z,0,m));int d=ask84(e,k,m,23,budget,NULL);
 if(d){r->d=d;r->m=m;r->how=6;InterlockedIncrement(&ok84);}
 }
 return 0;
}
static int ai(int nt){
 if(!jobn84)return 0;
 log83=openfile(D "branch_ai.csv","wb");fputs("task,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log83);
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

int main(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);build88(0);readlocal(0);loadlog();variant();branch();
 Search *q=workspace();jobs84=calloc(500,sizeof(int));budget=190000;
 FILE *pf=openfile(D "branch.proof","wb");vcf_limit=1600;
 for(int k=baseCount+1;k<=nn;k++){
  Task *r=tasks88+k;int m=r->m,d=0;
  if(m==NONE)d=prove(q,&r->b,10,23,30000,&m);else d=use_move(q,r->b,10,23,m,30000);
  if(d){r->d=d;r->m=m;r->how=4+q->vct;CHECK(after88(r,m,d,q->vct,&q->tr,0));CHECK(fwrite(&k,4,1,pf)==1);encode83(pf,&q->tr,q->tr.last);}
  else jobs84[jobn84++]=k;
 }
 int x=0;CHECK(fwrite(&x,4,1,pf)==1);done(pf);printf("AI jobs=%d\n",jobn84);ai(14);
 FILE *f=openfile(D "branch.csv","wb");fputs("candidate,white,black,total,task,method\n",f);
 for(int j=0;j<2;j++){
  int missing=0;for(int w=0;w<N;w++)if(cross[j][w]){
   Task *r=tasks88+cross[j][w];int d=r->d;if(!d||d>23)missing++;
   fprintf(f,"%s,%s,%s,%d,%d,%d\n",coord[oldm[j]],coord[w],d?coord[rot[inv[mapt[j][w]]][r->m]]:"",d,cross[j][w],r->how);
  }printf("branch %d missing=%d\n",j,missing);
 }
 done(f);return 0;
}