#if defined(ROUTES_CHECK)
// recover.cpp defines its own input and results directory
#elif defined(OUTER_CHECK)
#include "gains.cpp"
#ifdef SWAP_CHECK
const string resultsDir=dest+"swap_";
#else
const string resultsDir=dest+"outer_";
#endif
#else
#include "trial.hpp"
const string resultsDir=dest;
#endif
#include <mmsystem.h>
#include "../v84/cores.h"
#define CHECK require
static HANDLE group;
static int hard=0;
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


atomic<int> cursor{0},done{0},passed{0},ended{0},waiting[20];
struct Res{int total=0,depth=0,move=-1;string ev;};
vector<Res> result;
vector<int> jobs;
int budget;
int orientation=0,extraDepth=0,sweep=-1;
void run(int i){
 auto&e=engines[i];char b[16384];
 for(;;){
  int j=cursor++;if(j>=int(jobs.size()))break;
  int k=jobs[j];auto&t=worklist[k];
  int orientation=sweep<0?::orientation:j%8,extraDepth=sweep<0?::extraDepth:array<int,8>{0,1,0,2,0,1,0,4}[j];
  Sleep(1);fputs("ABOUT\n",e.in);require(!fflush(e.in));waiting[i]=1;
  do{require(fgets(b,sizeof b,e.out));}while(!strstr(b,"name="));waiting[i]=0;
  fprintf(e.in,"INFO max_moves %d\nINFO max_node %d\nINFO time_left 50000000\nBOARD\n",min(225,t.limit+extraDepth),budget);
  int next[2]={};
  for(int n=0;n<t.d;n++){
   auto&z=next[n%2];while(z<225&&t.pos[z]!=(n%2?8:1))z++;
   require(z<225);int pos=transform(orientation,z);fprintf(e.in,"%d,%d,%d\n",pos%15,pos/15,n%2?1:2);z++;
  }
  fputs("DONE\n",e.in);require(!fflush(e.in));
  int d=0,m=-1,pv=-1;char score[32]="?";
  for(;;){
   require(fgets(b,sizeof b,e.out)&&strncmp(b,"ERROR",5)&&strncmp(b,"UNKNOWN",7));
   int x,y;
   if(sscanf(b,"%d,%d",&x,&y)==2){require(unsigned(x)<15&&unsigned(y)<15);m=x+15*y;break;}
   if(sscanf(b,"MESSAGE depth %d",&d)!=1)continue;
   char*v=strstr(b," ev "),*p=strstr(b," pv ");pv=-1;strcpy(score,"?");if(!v)continue;
   require(sscanf(v+4,"%31s",score)==1);pv=-1;
   if(p&&isalpha(p[4])&&isdigit(p[5]))pv=tolower(p[4])-'a'+15*(atoi(p+5)-1);
  }
  int n=0,total=0;
  char tail;
  if(pv==m&&sscanf(score,"-M%d%c",&n,&tail)==1&&n>=2&&n%2==0&&t.d+n<=225)total=t.d+n;
  int actual=0;while(actual<225&&transform(orientation,actual)!=m)actual++;
  require(actual<225&&!t.pos[actual]);m=actual;
  if(extraDepth||orientation)printf("task=%d frame=%d max=%d budget=%d ev=%s returned=%d target=%d\n",k,orientation,min(225,t.limit+extraDepth),budget,score,total,t.limit);
  if(total&&total<=t.limit)passed++;
  if((total&&(!result[k].total||total<result[k].total))||!result[k].total)result[k]={total,d,m,score};
  done++;
 }
 ended++;
}
void save(){
 ofstream out(resultsDir+"rapfi.csv"),bad(resultsDir+"rapfi_pending.csv");
 int ok=0,terminal=0,late=0,white=0;string header="task,id,white,black,ply,limit,white2_limit,ev,rapfi_total,response,depth,within\n";
 out<<header;bad<<header;
 for(int i=0;i<int(worklist.size());i++){
  auto&t=worklist[i];auto&r=result[i];bool pass=t.terminal||(r.total&&r.total<=t.limit);
  if(t.terminal)terminal++;else ok+=pass;
  late+=pass&&(t.terminal?t.d:r.total)>t.goal;white+=r.ev.substr(0,2)=="+M";
  for(auto f:{&out,&bad})if(f==&out||!pass)*f<<i<<","<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.d<<","<<t.limit<<","<<t.goal<<","<<(t.terminal?"five":r.ev)<<","<<r.total<<","<<(r.move<0?"":pt(r.move))<<","<<r.depth<<","<<pass<<"\n";
 }
 require(out&&bad);
 printf("rapfi=%d completed_five=%d unresolved=%d white_mate=%d over_white2=%d\n",ok,terminal,int(result.size())-ok-terminal,white,late);
}
int readResults(){
 ifstream in(resultsDir+"rapfi.csv");string line;require(getline(in,line));
 int left=0,i=0,won5=0;long long edges=0;
 while(getline(in,line)){
  auto fields=split(line);auto&t=worklist.at(i);
  require(fields.size()==12&&stoi(fields[0])==i&&stoi(fields[1])==t.id&&z(fields[2])==t.w&&z(fields[3])==t.m);
  require(stoi(fields[4])==t.d&&stoi(fields[5])==t.limit&&stoi(fields[6])==t.goal&&t.limit<=t.goal);
  int d=stoi(fields[8]);bool ok=stoi(fields[11])==1;
  if(t.terminal){require(fields[7]=="five"&&ok&&d==0);won5++;}
  else if(ok){
   int response=z(fields[9]);require(!t.pos[response]);
   require(d>t.d&&d%2&&d<=t.limit&&fields[7]=="-M"+to_string(d-t.d));
   result[i]={d,stoi(fields[10]),response,fields[7]};
  }else{
   left++;result[i]={0,stoi(fields[10]),fields[9].empty()?-1:z(fields[9]),fields[7]};
  }
  i++;
 }
 require(i==int(worklist.size()));
 printf("audited=%d terminal=%d rapfi_pass=%d pending=%d\n",i,won5,i-won5-left,left);
 return left;
}
int main(int argc,char**argv){
 setbuf(stdout,nullptr);
#if defined(ROUTES_CHECK)
 recover();
#elif defined(OUTER_CHECK)
 prepareOuter();
#else
 loadTrial();
#endif
 result.resize(worklist.size());
 bool resume=argc>1&&string(argv[1])=="--resume";
 if(resume||(argc>1&&string(argv[1])=="--check")){
  int todo=readResults();if(!todo||!resume)return todo?3:0;
 }
 timeBeginPeriod(1);
 group=CreateJobObjectA(nullptr,nullptr);require(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};info.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 require(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&info,sizeof info));
 int nt=18;
 if(resume){
  int n=0;for(int i=0;i<int(result.size());i++)n+=!result[i].total&&!worklist[i].terminal;
  nt=min(n,nt);
 }
