#pragma once
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <stdexcept>
#include <numeric>
#include <random>
#include <sstream>
#include <fstream>
#undef NOMINMAX
namespace tactics {
#define main batch_main
#include "../v117/solve.cpp"
#undef main
}
#undef OK
using namespace std;
using Byte=unsigned char;
using Clock=chrono::steady_clock;
void require(bool ok){if(!ok)throw runtime_error("invalid position or book");}
int transform(int t,int z){
 int x=z%15,y=z/15;if(t&1)swap(x,y);
 return (t&2?14-x:x)+15*(t&4?14-y:y);
}
wstring coordName(int m){return m<0?L"—":wstring(1,L'A'+m%15)+to_wstring(1+m/15);}
struct Page {
 int move[225]{},link[225]{},rank[225]{},freq[225]{};
 Byte cap[225]{};
};
struct Book {
 vector<int> entries;
 vector<Byte> data;
 int integer(int& off){
  require(off>=0&&off+4<=(int)data.size());int v;memcpy(&v,data.data()+off,4);off+=4;return v;
 }
 void open(){
  ifstream file("map/v121/game.book",ios::binary|ios::ate);
  require(file.good()&&file.tellg()>8&&file.tellg()<100000000);
  data.resize(file.tellg());file.seekg(0);require(bool(file.read((char*)data.data(),data.size())));
  require(!memcmp(data.data(),"G33PLAY2",8));
  int i=0,off=8;entries.resize(3000000);
  while(off<int(data.size())){
   int id=integer(off),len=integer(off);
   require(id>=0&&id<int(entries.size())&&!entries[id]&&len>=5&&len<=2048);
   entries[id]=off;off+=len;i++;
  }
  require(off==int(data.size())&&i==515530);
 }
 Page page(int id){
  int off=entries.at(id);require(off>=16);Page p;
  int first=data.at(off++),base=data.at(off++);require(first<225&&base<=33);
  fill_n(p.move,225,first);fill_n(p.cap,225,base);
  auto pairs=[&](auto*a,bool wide){
   int n=data.at(off++);
   while(n--){int w=data.at(off++);require(w<225);a[w]=wide?integer(off):data.at(off++);}
  };
  pairs(p.move,false);pairs(p.cap,false);pairs(p.link,true);
  for(int z=0;z<225;z++)require(p.move[z]<225&&p.cap[z]<=33);
  vector<int> order;
  for(int w=0;w<225;w++)if(p.cap[w]&&!p.freq[p.move[w]]++)order.push_back(p.move[w]);
  sort(order.begin(),order.end(),[&](int a,int b){
   if(p.freq[a]!=p.freq[b])return p.freq[a]>p.freq[b];
   if((a==first)!=(b==first))return a==first;
   return a<b;
  });
  for(int i=0;i<int(order.size());i++)p.rank[order[i]]=1+i;
  return p;
 }

} book;
auto solver=make_unique<tactics::Engine>();
// Set by a book which ships a verified single-search order per entry.
inline int (*bookSearchOrder)(int,int)=nullptr;
using Trace=vector<Byte>;
size_t skipBranch(const Trace& a,size_t i){
 int n=a.at(i++);while(n--)i=skipBranch(a,i+2);return i;
}
struct Move {
 int at=-1,cap=0,rank=0,kind=0;
};
struct State {
 vector<Move> moves;
 array<int,225> frame,board{};
 int parent=-1,expected=112,cap=33,kind=0,nodes=0,len=0,winner=0,group=0,matches=0;
 double ms=0,blackMs=0,whitePeak=0;
 Trace trace;
 bool in=true;
#ifdef LIVE_ADVICE
 // White has just played. Every alternate black move needs a new continuation.
 // The search works entirely in the certificate's orientation.
 void shorten(){
  auto&q=*solver;
  for(int j=0;j<225;j++)if(board[frame[j]])q.update(j,board[frame[j]]);
  const auto start=Clock::now();
  int choice=-1,d=0,used=0,k=0;Trace proof;
  if(q.set[4].n){
   choice=won(expected,1)?local(expected):*q.gaps(q.set[4].ids[0]);
   d=1;k=1;
  }else{
   const int limit=min(13,cap-ply()-2);
   q.nodes=0;q.cut=false;q.budget=5000;
   for(int n=3;n<=limit&&!q.cut&&!d;n+=2){
    for(int mode=0;mode<2&&!q.cut;mode++){
     q.three=mode!=0;q.out.clear();++q.epoch;q.saved.clear();
     int length=q.attack(n,nullptr);
     if(length<3||q.cut)continue;
     require(q.out.size()>=2&&length<=n);
     choice=q.out.front();d=length;k=q.three?3:2;
     proof.assign(q.out.begin()+1,q.out.end());
     require(skipBranch(proof,0)==proof.size());break;
    }
   }
   used=q.nodes;
  }
  double duration=chrono::duration<double,milli>(Clock::now()-start).count();
  for(int j=0;j<225;j++)if(board[frame[j]])q.update(j,-board[frame[j]]);
  if(!d||(d>1&&duration>10))return;
  if(frame[choice]!=expected)group=matches=0;
  expected=frame[choice];require(!board[expected]&&ply()+d<=cap);
  parent=-1;trace=move(proof);cap=ply()+d;kind=k;
  len=d-1;nodes=used;ms=duration;
 }
#endif
 State(){iota(frame.begin(),frame.end(),0);}
 int ply()const{return int(moves.size());}
 int local(int z)const{return int(find(frame.begin(),frame.end(),z)-frame.begin());}
 bool won(int z,int c)const{
  for(auto v:{1,14,15,16}){
   int n=1;
   for(int d:{-v,v})for(int i=z;i+d>=0&&i+d<225&&abs(i%15-(i+d)%15)<=1&&board[i+d]==c;i+=d)++n;
   if(n>=5)return true;
  }return false;
 }
 // A freshly computed trace is consumed in the parent orientation.
 void defend(int w){
  int fallback=-1;size_t i=1;
  for(int n=trace.at(0);n--;){
   int k=trace.at(i);if(k==w||k==255)fallback=int(i);
   if(k==w)break;i=skipBranch(trace,i+2);
  }
  group=matches=0;
  if(fallback>=0){
   expected=frame[trace.at(fallback+1)];
   if(trace[fallback]==255)group=1;
   trace=Trace(trace.begin()+fallback+2,trace.begin()+skipBranch(trace,fallback+2));return;
  }
  // Explicitly handle free finishes and double threats omitted in the certificate.
  auto&q=*solver;
  for(int z=0;z<225;z++)if(board[frame[z]])q.update(z,board[frame[z]]);
  int m=q.set[4].n?*q.gaps(q.set[4].ids[0]):q.forkpoints(q.fivepoint(32),nullptr,nullptr);
  for(int z=0;z<225;z++)if(board[frame[z]])q.update(z,-board[frame[z]]);
  require(m>=0);expected=frame[m];trace={0};
 }
 void solveLeaf(int from=-1,int white=-1){
  auto&q=*solver;
  for(int z=0;z<225;z++)if(board[frame[z]])q.update(z,board[frame[z]]);
  auto t=Clock::now();q.order=bookSearchOrder&&from>=0?bookSearchOrder(from,white):0;
  len=q.solve(min(12,cap-ply()),5000);
  if(len<0&&!bookSearchOrder)for(int order:{1,2,3,4,5,6,7,48,64,80,128,144,192}){
   q.order=order;len=q.solve(min(12,cap-ply()),5000);if(len>0)break;
  }
  q.order=0;
  ms=chrono::duration<double,milli>(Clock::now()-t).count();nodes=q.nodes;
  for(int z=0;z<225;z++)if(board[frame[z]])q.update(z,-board[frame[z]]);
  require(len>0&&len<=12&&len+ply()<=cap&&!q.out.empty());
  trace=q.out;kind=q.three?3:2;cap=ply()+len;
 }
 void play(int z){
  require(z>=0&&z<225&&!board[z]&&!winner);
  bool black=!(ply()%2);int c=black?1:8;
  if(black&&expected!=z){in=false;trace.clear();cap=kind=group=matches=nodes=len=0;ms=0;parent=-1;}
  board[z]=c;moves.push_back({z});
  if(won(z,c))winner=c;else if(ply()==225)winner=-1;
  if(!in)return;
  if(!black){
   require(!winner);int w=local(z);
   if(parent>=0){
    auto p=book.page(parent);int m=p.move[w];expected=frame[m];
    require(p.cap[w]>ply()&&p.cap[w]<=cap);cap=p.cap[w];group=p.rank[m];matches=p.freq[m];
   }else{
    defend(w);
    if(won(expected,1))cap=ply()+1;
    else if(trace.size()==1&&trace.front()==0){
     board[expected]=1;int wins=0;
     for(int z=0;z<225&&wins<2;z++)if(!board[z]&&won(z,1))++wins;
     board[expected]=0;
     if(wins>=2)cap=min(cap,ply()+3);
    }
   }
   require(!board[expected]);
#ifdef LIVE_ADVICE
   shorten();
#endif
  }else{
   expected=-1;
   if(ply()==1)parent=0;
   else if(winner){kind=1;cap=ply();parent=-1;}
   else if(parent>=0){
    auto p=book.page(parent);int code=p.link[local(moves[ply()-2].at)];
    if(code){
     parent=code/8;auto old=frame;
     for(int j=0;j<225;j++)frame[j]=old[transform(code%8,j)];
    }else{int from=parent;parent=-1;solveLeaf(from,local(moves[ply()-2].at));}
   }
  }
  moves.back()={z,cap,group,kind};
 }
 int whiteChoice(mt19937& rng)const{
  if(parent<0){
   if(!trace.empty())for(size_t i=1;i<trace.size();i=skipBranch(trace,i+2))
    if(trace[i]!=255)return frame[trace[i]];
   for(int m=0;m<225;m++)if(!board[m]&&won(m,1))return m;
  }
  Page p;if(parent>=0)p=book.page(parent);
  int best=-1,score=-1;
  for(int j=0;j<225;j++)if(!board[frame[j]]){
   int s=p.cap[j]*1024+int(rng()%1024);if(s>score){score=s;best=frame[j];}
  }return best;
 }
};
// Gomocup protocol, invoked only when a black move has departed from the book.
int rapfi(const State&s,int timeout=600){
 require(!s.in);
 wchar_t root[4096];DWORD nr=GetEnvironmentVariableW(L"GOMOKU_ROOT",root,4096);
 if(!nr||nr>=4096)return -1;
 wstring dir=wstring(root)+L"\\AI\\Rapfi",exe=dir+L"\\pbrain-rapfi-windows-avx2.exe";
 SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};HANDLE ri,wi,ro,wo;
 if(!CreatePipe(&ri,&wi,&sa,0))return -1;
 if(!CreatePipe(&ro,&wo,&sa,0)){CloseHandle(ri);CloseHandle(wi);return -1;}
 SetHandleInformation(wi,HANDLE_FLAG_INHERIT,0);SetHandleInformation(ro,HANDLE_FLAG_INHERIT,0);
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=ri;si.hStdOutput=wo;si.hStdError=wo;PROCESS_INFORMATION pi{};
 BOOL ok=CreateProcessW(exe.c_str(),nullptr,nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,dir.c_str(),&si,&pi);
 CloseHandle(ri);CloseHandle(wo);int result=-1;
 if(ok){
  string b="START 15\nINFO rule 0\nINFO timeout_turn "+to_string(timeout)+"\nINFO time_left 60000\nBOARD\n";
  for(int i=0;i<s.ply();i++){int z=s.moves[i].at;b+=to_string(z%15)+","+to_string(z/15)+","+to_string(1+((i^s.ply())&1))+"\n";}
  b+="DONE\nEND\n";DWORD count;WriteFile(wi,b.data(),DWORD(b.size()),&count,nullptr);
  auto start=GetTickCount64();string response;
  for(;;){
   DWORD n=0;if(!PeekNamedPipe(ro,nullptr,0,nullptr,&n,nullptr))break;
   if(n){char buf[4096];if(!ReadFile(ro,buf,min(n,DWORD(sizeof buf)),&count,nullptr))break;response.append(buf,count);}
   else if(WaitForSingleObject(pi.hProcess,10)==WAIT_OBJECT_0){if(PeekNamedPipe(ro,nullptr,0,nullptr,&n,nullptr)&&n)continue;break;}
   if(GetTickCount64()-start>ULONGLONG(timeout+4500)){TerminateProcess(pi.hProcess,1);break;}
  }
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  istringstream lines(response);string line;int x,y;
  while(getline(lines,line))if(sscanf(line.c_str(),"%d,%d",&x,&y)==2&&unsigned(x)<15&&unsigned(y)<15&&!s.board[x+15*y])result=x+15*y;
 }
 CloseHandle(wi);CloseHandle(ro);return result;
}
