#define __USE_MINGW_ANSI_STDIO 1
#include <windows.h>
#include <process.h>
#include "../v65/board.h"
#include "../v68/threat.h"
#define ROOT "map/v65-v68/wl_h8_blackleaf_fast_few_sym_same"
#define BOOK ROOT "_plus2"
#define REPORT BOOK "_vct70"
typedef struct {Board b; int raw,ply,view,first,n,in,parent,frame,w,m;Result fast,best;int retry;} Row;
typedef struct {int w,m,t,id;} Edge70;
static Row *row;
static Edge70 *arc;
static int nodes,arcs,base,leaves,extended;

static double seconds(void){
 LARGE_INTEGER t,f;CHECK(QueryPerformanceFrequency(&f)&&QueryPerformanceCounter(&t));
 return (double)t.QuadPart/f.QuadPart;
}
static void readbook(void){
 int hd[4];FILE *f=openfile(BOOK ".tree","rb");CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6401&&hd[1]==2);
 nodes=hd[2];arcs=hd[3];CHECK(nodes>0&&nodes<1500000&&arcs>0&&arcs<2000000);
 row=calloc(nodes,sizeof *row);arc=calloc(arcs,sizeof *arc);CHECK(row&&arc);
 int used=0;
 for(int i=0;i<nodes;i++){
  int key[4];Row *s=row+i;
  CHECK(fread(key,sizeof key,1,f)==1&&fread(&s->b,sizeof(Board),1,f)==1);
  s->raw=key[1];s->ply=key[3];s->view=fgetc(f);s->n=fgetc(f);s->first=used;
  if(s->raw<0&&!base)base=i;
  CHECK(s->raw>=0?!base:(s->raw==-i&&!s->n&&!s->view));
  CHECK(s->view>=0&&s->view<8&&s->n>=0&&s->n<N&&used+s->n<=arcs);
  CHECK(s->ply>0&&s->ply<=33&&(s->ply&1));
  if(!s->n)leaves++;
  U seen[N]={0};
  for(int j=0;j<s->n;j++){
   Edge70 *e=&arc[used++];e->w=fgetc(f);e->m=fgetc(f);e->t=fgetc(f);
   CHECK(fread(&e->id,4,1,f)==1&&e->id>0&&e->id<nodes);
   CHECK(e->w>=0&&e->w<N&&e->m>=0&&e->m<N&&e->t>=0&&e->t<8&&!seen[e->w]++);
   Row *c=row+e->id;
   if(!c->in++){c->parent=i;c->w=e->w;c->m=e->m;c->frame=e->t;}
  }
 }
 CHECK(fgetc(f)==EOF&&used==arcs&&base>0);done(f);
 Board first={0};put(&first,0,112);CHECK(same(&row[0].b,&first)&&row[0].ply==1);
 for(int i=0;i<nodes;i++){
  Row *s=row+i;CHECK(!i||s->in>0);
  if(i>=base)CHECK(s->in==1&&s->frame==0);
  if(!s->n)continue;
  int expanded=arc[s->first].id>=base;
  if(expanded){extended++;CHECK(s->n==N-s->ply);}
  for(int j=0;j<s->n;j++){
   Edge70 e=arc[s->first+j];CHECK((e.id>=base)==expanded);
   Board b=s->b;put(&b,1,e.w);CHECK(!five(&b,1,e.w));put(&b,0,e.m);
   Board child=turn(&b,e.t);
   CHECK(same(&child,&row[e.id].b)&&s->ply+2==row[e.id].ply);
  }
 }
 printf("nodes=%d arcs=%d leaves=%d base=%d extended=%d\n",nodes,arcs,leaves,base,extended);
}