#ifdef ROUTES_CHECK
 if(resume&&nt==1){
  for(int i=0;i<int(result.size());i++)if(!result[i].total&&!worklist[i].terminal)sweep=i;
  nt=8;for(int i=1;i<nt;i++){Task tmp=worklist.at(sweep);worklist.push_back(tmp);result.emplace_back();}
 }
#endif
 for(int i=0;i<nt;i++){launch(engines+i);prefer_rapfi84(engines[i].process,i,nt);}
 for(int pass=0;pass<13;pass++){
  int b=pass<5?array<int,5>{1500,20000,160000,800000,4000000}[pass]:pass==5?300000:pass<10?1500000:8000000;
  orientation=pass<5?0:(pass-4)%8;extraDepth=pass<5?0:pass%3==0?225:pass%3==1?4:2;
  if(pass==12){extraDepth=1;orientation=1;b=300000;}
  if(resume&&pass<5)continue;
#ifdef ROUTES_CHECK
  if(pass==4&&!resume)break;
  if(resume){if(pass>=7)break;orientation=pass==5?5:7;extraDepth=pass==5?0:1;b=pass==5?7000000:14000000;} // Queue long retries separately.
#endif
  budget=sweep>=0?32000000:b;jobs.clear();done=passed=ended=cursor=0;
  for(int k=0;k<int(result.size());k++)if(!worklist[k].terminal&&(!result[k].total||result[k].total>worklist[k].limit))jobs.push_back(k);
  if(jobs.empty())break;
  printf("start=%d tasks=%zu\n",budget,jobs.size());vector<thread> ts;for(int i=0;i<nt;i++)ts.emplace_back(run,i);
  int steps=0;
  while(ended<nt){Sleep(10);for(int i=0;i<nt;i++)if(waiting[i]&&waiting[i]++>=2){DWORD n;WriteFile(engines[i].pipe,"ABOUT\n",6,&n,NULL);}
   if(++steps%1000==0)printf("done=%d passed=%d\n",int(done),int(passed));}
  for(auto&t:ts)t.join();
  if(sweep>=0){
   for(int k:jobs)if(result[k].total>0&&result[k].total<=worklist[k].limit&&(!result[sweep].total||result[sweep].total>result[k].total))result[sweep]=result[k];
   result.resize(result.size()-nt+1);worklist.resize(result.size());save();break;
  }
  save();
 }
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);timeEndPeriod(1);
 return readResults()?3:0;
}






