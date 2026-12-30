// Test the actual stone on every legal white 2 with the two PASS black 3s.
// After D4 expansion these are the four neighbours on the diagonals.
#include "../v123/trial.hpp"
const string resultsDir="map/v127/";
void recover(){
 auto r=read("v87.csv").at(0);
 ofstream csv(resultsDir+"real.csv");
 csv<<"white2,source,previous_goal,black3,task\n";
 set<int> reply;
 for(int w:{z("h4"),z("e5")}){
  require(r.link[w]&&r.cap[w]==21);
  for(int t=0;t<8;t++)reply.insert(transform(t,r.move[w]));
 }
 require(reply.size()==4);
 for(int w=0;w<225;++w)if(w!=112)for(int b:reply)if(w!=b){
  Board p{};p[112]=1;addTask(p,0,w,b,3,21,21);p[w]=8;p[b]=1;
  csv<<pt(w)<<","<<(r.link[w]?"wl":"outer")<<","<<int(r.cap[w])<<","<<pt(b)<<","<<known.at(canonical(p))<<"\n";
 }
 require(incoming==892&&csv);
 printf("real=%d unique=%zu\n",incoming,worklist.size());
}
#define ROUTES_CHECK
#define main engine_main
#include "../v123/rapfi.cpp"
#undef main


int main(int argc,char**argv){
 setbuf(stdout,nullptr);recover();result.resize(worklist.size());readResults();
 if(argc==2&&string(argv[1])=="--check")return 0;
 auto old=read("v87.csv").at(0);
 auto orbit=[](int v){int b=225;for(int t=0;t<8;t++)b=min(b,transform(t,v));return b;};
 group=CreateJobObjectA(nullptr,nullptr);require(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};info.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 require(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&info,sizeof info));
 int nt=18;timeBeginPeriod(1);
 for(int i=0;i<nt;i++){launch(engines+i);prefer_rapfi84(engines[i].process,i,nt);}
 set<int> already;
 for(int pass=0;pass<3;pass++){
  set<int> met;map<int,pair<int,int>> selected;
  for(int k=0;k<worklist.size();k++){
   auto&t=worklist[k];auto&r=result[k];int v=orbit(t.w);
   if(r.total&&r.total<=21)met.insert(v);
   if(already.count(k))continue;
   int dx=t.m%15-t.w%15,dy=t.m/15-t.w/15;
   int score=(dx*dx+dy*dy)*3+r.depth*2+(old.move[t.w]==t.m?20:0);
   if(!selected.count(v)||score>selected[v].first)selected[v]={score,k};
  }
  jobs.clear();done=passed=ended=cursor=0;
  for(auto&v:selected)if(!met.count(v.first)){jobs.push_back(v.second.second);already.insert(v.second.second);}
  if(jobs.empty())break;
  orientation=pass==0?2:pass==1?4:1;extraDepth=pass==1?2:0;budget=pass==0?36000000:25000000;
  printf("pass=%d per_task=%d unresolved_classes=%d selected=%zu\n",pass,budget,35-int(met.size()),jobs.size());
  vector<thread> ts;for(int i=0;i<nt;i++)ts.emplace_back(run,i);
  while(ended<nt){Sleep(10);for(int i=0;i<nt;i++)if(waiting[i]&&waiting[i]++>=2){DWORD n;WriteFile(engines[i].pipe,"ABOUT\n",6,&n,NULL);}}
  for(auto&t:ts)t.join();
  save();
 }
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);timeEndPeriod(1);readResults();
}
