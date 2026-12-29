#define _WIN32_WINNT 0x0A00
#include "../v123/trial.hpp"
#include "../game/compact.hpp"
#include "cases.hpp"
const string resultsDir="map/v124sym/";
void recover(){
 openCompact(book);applyCorners(book);
 for(auto &a:sym124::samples){
  State s;for(auto &x:split(a.path,' '))s.play(z(x));
  require(s.parent==a.page&&s.in);auto p=book.page(a.page);
  int m=z(a.move),j=s.local(m);
  printf("id=%d signature=%uu white=%d twin=%d move=%d old=%d link=%d\n",a.page,sym124::signature(p),s.local(z(a.high)),s.local(z(a.low)),j,a.cap,p.link[s.local(z(a.high))]);
  for(auto white:{a.high,a.low}){
   int w=z(white),i=s.local(w);bool high=w==z(a.high);
   require(p.move[i]==j&&p.cap[i]==(high?a.cap:17)&&p.link[i]/8==(high?a.child:0));
   Board b{};copy(s.board.begin(),s.board.end(),b.begin());
   require(!b[w]&&!b[m]&&m!=w);b[w]=8;b[m]=1;
   require(!won(b,m)&&!won(b,w));
   worklist.push_back({b,s.ply()+2,17,17,a.page,w,m,0,false});
  }
 }
 require(worklist.size()==12);
}
#define ROUTES_CHECK
#define main rapfi_original
#include "../v123/rapfi.cpp"
#undef main
int main(int argc,char**argv){
 setbuf(stdout,nullptr);recover();result.resize(worklist.size());
 if(argc==2&&string(argv[1])=="--check")return readResults()?3:0;
 group=CreateJobObjectA(nullptr,nullptr);require(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};info.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 require(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&info,sizeof info));
 auto&e=engines[0];launch(&e);
 for(int n:{20000,200000,1000000,4000000}){
  jobs.clear();
  for(int i=0;i<12;++i)if(!result[i].total||result[i].total>17)jobs.push_back(i);
  if(jobs.empty())break;
  budget=n;cursor=0;done=0;ended=0;passed=0;printf("max_moves=17 budget=%d tasks=%zu\n",n,jobs.size());
  thread worker(run,0);
  while(!ended){Sleep(10);if(waiting[0]&&waiting[0]++>=2){DWORD z;WriteFile(e.pipe,"ABOUT\n",6,&z,nullptr);}}
  worker.join();save();
 }
 fputs("END\n",e.in);fclose(e.in);
 WaitForSingleObject(e.process,3000);CloseHandle(e.process);fclose(e.out);CloseHandle(group);
 return readResults()?3:0;
}