#define PLUS BOOK "_plus2"
#define MAXE 1600000
#define MAXP 280000
typedef struct {int id,w,b,d,type,calls;} Job;
static Job J[MAXE];
static int nj,np,start[MAXP],ids[MAXP];
static volatile LONG cur=-1,finished,successful;
static void load_inputs(void){
 init();init_lines();vct_limit=32000;readbook();CHECK(nodes<MAXP);
 FILE *f=openfile(REPORT ".csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,f));
 for(int i=0;i<nodes;i++){
  Row *p=row+i;if(p->n)continue;
  int id,src,ply,pass,bound;
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%*[^,],%d,%d",&id,&src,&ply,&bound,&pass)==5);
  CHECK(id==i&&src==p->raw&&ply==p->ply&&pass==(bound&&bound<=33));
  if(pass)continue;
  ids[np++]=i;start[i]=nj+1;CHECK(p->ply+2<=33);
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   CHECK(!five(&p->b,1,w)&&nj<MAXE);
   J[nj++]=(Job){i,w,NONE,0,0,0};
  }
  CHECK(nj-start[i]+1==N-p->ply);
 }
 CHECK(fgetc(f)==EOF);done(f);
 printf("Expanding %d parents into %d new leaves\n",np,nj);
}
static Board after_white(Job j){Board b=row[j.id].b;put(&b,1,j.w);return b;}
static int move1(Search *q,Result r){
 if(!won(r))return NONE;
 CHECK(q->tr.active&&q->tr.last&&r.depth);return q->tr.v[q->tr.last].move;
}
static void fastjob(Search *q,Job *j){
 Board b=after_white(*j);int ply=row[j->id].ply+1;
 Result r=evaluate_leaf(q,&b,ply,vcf_limit,vct_limit);
 j->b=move1(q,r);j->type=r.status;j->d=r.depth;j->calls=r.work;
 if(j->b<N){
  CHECK(free_at(&b,j->b));put(&b,0,j->b);q->tr.last=q->tr.v[q->tr.last].child;
  CHECK(replay_win(&q->tr,&b,1,r.status==THREAT,r.depth-1));
  if(ply+r.depth<=33)InterlockedIncrement(&successful);
 }
}
static unsigned __stdcall work(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=q->quick=1;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=nj)break;
  fastjob(q,&J[k]);
  LONG count=InterlockedIncrement(&finished);
  if(count%200000==0||count==nj)printf("fast %ld / %d, <=33 %ld\n",count,nj,successful);
 }
 free(q->tr.v);free(q);return 0;
}
static void pool(int nt,unsigned (__stdcall *fn)(void*)){
 HANDLE th[20];CHECK(nt>=1&&nt<=20);cur=-1;finished=0;
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}
static void fast_phase(int audit){
 pool(threads=14,work);
 FILE *f=openfile(PLUS "_fast.tmp",audit?"rb":"wb");
 for(int i=0;i<nj;i++){
  Job a;
  if(audit)CHECK(fread(&a,sizeof a,1,f)==1&&!memcmp(&a,J+i,sizeof a));
  else CHECK(fwrite(J+i,sizeof a,1,f)==1);
 }
 done(f);
}
static void read_fast(void){
 FILE *f=openfile(PLUS "_fast.tmp","rb");
 for(int i=0;i<nj;i++){
  Job a;CHECK(fread(&a,sizeof a,1,f)==1&&a.id==J[i].id&&a.w==J[i].w);
  J[i]=a;
 }
 CHECK(fgetc(f)==EOF);done(f);
}
#include <io.h>
#include <fcntl.h>
typedef struct {int ply,mate,move,depth,limit,ms; char ev[24];} Analysis;
typedef struct {Analysis a[2];} Extra;
static int need[MAXP],reuse[MAXE],rescued[MAXE];
static void count_needs(void){
 for(int k=0;k<nj;k++)if(!(J[k].d&&J[k].d+row[J[k].id].ply+1<=33))need[J[k].id]++;
}
static Extra E[MAXE];
static Analysis Original[MAXP];
static int fastok(int k){return J[k].d&&J[k].d+row[J[k].id].ply+1<=33;}
static int bound_of(Analysis a){return a.mate>0?a.ply+a.mate:0;}
static int in33(Analysis a){return bound_of(a)&&bound_of(a)<=33;}
static int choose(int k){
 Job j=J[k];Analysis a=E[k].a[0];
 if(reuse[k])return reuse[k]-1;
 if(fastok(k)||!a.limit)return j.b;
 if(j.d&&(!a.mate||a.mate>j.d))return j.b;
 return a.move;
}
static int stage,budget,order[MAXE],cnt;
static U previous_ok[MAXP];
static void reference(void){
 FILE *f=openfile(BOOK "_checks.csv","r");char line[1024];CHECK(fgets(line,sizeof line,f));
 for(int i=base;i<nodes;i++){
  CHECK(fgets(line,sizeof line,f)&&atoi(line)==i);char *q=strrchr(line,',');CHECK(q);previous_ok[i]=atoi(q+1);
 }
 CHECK(fgetc(f)==EOF);done(f);
}
static CRITICAL_SECTION lock;
static FILE *logfile;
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
static Board position(int k,int *ply){
 if(stage==2){*ply=row[k].ply;return row[k].b;}
 Board b=after_white(J[k]);*ply=row[J[k].id].ply+1;
 if(stage==1){put(&b,0,choose(k));(*ply)++;}
 return b;
}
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
static Analysis *target(int k){return stage==2?Original+k:E[k].a+stage;}
static int tried[3][MAXE];
static void keep_best(int k,Analysis a){
 int before=stage==0?choose(k):NONE;
 Analysis *old=target(k);
 CHECK(!a.mate||!old->mate||(a.mate>0)==(old->mate>0));
 if(!old->limit||(!old->mate&&a.limit>=old->limit)||(a.mate&&(!old->mate||abs(a.mate)<abs(old->mate))))*old=a;
 if(stage==0&&choose(k)!=before){E[k].a[1]=(Analysis){0};tried[1][k]=0;}
}

