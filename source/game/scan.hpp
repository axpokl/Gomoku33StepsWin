#pragma once
// One cancellable wall-clock budget for the whole board, never per point.
namespace panel {
constexpr UINT REPORT=WM_APP+2, COMPLETE=WM_APP+3;
struct Request{int square,limit;};
// Only symmetries that preserve every black and white stone may share work.
inline vector<int> framesOf(const State&s){
 vector<int> frames;
 for(int t=0;t<8;t++){
  int p=0;while(p<225&&s.board[p]==s.board[transform(t,p)])p++;
  if(p==225)frames.push_back(t);
 }
 return frames;
}
struct Session {
 HANDLE input=nullptr,output=nullptr,process=nullptr;
 string pending;
 bool start(){
  wchar_t root[4096];DWORD n=GetEnvironmentVariableW(L"GOMOKU_ROOT",root,4096);if(!n||n>=4096)return false;
  wstring dir=wstring(root)+L"\\AI\\Rapfi",exe=dir+L"\\pbrain-rapfi-windows-avx2.exe";
  SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};HANDLE ri,wo;
  if(!CreatePipe(&ri,&input,&sa,4096))return false;
  if(!CreatePipe(&output,&wo,&sa,4096)){CloseHandle(ri);return false;}
  SetHandleInformation(input,HANDLE_FLAG_INHERIT,0);SetHandleInformation(output,HANDLE_FLAG_INHERIT,0);
  STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
  si.hStdInput=ri;si.hStdOutput=si.hStdError=wo;PROCESS_INFORMATION pi{};
  BOOL ok=CreateProcessW(exe.c_str(),nullptr,nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,dir.c_str(),&si,&pi);
  CloseHandle(ri);CloseHandle(wo);if(!ok)return false;
  CloseHandle(pi.hThread);process=pi.hProcess;
  return send("START 15\nINFO rule 0\nINFO thread_num 1\nINFO timeout_turn 120\n");
 }
 ~Session(){
  if(process){
   if(WaitForSingleObject(process,0)==WAIT_TIMEOUT)TerminateProcess(process,0);
   WaitForSingleObject(process,20);CloseHandle(process);
  }
  if(input)CloseHandle(input);if(output)CloseHandle(output);
 }
 bool send(const string& s){
  DWORD n;return WriteFile(input,s.data(),DWORD(s.size()),&n,nullptr)&&n==s.size();
 }
 template<class F>bool line(string& s,F active){
  while(active()){
   size_t e=pending.find('\n');
   if(e!=string::npos){s=pending.substr(0,e);pending.erase(0,e+1);return s.rfind("ERROR",0)&&s.rfind("UNKNOWN",0);}
   DWORD n=0;
   if(!PeekNamedPipe(output,nullptr,0,nullptr,&n,nullptr))return false;
   if(!n){if(WaitForSingleObject(process,1)!=WAIT_TIMEOUT)return false;continue;}
   char buf[8192];DWORD count;
   if(!ReadFile(output,buf,min(n,DWORD(sizeof buf)),&count,nullptr)||!count)return false;
   pending.append(buf,count);if(pending.size()>131072)return false;
  }
  return false;
 }
};
atomic<unsigned> generation{0};
thread pending;
void stop(){++generation;if(pending.joinable())pending.join();}
struct Stats {int done=0,found=0;};
template<class F>Stats run(const State&s,const vector<Request>& jobs,Clock::time_point until,unsigned id,F report,bool freeBoard=false){
 atomic<int> next{0},finished{0},found{0};
 auto active=[&]{return generation==id&&Clock::now()<until;};
 const int workers=min(int(jobs.size()),jobs.size()>80?min(7,max(2,int(thread::hardware_concurrency())/2)):4);
 auto worker=[&]{
  Session e;string line;
  if(!active()||!e.start())return;
  do{if(!e.line(line,active))return;}while(line.rfind("OK",0));
  if(freeBoard){
   // Reserve part of the budget for communication, especially on open boards.
   int left=int(chrono::duration_cast<chrono::milliseconds>(until-Clock::now()).count());
   int turn=clamp((left*workers*3)/(4*int(jobs.size())),10,350);
   if(!active()||!e.send("INFO timeout_turn "+to_string(turn)+"\n"))return;
  }
  // Each job adds one stone, then Gomocup player 1 is the side to reply.
  const bool blackReply=(s.ply()%2)!=0;
  string board="INFO time_left 50000000\nBOARD\n";
  for(int i=0;i<s.ply();i++){
   int p=s.moves[i].at;
   board+=to_string(p%15)+","+to_string(p/15)+","+to_string(1+((i+s.ply()+1)&1))+"\n";
  }
  while(active()){
   int i=next++;if(i>=int(jobs.size()))return;auto j=jobs[i];int w=j.square;
   Sleep(1);if(!active()||!e.send("ABOUT\n"))return;
   do{if(!e.line(line,active))return;}while(line.find("name=")==string::npos);
   string request="INFO max_moves "+to_string(min(225,j.limit+1))+"\nINFO max_node "+to_string(jobs.size()>80?480:3200)+"\n"+board+
    to_string(w%15)+","+to_string(w/15)+",2\nDONE\n";
   if(!e.send(request))return;
   int m=-1,pv=-1,d=0,x,y;bool forReply=false;
   for(;;){
    if(!e.line(line,active))return;
    if(sscanf(line.c_str(),"%d,%d",&x,&y)==2){
     if(unsigned(x)>=15||unsigned(y)>=15)return;m=x+15*y;break;
    }
    if(line.rfind("MESSAGE depth ",0))continue;
    pv=-1;d=0;
    auto pos=line.find(" ev "),path=line.find(" pv ");
    if(pos==string::npos||path==string::npos||path+5>=line.size())continue;
    char sign=0,sep=0;int steps=0;
    if(sscanf(line.c_str()+pos+4,"%cM%d%c",&sign,&steps,&sep)!=3||sep!=' ')continue;
    if((sign!='+'&&sign!='-')||steps<1||steps>225)continue;
    forReply=sign=='+';
    if((steps%2==1)!=forReply)continue;
    d=steps;
    x=tolower((unsigned char)line[path+4])-'a';y=atoi(line.c_str()+path+5)-1;
    if(unsigned(x)<15&&unsigned(y)<15)pv=x+15*y;
   }
   if(m==w||s.board[m]||!active())return;
   finished++;
   int total=s.ply()+1+d;
   // +M is a win for the reply side. -M is a win for the just-played side.
   const bool blackWins=forReply==blackReply;
   if(m==pv&&d>0&&total<=225&&total<j.limit&&
      (freeBoard?(blackReply||blackWins):(blackWins&&total<=33))){
    found++;report(w,m,total);
   }
  }
 };
 timeBeginPeriod(1);
 vector<thread> pool;
 for(int k=0;k<workers;k++)pool.emplace_back(worker);
 for(auto&t:pool)t.join();
 timeEndPeriod(1);
 return {finished,found};
}
Clock::time_point deadline(Clock::time_point start,int ms){
 // Reserve time for process teardown and the final window message.
 return start+chrono::milliseconds(ms-min(ms/10,150));
}
void launch(HWND target,State s,vector<Request> jobs,Clock::time_point start,int ms){
 auto until=deadline(start,ms);
 if(jobs.empty()||Clock::now()>=until)return;
 unsigned id=generation;
 pending=thread([=]{
  auto stats=run(s,jobs,until,id,[&](int w,int m,int n){
   if(generation==id)PostMessageW(target,REPORT,id,w|(m<<8)|(n<<16));
  });
  if(generation==id)PostMessageW(target,COMPLETE,id,stats.done|(stats.found<<16));
 });
}
}
