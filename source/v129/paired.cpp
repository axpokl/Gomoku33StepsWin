// Strengthen the defender with TWO stones at the exceptional white turn.
// A winning tree on this superset works if white played either or neither.
#include "current.hpp"
struct RowProof{int w,m,d,ord,nodes,kind;};
struct PairResult{vector<RowProof> proof;int fails=0;};
int main(){
 loadCurrent();const int id=133135,w=z("h7"),m=z("i8");
 auto v=all.at(seen.at(id));auto p=book.page(id);
 require(v.ply==7&&p.move[w]==m&&p.cap[w]==17);
 v.b[w]=8;v.b[m]=1;auto child=book.page(p.link[w]/8);require(p.link[w]%8==0);
 auto q=make_unique<tactics::Engine>();
 ofstream out("map/v129/paired.csv");out<<"page,first_white,extra_white,black,white10,black11,total,order,nodes,kind\n";
 int shortest=300,passed=0;
 for(int x=0;x<225;++x)if(!v.b[x]&&p.cap[x]>=17){
  auto b=v.b;b[x]=8;fill(*q,b,1);PairResult r;
  if(q->set[40].n||q->set[32].n){fill(*q,b,-1);continue;}
  int maximum=0;
  for(int y=0;y<225&&(!r.fails||r.fails<shortest);y++)if(!b[y]){
   q->update(y,8);Hit hit;int used=-1;
   auto test=[&](int move){
    if(q->board[move]||hit.total)return;
    q->update(move,1);hit=testWin(*q,11,17);q->update(move,-1);if(hit.total)used=move;
   };
   test(child.move[y]);
   if(!hit.total&&!q->set[40].n){
    q->three=true;q->nodes=0;q->cut=false;q->budget=5000;q->order=0;q->out.clear();q->saved.clear();++q->epoch;
    if(q->attack(7,nullptr)>0&&!q->out.empty()){int choice=q->out[0];test(choice);}
    for(int j=0;j<225&&!hit.total;j++)test(j);
   }
   q->update(y,-8);
   if(!hit.total)r.fails++;
   else{maximum=max(maximum,hit.total);r.proof.push_back({y,used,hit.total,hit.order,hit.nodes,hit.kind});}
  }
  fill(*q,b,-1);
  if(!r.fails){
   require(r.proof.size()==215&&maximum<=17);passed++;
   printf("first=%s second=%s max=%d defenses=%zu retained=%d\n",pt(w).c_str(),pt(x).c_str(),maximum,r.proof.size(),p.move[x]==m);
   for(auto&a:r.proof)out<<id<<","<<pt(w)<<","<<pt(x)<<","<<pt(m)<<","<<pt(a.w)<<","<<pt(a.m)<<","<<a.d<<","<<a.ord<<","<<a.nodes<<","<<a.kind<<"\n";
   if(p.move[x]==m||passed>=8)break;
  }else shortest=min(shortest,r.fails);
 }
 printf("paired=%d best_unfinished=%d\n",passed,shortest);
}
