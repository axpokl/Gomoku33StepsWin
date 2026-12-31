#include "original_lines.hpp"
struct Try131{int i,w,goal;};
struct Line131{int m,cap;bool inner;int from;};
map<pair<int,int>,Line131> picks;
set<Key> preserve;
void offer(int i,int w,int m,int cap,bool inner,int from){
 auto&p=rows[i];auto&v=all[i];
 require(!v.b[w]&&!v.b[m]&&w!=m&&p.cap[w]);
 if(p.cap[w]<=cap)return;
 auto b=v.b;b[w]=8;if(preserve.count(canonical(b)))return;
 auto&old=picks[{i,w}];if(!old.cap||old.cap>cap||(old.cap==cap&&!inner&&old.inner))old={m,cap,inner,from};
}
int main(){
 start130();readWl();
 for(string prefix:{"h8 h4 g9 f6","h8 h4 g9 f6 h9 g5","h8 h4 g9 f6 h9 g5 e7 f8","h8 h4 g9 f6 h9 g5 e7 f8 f7 e10"})preserve.insert(canonical(decode130(prefix)));
 // Reverse edges from known replies. A transposition must match both stone
 // sets after removing precisely one black stone and one white stone.
 for(int j=1;j<all.size();j++){
  const auto&c=all[j];if(c.upper==33||c.ply<5)continue;
  Board b=c.b;
  for(int m=0;m<225;m++)if(m!=112&&b[m]==1){
   b[m]=0;
   for(int w=0;w<225;w++)if(b[w]==8){
    b[w]=0;
    Ref r(b);if(r.i>=0&&r.cap(w)>c.upper)
     offer(r.i,rot[r.t][w],rot[r.t][m],c.upper,true,1);
    b[w]=8;
   }
   b[m]=1;
  }
 }
 printf("reverse_matches=%zu\n",picks.size());
 vector<Try131> targets;
 set<pair<int,int>> ids;
 ifstream f("map/v130/slower_paths.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto a=split(line);auto path=split(a.at(7),' ');if(path.size()<4)continue;
  if(path.size()%2)path.pop_back();
  int w=z(path.back());path.pop_back();Board b{};int n=0;
  for(auto it:path)b[z(it)]=n++%2?8:1;
  Ref ref(b);if(ref.i<0)continue;
  int i=ref.i;w=rot[ref.t][w];int d=all[i].ply+2;
  if(rows[i].cap[w]<=d||d+12<stoi(a[3])||!ids.emplace(i,w).second)continue;
  targets.push_back({i,w,stoi(a[3])});
 }
 printf("original_targets=%zu\n",targets.size());
 mutex mx;
 parallel129(0,targets.size(),[&](int j,tactics::Engine&q,int){
  auto x=targets[j];auto&v=all[x.i];int w=x.w,d=v.ply+2,lim=min(d+12,int(rows[x.i].cap[w])-2);
  Board b=v.b;b[w]=8;
  auto options=wlMoves(b,33);set<pair<int,int>> tried;
  auto attempt=[&](int m,int limit,int method){
   if(m<0||b[m]||!tried.emplace(m,limit).second)return;
   b[m]=1;auto h=direct130(q,b,d,limit);b[m]=0;
   if(h.total){
    lock_guard<mutex> hold(mx);offer(x.i,w,m,h.total,false,method);
    lim=min(lim,h.total-2);
   }
  };
  for(int bound:{max(d,x.goal),lim}){
   int cap=min(bound,lim);if(cap<d)continue;
   attempt(rows[x.i].m[w],cap,2);
   for(auto [goal,m]:options)if(lim>=d)attempt(m,min(lim,cap),3);
   if(lim<d)continue;
   for(int order:{0,48,144,224}){
    fill(q,b,1);q.order=order;q.nodes=0;q.budget=12000;q.three=true;q.out.clear();q.saved.clear();q.cut=false;++q.epoch;
    int result=q.attack(min(lim,cap)-d+1,nullptr);
    int m=result>0&&!q.out.empty()?q.out.front():-1;bool exact=!q.cut;
    fill(q,b,-1);attempt(m,min(lim,cap),4);
    if(lim<d||(m<0&&exact))break;
   }
  }
 },8);
 vector<pair<int,pair<int,int>>> order;
 for(auto&[address,x]:picks){
  auto[i,w]=address;auto&v=all[i];Board b=v.b;b[w]=8;
  int score=(target(b).cap?2000:0)+(v.ply<=5?1000:0)+10*(rows[i].cap[w]-x.cap)-v.ply;
  order.emplace_back(-score,address);
 }
 sort(order.begin(),order.end());printf("total=%zu\n",order.size());
 ofstream out(folder130+"reuse.tmp",ios::binary),tab(folder130+"reuse.csv");
 tab<<"id,page,white,old_black,new_black,ply,old_cap,new_cap,origin,source\n";
 int id=10000000;
 for(auto&item:order){
  auto [i,w]=item.second;auto&x=picks.at(item.second);auto&v=all[i];
  Board b=v.b;b[w]=8;auto src=target(b);
  if(id>=10014000)break;
  vector<Proposal> batch{{v.b,w,x.m,x.cap,v.ply+2,x.inner}};
  save130(out,id,batch);
  tab<<id++<<","<<v.id<<","<<pt(w)<<","<<pt(rows[i].m[w])<<","<<pt(x.m)<<","<<v.ply+2<<","<<int(rows[i].cap[w])<<","<<x.cap<<","<<x.from<<","<<src.id<<"\n";
 }
 printf("sent=%d\n",id-10000000);
}
