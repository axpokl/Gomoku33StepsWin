#include "tasks.hpp"
struct Entry136 { int src,w,d,cap;Board b;string route; };
int main(){
 setbuf(stdout,nullptr);
 start130();seed136();vector<Entry136> cases;
 auto reader=make_unique<tactics::Engine>();
 ifstream input(dest136+"fixed_roots.csv");string line;require(getline(input,line));
 ofstream summary(dest136+"h4_summary.csv");
 summary<<"task,deadline,legal_white,book,immediate,open,route\n";
 while(getline(input,line)){
  auto c=split(line);int t=stoi(c[0]);if(t<16917||t>16922||t==16921)continue;
  auto [i,w,cap]=gaps135.at(t-1);auto&a=base.at(i);
  Board b=a.pos;b[w]=8;b[a.move[w]]=1;
  auto path=c[9];require(a.ply==5&&i==41&&b==decode130(path));
  Work130 page;page.b=b;page.d=7;page.lim=cap;level130(page,*reader,true);
  for(int w:page.missing)cases.push_back({t,w,9,cap,b,path+" "+pt(w)});
  require(page.missing.size()+page.edges.size()+page.reuse==218);
  summary<<t<<","<<cap<<",218,"<<page.reuse<<","<<page.edges.size()<<","<<page.missing.size()<<","<<path<<"\n";
 }
 require(cases.size()>0);
 Farm farm(8);
 ofstream detail(dest136+"h4_replies.csv");
 detail<<"task,white8,black9,deadline,black_to_play,post_black,pv_reply,depth,nodes,route\n";
 int checked=0,missing=0;
 parallel129(0,cases.size(),[&](int j,tactics::Engine&,int k){
  auto x=cases.at(j);Board b=x.b;b[x.w]=8;
  require(!won(b,x.w));
  auto hint=mate(engines[k],b,x.d-1,x.cap,145000);
  int m=hint.m;require(m>=0&&!b[m]);b[m]=1;
  Choice score{};int budget=0;
  if(won(b,m))score.total=x.d;
  else for(int n:{35000,185000,850000}){
   budget=n;score=mate(engines[k],b,x.d,x.cap,n,n==35000?0:n==185000?2:6);if(score.total)break;
  }
  lock_guard<mutex> lock(gate);
  detail<<x.src<<","<<pt(x.w)<<","<<pt(m)<<","<<x.cap<<","<<hint.total<<","<<score.total<<","<<(score.m<0?"":pt(score.m))<<","<<score.depth<<","<<budget<<","<<x.route<<" "<<pt(m)<<"\n";
  missing+=!score.total;
  if(++checked%25==0||checked==cases.size()){
   detail.flush();printf("child_checked=%d missing=%d all=%zu\n",checked,missing,cases.size());
  }
 },farm.n);
 require(summary&&detail);
}
