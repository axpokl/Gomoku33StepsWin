#define __USE_MINGW_ANSI_STDIO 0
/* Windows / MinGW. Run from the project root. Read-only inputs: wl.csv and *_vct.csv.
   Only explicit Rapfi mate scores count. The move is in wl.csv's orientation. */
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <io.h>
#include <fcntl.h>
#define CAP 3400000
#define FILE_NAME "map/v65-v68/wl_rapfi.csv"
#define HEADER "source_index,ply,turn,board_tag,node_limit,depth,ev,move,winner,plies,total,within_33\n"
#define CHECK(q) do { if(!(q)){printf("Failed at %d: %s (win32=%lu)\n",__LINE__,#q,GetLastError());exit(2);} } while(0)
#define F "wl_h8_blackleaf_fast_few"
static const char *books[]={F "_sym_same",F "_sym",F,"wl_h8_blackleaf_fast","wl_h8_blackleaf","wl_h8","wl"};
typedef struct {
 unsigned char *moves;
 uint64_t tag;
 int ply,limit,depth,mate,move; /* positive mate = black wins, negative = white wins */
 int local,focus_id;
 char ev[20];
} Pos;
static Pos *db;
static int *order,n,ends[7],*jobs,count,limit,threads,hard,fast;
static volatile LONG cursor,done;
static FILE *logfile;
static CRITICAL_SECTION lock;
static DWORD started;
typedef struct {FILE *in,*out;HANDLE process;int budget;volatile LONG waiting;HANDLE pipe;} Engine;
static Engine engines[21];
static HANDLE group;
static char turn(const Pos *p){return p->ply%2?'W':'B';}
static int ok(const Pos *p){return p->mate>0 && p->ply+p->mate<=33;}
static void coord(int m,char *s){sprintf(s,"%c%d",'a'+m%15,1+m/15);}
static void load(void){
 db=calloc(CAP,sizeof(*db));order=malloc(CAP*sizeof(int));jobs=malloc(CAP*sizeof(int));
 CHECK(db&&order&&jobs);
 char line[4096]; int raw,id,ply,pass,within,bound;char who,status[20];
 for(int i=0;i<7;i++){
  char path[180];sprintf(path,"map/%s/%s_vct.csv",i<5?"v65-v68":"original",books[i]);FILE *f=fopen(path,"r");CHECK(f&&fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(sscanf(line,"%d,%d,%d,%c,%d,%19[^,],%*d,%d,%d",&id,&raw,&ply,&who,&pass,status,&bound,&within)==8);
   CHECK(raw>=0&&raw<CAP&&ply>0&&ply<225&&who==(ply%2?'B':'W')&&within==(pass&&bound<=33));
   if(within || (pass&&ply>=33))continue;
   Pos *p=db+raw;
   if(!p->ply){p->ply=ply;p->local=bound;order[n++]=raw;}else CHECK(p->ply==ply&&p->local==bound);
  }
  CHECK(feof(f));fclose(f);ends[i]=n;
 }
 FILE *f=fopen("map/original/wl.csv","r");CHECK(f&&fgets(line,sizeof line,f));int found=0;
 while(fgets(line,sizeof line,f)){
  raw=atoi(line);CHECK(raw>=0&&raw<CAP);Pos *p=db+raw;if(!p->ply)continue;
  char *s=strstr(line,"f-15-15-");CHECK(s&&!p->moves);s+=8;
  p->moves=malloc(p->ply);CHECK(p->moves);unsigned char used[225]={0};
  for(int k=0;k<2;k++){
   int i=k;
   while(*s!='-'){
    int x=*s++-'a',y=0;CHECK(isdigit((unsigned char)*s));
    while(isdigit((unsigned char)*s))y=y*10+*s++-'0';
    int m=(y-1)*15+x;CHECK(x>=0&&x<15&&y>=1&&y<=15&&i<p->ply&&!used[m]);
    used[m]=1;p->moves[i]=m;i+=2;
   }
   CHECK(i>=p->ply);s++;
  }
  CHECK(used[112]&&toupper(*s)==turn(p));
  p->tag=14695981039346656037ULL;
  for(int i=0;i<p->ply;i++)p->tag=(p->tag^p->moves[i])*1099511628211ULL;
  found++;
 }
 CHECK(feof(f)&&found==n);fclose(f);
 printf("Targets %d | focus %d | fast %d | blackleaf %d | H8 %d\n",n,ends[0],ends[3],ends[4],ends[5]);
}
static int parse_mate(Pos *p,const char *ev){
 if((ev[0]!='+'&&ev[0]!='-')||ev[1]!='M')return 0;
 char *end;int d=strtol(ev+2,&end,10);
 CHECK(!*end&&d>0&&d+p->ply<=225&&((d%2==1)==(ev[0]=='+')));
 return (p->ply%2)==(ev[0]=='-')?d:-d;
}
static void save(FILE *f,int raw){
 Pos *p=db+raw;char mv[8];coord(p->move,mv);
 CHECK(fprintf(f,"%d,%d,%c,%08x%08x,%d,%d,%s,%s,%c,%d,%d,%d\n",raw,p->ply,turn(p),(unsigned)(p->tag>>32),(unsigned)p->tag,p->limit,p->depth,p->ev,mv,p->mate?(p->mate>0?'B':'W'):'?',abs(p->mate),p->mate?p->ply+abs(p->mate):0,ok(p))>0);
}
static void resume_from(const char *input){
 FILE *f=fopen(input,"r");if(!f){CHECK(GetFileAttributesA(input)==INVALID_FILE_ATTRIBUTES);return;}
 char s[512],ev[20],col,x;int raw,ply,lim,dep,y;char tag[17];
 CHECK(fgets(s,sizeof s,f)&&!strcmp(s,HEADER));
 while(fgets(s,sizeof s,f)){
  if(!strchr(s,10)){CHECK(feof(f));break;}
  CHECK(sscanf(s,"%d,%d,%c,%16[0-9a-f],%d,%d,%19[^,],%c%d",&raw,&ply,&col,tag,&lim,&dep,ev,&x,&y)==9);
  CHECK(raw>=0&&raw<CAP);Pos *p=db+raw;
  CHECK(p->ply==ply&&p->tag==strtoull(tag,NULL,16)&&turn(p)==col&&x>='a'&&x<='o'&&y>=1&&y<=15);
  int result=parse_mate(p,ev);
  CHECK(!(p->mate&&result&&((result>0)!=(p->mate>0))));
  if(p->mate&&(!result||abs(result)>abs(p->mate)))continue;
  p->move=x-'a'+15*(y-1);CHECK(!memchr(p->moves,p->move,p->ply));
  p->limit=lim;p->depth=dep;strcpy(p->ev,ev);p->mate=parse_mate(p,ev);
 }
 CHECK(feof(f));fclose(f);
}
#define DETAIL "map/v65-v68/wl_rapfi_deep.tmp"
static void resume(void){resume_from(FILE_NAME);resume_from(DETAIL);}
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
static void solve(Engine *e,int raw){
 Pos *p=db+raw;char line[8192],ev[20]="";int dep=0,m=-1;
 /* Rapfi may still set thinking=true just after printing its move.
    Require an explicit response to ABOUT before sending another position. */
 fputs("STOP\nABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(line,sizeof line,e->out));}while(!strstr(line,"name="));
 InterlockedExchange(&e->waiting,0);
 if(e->budget!=limit){
  fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",limit);e->budget=limit;
 }
 fputs("BOARD\n",e->in);
 for(int i=0;i<p->ply;i++){
  int a=p->moves[i];fprintf(e->in,"%d,%d,%d\n",a%15,a/15,(i&1)==(p->ply&1)?1:2);
 }
 CHECK(fputs("DONE\n",e->in)>=0&&!fflush(e->in));
 while(1){
  if(!fgets(line,sizeof line,e->out)||!strncmp(line,"ERROR",5)||!strncmp(line,"UNKNOWN",7)){
   printf("protocol error on %d: %s\n",raw,feof(e->out)?"EOF":line);exit(7);
  }
  int x,y;
  if(sscanf(line,"%d,%d",&x,&y)==2){
   CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(!memchr(p->moves,m,p->ply));break;
  }
  char *t=strstr(line," ev ");
  if(t&&sscanf(line,"MESSAGE depth %d",&dep)==1)CHECK(sscanf(t," ev %19s",ev)==1);
 }
 if(!ev[0])strcpy(ev,"NA");
 int d=parse_mate(p,ev);
 if(p->mate&&d&&((p->mate>0)!=(d>0))){printf("Inconsistent mate on %d\n",raw);exit(4);}
 if(!p->mate || (d && abs(d)<abs(p->mate))){
  strcpy(p->ev,ev);p->depth=dep;p->mate=d;p->move=m;p->limit=limit;
 }
}
static unsigned __stdcall worker(void *arg){
 Engine *e=arg;
 for(;;){
  int k=InterlockedIncrement(&cursor);if(k>=count)break;
  int raw=jobs[k];CHECK(k>=0 && raw>0 && raw<CAP);solve(e,raw);
  EnterCriticalSection(&lock);save(logfile,raw);done++;
  if(count<500||done%50==0)CHECK(!fflush(logfile));
  if(done%(count>20000?20000:count<100?10:500)==0||done==count)
   printf("  %ld/%d %.1fs\n",done,count,(GetTickCount()-started)/1000.);
  LeaveCriticalSection(&lock);
 }
 return 0;
}
static void batch(int stage,int budget){
 count=0;limit=budget;cursor=-1;done=0;
 for(int i=0;i<ends[stage>6?6:stage];i++){
  int raw=order[i];Pos *p=db+raw;
  if((hard||fast) && p->mate)continue;
  if(stage==7&&strcmp(p->ev,"NA"))continue;
  if(p->limit>=limit || ok(p) || (p->mate && p->ply>=33))continue;
  jobs[count++]=raw;
 }
 if(!count)return;
 printf("Stage %s nodes/position=%d jobs=%d\n",stage==7?"no_score":books[stage],limit,count);started=GetTickCount();
 HANDLE th[21];
 for(int i=0;i<threads;i++){
  th[i]=(HANDLE)_beginthreadex(NULL,0,worker,engines+i,0,NULL);CHECK(th[i]);
 }
 while(1){
  DWORD code=WaitForMultipleObjects(threads,th,TRUE,100);
  if(code==WAIT_OBJECT_0)break;
  CHECK(code==WAIT_TIMEOUT);
  for(int i=0;i<threads;i++){
   Engine *e=engines+i;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;
    CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
 }
 for(int i=0;i<threads;i++)CloseHandle(th[i]);
 CHECK(!fflush(logfile));
 int black=0,within=0,white=0;
 for(int i=0;i<ends[stage>6?6:stage];i++){Pos *p=db+order[i];black+=p->mate>0;within+=ok(p);white+=p->mate<0;}
 printf("  cumulative: B=%d B33=%d W=%d\n",black,within,white);
}
/* Translate Rapfi's source-board coordinate to the compressed CSV view. */
static int transform(int m,int t){
 int x=t&1?m/15:m%15,y=t&1?m%15:m/15;
 return (t&2?14-x:x)+15*(t&4?14-y:y);
}
static int focus_view(Pos *p,const char *b,const char *w){
 unsigned char board[225]={0};int k=0;
 for(int color=0;color<2;color++){
  const char *s=color?w:b;
  while(*s){
   int x=*s++-'a',y=0;while(isdigit((unsigned char)*s))y=y*10+*s++-'0';
   int m=(y-1)*15+x;CHECK(x>=0&&x<15&&y>=1&&y<=15&&!board[m]);
   board[m]=color+1;k++;
  }
 }
 CHECK(k==p->ply);
 for(int t=0;t<8;t++){
  int i=0;for(;i<k;i++)if(board[transform(p->moves[i],t)]!=(i%2)+1)break;
  if(i==k)return t;
 }
 CHECK(0);return -1;
}
/* Output actual paths still lacking a 33-ply bound, with a legal white reply
   expressed in each path's own orientation (not the database orientation). */
static void pending_paths(void){
 FILE *f=fopen("map/v65-v68/" F "_paths.csv","r"),*out=fopen("map/v65-v68/" F "_rapfi_pending.csv","w");
 CHECK(f&&out);
 char line[4096],path[1024];CHECK(fgets(line,sizeof line,f));
 fputs("id,same_id,source_index,ply,path,white_move,ev,best_total,result\n",out);
 int count=0;
 while(fgets(line,sizeof line,f)){
  int id,raw,ply,leaf;
  CHECK(sscanf(line,"%d,%d,%1023[^,],%d,%*d,%d",&id,&raw,path,&ply,&leaf)==5&&raw>=0&&raw<CAP);
  Pos *p=db+raw;
  if(!leaf||!p->ply||ok(p))continue;
  if(!p->focus_id)continue;
  CHECK(p->ply==ply&&p->focus_id>0&&turn(p)=='W');
  char b[800]="",w[800]="",mv[8]="",copy[1024];int i=0;
  strcpy(copy,path);
  for(char *s=strtok(copy," ");s;s=strtok(NULL," ")){
   CHECK(strlen(s)<=3&&i<ply);strcat((i++&1)?w:b,s);
  }
  CHECK(i==ply);
  int t=focus_view(p,b,w);
  if(p->limit)coord(transform(p->move,t),mv);
  int best=p->local;
  if(p->mate>0&&(!best||ply+p->mate<best))best=ply+p->mate;
  const char *status=p->mate<0?(best?"CONFLICT":"WHITE"):best?"BLACK_OVER_33":p->limit?"UNRESOLVED":"PENDING";
  CHECK(fprintf(out,"%d,%d,%d,%d,%s,%s,%s,%d,%s\n",id,p->focus_id,raw,ply,path,mv,p->ev,best,status)>0);
  count++;
 }
 CHECK(feof(f)&&!fclose(f)&&!fclose(out));printf("Pending paths: %d\n",count);
}
static void report(void){
 FILE *sum=fopen("map/v65-v68/wl_rapfi_summary.csv","w");
 FILE *focus=fopen("map/v65-v68/" F "_sym_same_rapfi.csv","w");
 FILE *sm=fopen("map/v65-v68/" F "_sym_same.csv","r");
 CHECK(sum&&focus&&sm);
 fputs("book,leaves,vct_passed,vct_33,rapfi_checked,new_black_wins,new_within_33,black_wins,win_pct,within_33,within_33_pct,white_wins,unresolved,black_over_33,not_checked,conflict,no_score\n",sum);
 fputs("id,source_index,ply,local_status,local_total,node_limit,ev,move,winner,rapfi_plies,rapfi_total,best_total,within_33,result\n",focus);
 char line[20000];CHECK(fgets(line,sizeof line,sm));
 int ft=-1;
 for(int i=0;i<7;i++){
  int leaves=0,local=0,local33=0,tested=0,added=0,added33=0,black=0,black33=0,white=0,missing=0,unknown=0,conflict=0,na=0;
  char path[150];sprintf(path,"map/%s/%s_vct.csv",i<5?"v65-v68":"original",books[i]);
  FILE *f=fopen(path,"r");CHECK(f&&fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   int id,raw,ply,pass,within,bound;char status[20],who;
   CHECK(sscanf(line,"%d,%d,%d,%c,%d,%19[^,],%*d,%d,%d",&id,&raw,&ply,&who,&pass,status,&bound,&within)==8);
   Pos *p=db+raw;int needed=!within&&(!pass||ply<33);
   int has=needed&&p->limit;int d=has?p->mate:0;
   int refuted=!strcmp(status,"REFUTED");
   int bad=(pass&&d<0)||(refuted&&d>0);
   int won=!bad&&(pass||d>0),lost=!bad&&(refuted||d<0);
   int best=bound;if(d>0&&(!best||best>ply+d))best=ply+d;
   int by33=won&&best<=33;
   leaves++;local+=pass;local33+=within;tested+=has;added+=won&&!pass;added33+=by33&&!within;
   black+=won;black33+=by33;white+=lost;unknown+=!won&&!lost&&!bad;conflict+=bad;
   missing+=needed&&!has;na+=has&&!strcmp(p->ev,"NA");
   if(i)continue;
   char move[8]="",b[800],w[800];int raw2,k,children;
   do{
    CHECK(fgets(line,sizeof line,sm));
    CHECK(sscanf(line,"%d,%d,%d",&ft,&raw2,&k)==3);
   }while(ft<id);
   CHECK(ft==id&&raw2==raw&&ply==k);
   CHECK(sscanf(line,"%*d,%*d,%*d,%799[^,],%799[^,],%*d,%*d,%d",b,w,&children)==3&&!children);
   p->focus_id=id;
   if(has)coord(transform(p->move,focus_view(p,b,w)),move);
   const char *verdict=bad?"CONFLICT":lost?"WHITE":by33?(within?"LOCAL_33":"RAPFI_33"):won?"BLACK_OVER_33":has?"UNRESOLVED":"PENDING";
   fprintf(focus,"%d,%d,%d,%s,%d,%d,%s,%s,%c,%d,%d,%d,%d,%s\n",id,raw,ply,status,bound,has?p->limit:0,has?p->ev:"",move,won?'B':lost?'W':'?',abs(d),d?ply+abs(d):0,best,by33,verdict);
  }
  CHECK(feof(f));fclose(f);
  CHECK(black+white+unknown+conflict==leaves);
  printf("%s black %d/%d within33 %d white %d unresolved %d missing %d conflicts %d NA %d\n",books[i],black,leaves,black33,white,unknown,missing,conflict,na);
  CHECK(fprintf(sum,"%s,%d,%d,%d,%d,%d,%d,%d,%.4f,%d,%.4f,%d,%d,%d,%d,%d,%d\n",books[i],leaves,local,local33,tested,added,added33,black,100.*black/leaves,black33,100.*black33/leaves,white,unknown,black-black33,missing,conflict,na)>0);
 }
 CHECK(!fclose(sum)&&!fclose(focus)&&!fclose(sm));pending_paths();
}

static void compact(void){
 FILE *out=fopen(FILE_NAME ".tmp","w");CHECK(out);fputs(HEADER,out);
 for(int i=0;i<n;i++)if(db[order[i]].limit)save(out,order[i]);
 CHECK(!fclose(out)&&MoveFileExA(FILE_NAME ".tmp",FILE_NAME,MOVEFILE_REPLACE_EXISTING));
}
int main(int argc,char **argv){
 SetErrorMode(SEM_NOGPFAULTERRORBOX);setbuf(stdout,NULL);
 if(argc==1){
  puts("supplement.exe report\nsupplement.exe THREADS STAGE MAX_NODE [STAGE MAX_NODE ...]\nStages 0..6: same, sym, few, fast, blackleaf, h8, wl. 7: retry missing scores.");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"report")){load();resume();report();return 0;}
 hard=argc==4&&!strcmp(argv[2],"hard");
 fast=argc==4&&!strcmp(argv[2],"fast");
 int separate=fast||hard||(argc==4&&!strcmp(argv[2],"focus"));
 CHECK(argc>=4&&argc%2==0);threads=atoi(argv[1]);CHECK(threads>=1&&threads<=20);
 load();resume();
 InitializeCriticalSection(&lock);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int i=0;i<threads;i++)launch(engines+i);
 if(!separate)compact();
 logfile=fopen(separate?DETAIL:FILE_NAME,"a");CHECK(logfile);
 if(separate){CHECK(!fseek(logfile,0,SEEK_END));if(!ftell(logfile))fputs(HEADER,logfile);}
 for(int i=2;i<argc;i+=2){
  CHECK(separate||(strlen(argv[i])==1&&isdigit((unsigned char)argv[i][0])));
  int stage=fast?3:atoi(argv[i]),budget=atoi(argv[i+1]);CHECK(stage>=0&&stage<=7&&budget>=100&&budget<=100000000);
  batch(stage,budget);
 }
 CHECK(!fclose(logfile));
 for(int i=0;i<threads;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<threads;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
 if(!separate){
  compact();report();
  /* Separate searches append improvements. Once safely merged they are redundant. */
  if(GetFileAttributesA(DETAIL)!=INVALID_FILE_ATTRIBUTES)CHECK(DeleteFileA(DETAIL));
 }
 return 0;
}

