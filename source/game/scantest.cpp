#include "main.cpp"
#include <mutex>
int main(){
 setbuf(stdout,nullptr);silent=true;human=2;
 openCompact(book);tactics::init();readReference();applyPublished(book);
 State s;s.play(112);double slow=0;
 int spots=0,one=0,shown=0;
 for(int j=0;!s.winner&&j<17;j++){
  auto first=Clock::now();trail.back()=s;analyze();
  double ms=chrono::duration<double,milli>(Clock::now()-first).count();
  slow=max(ms,slow);
  auto jobs=requests();
  if(!j){int n=0;for(auto&v:equivalents)n+=v.size();require(n==224&&jobs.size()==35);}
  printf("ply=%d VCT_ms=%.3f remaining=%zu",s.ply(),ms,jobs.size());
  if((j==0||j==3||j==5)&&!jobs.empty()){
   vector<array<int,3>> batch;mutex guard;
   auto st=panel::run(s,jobs,first+chrono::milliseconds(1850),panel::generation,[&](int w,int b,int t){
    lock_guard<mutex> hold(guard);batch.push_back({w,b,t});
   });
   for(auto a:batch)candidate(a[0],a[1],a[2]);
   auto time=chrono::duration<double,milli>(Clock::now()-first).count();

   printf(" rapfi=%d shorter=%d total_ms=%.2f",st.done,st.found,time);require(time<2100&&st.done>0);
  }
  puts("");
  for(int w=0;w<225;w++)if(!s.board[w]){
   spots++;auto a=hints[w];auto t=replies[w];require(a.cap&&a.cap<=s.cap&&a.black==t.expected&&t.ply()==s.ply()+1);
   for(int m=0;m<225;m++)if(!t.board[m]&&t.won(m,1)){one++;require(a.cap==s.ply()+2);break;}
   t.play(t.expected);require(t.in&&a.cap==t.cap&&t.cap>=t.ply());
   if(t.winner)shown++;
  }
  int z=j==0?97:recommended;require(z>=0);s=replies[z];s.play(s.expected);
 }
 require(s.winner==1&&shown==one&&one);
 printf("white_points=%d immediate=%d max_VCT_board_ms=%.3f winner=%d final=%d\n",spots,one,slow,s.winner,s.ply());
}



