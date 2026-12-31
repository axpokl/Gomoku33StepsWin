#define LIVE_ADVICE
#include "current.hpp"
#include "shortcuts.hpp"
int main(){
 loadCurrent();shortcuts130::load();bookSearchOrder=shortcuts130::order;
 mt19937 rng(129);int games=0,leaves=0,best=0,used=0;
 ofstream report("map/v130/white2.csv");report<<"white2,black3,cap,old_target,excess,source\n";
 ifstream references("map/v130/matched_entries.csv");string line;
 require(getline(references,line));int target[225]{};
 while(getline(references,line)){auto c=split(line);if(c[1]=="white"&&c[2]=="2")target[z(c[4])]=stoi(c[6]);}
 auto p=book.page(0);
 for(int w=0;w<225;w++)if(w!=112){
  report<<pt(w)<<","<<pt(p.move[w])<<","<<int(p.cap[w])<<","<<(target[w]?to_string(target[w]):"")<<","<<(target[w]?to_string(p.cap[w]-target[w]):"")<<","<<(target[w]?"wl":"additional")<<"\n";
  for(int trial=0;trial<10;trial++){
   State s;s.play(112);int previous=33;
   while(!s.winner){
    int x=w;
    if(s.ply()>1){
     if(trial<4)x=s.whiteChoice(rng);
     else if(trial<7&&s.parent>=0){
      auto v=book.page(s.parent);vector<int> q;
      for(int i=0;i<225;i++)if(v.link[i])q.push_back(i);
      x=q.empty()?s.whiteChoice(rng):s.frame[q[rng()%q.size()]];
     }else{do{x=rng()%225;}while(s.board[x]);}
    }
    s.play(x);require(s.in&&s.expected>=0&&s.cap<=previous);previous=s.cap;
    int from=s.parent,key=s.local(x);s.play(s.expected);
    if(from>=0&&s.parent<0&&!s.winner){
     leaves++;used+=!!shortcuts130::order(from,key);
     require(s.len>0&&s.len<=12&&s.nodes<=5000);
    }
    require(s.in&&s.cap<=previous&&s.ply()<=s.cap);previous=s.cap;
   }
   require(s.winner==1&&s.ply()<=33);games++;best=max(best,s.ply());
  }
 }
 printf("games=%d all_black_wins=%d longest=%d leaf_calls=%d nonzero_order=%d\n",games,games,best,leaves,used);
}