static void resume(void){
 FILE *f=fopen(PLUS "_engine.csv","r");if(!f)return;char s[512];CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  int k,id,w,b;Analysis a={0};
  CHECK(sscanf(s,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%23[^,],%d",&stage,&k,&id,&w,&b,&a.ply,&a.limit,&a.depth,&a.ms,a.ev,&a.move)==11);
  CHECK(stage>=0&&stage<=2&&k>=0&&k<(stage==2?nodes:nj));
  CHECK(id==(stage==2?k:J[k].id)&&w==(stage==2?NONE:J[k].w));
  if(stage==1&&b!=choose(k))continue;
  int ply;Board pos=position(k,&ply);
  CHECK(a.ply==ply&&a.move>=0&&a.move<N&&free_at(&pos,a.move));
  a.mate=parse_score(&a);keep_best(k,a);if(a.limit>tried[stage][k])tried[stage][k]=a.limit;
 }done(f);
}
static unsigned __stdcall worker(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=cnt)break;
  int k=order[i];Analysis a=solve_engine(e,k);
  keep_best(k,a);tried[stage][k]=budget;
  EnterCriticalSection(&lock);
  fprintf(logfile,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d\n",stage,k,stage==2?k:J[k].id,stage==2?NONE:J[k].w,stage==1?choose(k):NONE,a.ply,a.limit,a.depth,a.ms,a.ev,a.move);
  finished++;
  if(finished%50==0)fflush(logfile);
  if(finished%5000==0||finished==cnt)printf("engine %ld/%d\n",finished,cnt);
  LeaveCriticalSection(&lock);
 }
 return 0;
}
static U follow[MAXE];static int onlygaps;
static void find_gaps(void){
 onlygaps=1;
 char line[2048];FILE *f=openfile(PLUS "_vct71_pending.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  int k=atoi(line)-nodes;
  if(k>=0){CHECK(k<nj);follow[k]=1;}
 }
 done(f);
}
static void engine_batch(int nt,int mode,int limit){
 stage=mode;budget=limit;cnt=0;
 for(int k=0;k<(mode==2?nodes:nj);k++){
  if(mode==2){if(!start[k])continue;}
  else{
   if(onlygaps&&(!(fastok(k)||reuse[k])||!follow[k]))continue;
   if(fastok(k)||reuse[k]){
    if(mode!=1||!follow[k])continue;
   }
   if(mode==0){
    int idx=k-start[J[k].id]+1;
    if(limit==12000&&need[J[k].id]>=50&&idx%70!=0)continue;
   }
   if(mode==1&&(choose(k)==NONE||(in33(E[k].a[0])&&choose(k)==E[k].a[0].move)))continue;
  }
  if(limit>300000&&target(k)->mate&&!(mode==2&&previous_ok[k]))continue;
  if(tried[mode][k]>=budget||in33(*target(k)))continue;
  order[cnt++]=k;
 }
 printf("Rapfi mode=%d budget=%d count=%d\n",stage,budget,cnt);
 if(!cnt)return;
 cur=-1;finished=0;
 HANDLE th[21];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,worker,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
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
 CHECK(!fflush(logfile));int left=0,over=0;
 for(int i=0;i<cnt;i++){Analysis a=*target(order[i]);if(!in33(a))left++;if(bound_of(a)>33)over++;}
 printf("Not within 33: %d, of which over: %d\n",left,over);
}
static void engine_run(int argc,char **argv){
 reference();int nt=atoi(argv[2]);CHECK(nt>0&&nt<=18&&argc>=5&&argc%2==1);
 InitializeCriticalSection(&lock);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int i=0;i<nt;i++)launch(engines+i);
 logfile=openfile(PLUS "_engine.csv","a");CHECK(!fseek(logfile,0,SEEK_END));
 if(!ftell(logfile))fputs("stage,key,parent,white0,black0,ply,budget,depth,ms,ev,move0\n",logfile);
 for(int i=3;i<argc;i+=2){int mode=atoi(argv[i]),lim=atoi(argv[i+1]);CHECK(mode>=0&&mode<=2&&lim>=100);CHECK(mode!=1||atoi(argv[3])==1);engine_batch(nt,mode,lim);}
 done(logfile);
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
}
#include "local.h"
#include "audit.h"
int main(int argc,char **argv){
 setbuf(stdout,NULL);double t=seconds();load_inputs();
 const char *action=argc==1?"verify":argv[1];
 if(!strcmp(action,"fast"))fast_phase(0);
 else if(!strcmp(action,"verify"))verify(t);
 else{
  read_fast();count_needs();
  if(strcmp(action,"local"))load_local();
  resume();
  if(!strcmp(action,"local"))alternatives();
  else if(!strcmp(action,"gaps")){char *params[]={"expand71","engine","4","1","300000"};find_gaps();engine_run(5,params);readmoves(1);binary(0);rapfi_reports();}
  else if(!strcmp(action,"engine")&&argc>=5)engine_run(argc,argv);
  else if(!strcmp(action,"book")){
   makebook();readmoves(1);binary(1);binary(0);rapfi_reports();save_local();
  }else CHECK(0);
 }
 printf("Elapsed %.3fs\n",seconds()-t);return 0;
}
