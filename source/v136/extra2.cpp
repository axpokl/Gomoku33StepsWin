#include "tasks.hpp"
// Exhaust all legal white replies and the last black move for a two-ply budget.
// An immediate white win or a white move leaving zero black wins refutes this move.
struct Remaining {
 int white=-1,reply=-1,points=0;
 string reason;
};
Remaining two(Board b,int black,vector<Proposal>*proof){
 require(!b[black]);b[black]=1;
 if(won(b,black))return {-1,-1,0,"five"};
 vector<int> threats;
 for(int j=0;j<225;j++)if(!b[j]){
  b[j]=1;if(won(b,j))threats.push_back(j);b[j]=0;
 }
 for(int w=0;w<225;w++)if(!b[w]){
  b[w]=8;
  if(won(b,w))return {w,-1,int(threats.size()),"white_five"};
  int m=-1;
  for(int k:threats)if(k!=w){m=k;break;}
  if(m<0)return {w,-1,int(threats.size()),threats.empty()?"no_five":"only_win_blocked"};
  if(proof){
   b[w]=0;
   int bound=count_if(b.begin(),b.end(),[](int c){return c!=0;})+2;
   proof->push_back({b,w,m,bound,bound,false});
   b[w]=8;
  }
  b[w]=0;
 }
 return {-1,-1,int(threats.size()),"forced"};
}
int main(){
 init129();tactics::init();cert::init();seed136();
 ifstream in(dest136+"raw_recheck.csv");string line;require(getline(in,line));
 ofstream cases(dest136+"extra_two.csv"),proof(dest136+"extra8.tmp",ios::binary),stats(dest136+"extra8.csv");
 cases<<"task,deadline,black,winning_points,white,reason,replacement,choices,path\n";
 stats<<"task,parent,white,black,ply,deadline,remaining_gaps,reuse,entries,total\n";
 int total=0,blocked=0,fixed=0,changed=0;
 while(getline(in,line)){
  auto c=split(line);int id=stoi(c[0]),ply=stoi(c[2]),lim=stoi(c[3]);
  if(stoi(c[4])||ply+2!=lim)continue;
  auto [i,w,cap]=gaps135.at(id-1);auto&a=base.at(i);int m=a.move[w];
  require(a.ply+2==ply&&cap==lim);
  Board actual=decode130(c[9]);auto coords=split(c[9],' ');
  Board white=a.pos;white[w]=8;Board last=white;last[m]=1;
  int frame=0;
  for(;frame<8;frame++){
   int j=0;while(j<225&&last[j]==actual[transform(frame,j)])j++;
   if(j==225&&transform(frame,w)==z(coords[ply-2])&&transform(frame,m)==z(coords[ply-1]))break;
  }
  require(frame<8&&!won(white,w));total++;
  auto failed=two(white,m,nullptr);
  blocked+=failed.white>=0;
  vector<int> options;
  for(int x=0;x<225;x++)if(!white[x]&&two(white,x,nullptr).white<0)options.push_back(x);
  int best=find(options.begin(),options.end(),m)!=options.end()?m:options.empty()?-1:options.front();
  string block=failed.white<0?"":pt(transform(frame,failed.white));
  string next=best<0?"":pt(transform(frame,best));
  cases<<id<<","<<lim<<","<<coords.back()<<","<<failed.points<<","<<block<<","<<failed.reason<<","<<next<<","<<options.size()<<","<<c[9]<<"\n";
  vector<Proposal> moves;
  if(best>=0){
   auto check=two(white,best,&moves);require(check.white<0);
   int high=moves.empty()?ply:lim;
   require(moves.empty()||moves.size()==225-ply);
   moves.push_back({a.pos,w,best,high,ply,high>ply});
   save130(proof,id,moves);fixed++;changed+=best!=m;
  }
  stats<<id<<","<<i<<","<<pt(w)<<","<<pt(best<0?m:best)<<","<<ply<<","<<cap<<","<<(best<0)<<",0,"<<moves.size()<<","<<(best<0?0:moves.back().cap)<<"\n";
 }
 require(cases&&proof&&stats);
 printf("two_left=%d refuted=%d replacements=%d complete=%d retreat=%d\n",total,blocked,changed,fixed,total-fixed);
}

