#include "original_lines.hpp"
#include "../../map/v131/release.hpp"
// Diagnostic only. All inputs are read from the deployed book and the original wl.
struct DeepCase {
 string path; Board b; int d,wanted,actual; vector<pair<int,int>> list;
};
int main(){
 setbuf(stdout,nullptr);init129();tactics::init();cert::init();readWl();
 openCompactData(book,"map/v131/game.g33p",release131::pages,release131::raw,release131::bytes,release131::hash);
 auto root=book.page(0);
 vector<DeepCase> cases;ofstream caps(folder130+"critical.csv");
 caps<<"white2,black3,white4,black5,goal2,goal4,now,over_goal_white6,at_max_white6,critical_pages,critical_leaf_entries\n";
 set<Key> visited;
 for(string name:{"h5","h6","g6","h7","g7","h4","e5","g5","f5","f6"}){
  int w=z(name),m=root.move[w],link=root.link[w],t=link%8;auto p=book.page(link/8);
  string line="h8 "+name;Board b=decode130(line);auto s=target(b);int lim=s.cap;require(lim>0);
  auto push=[&](string path,Board b,int d,int current,int limit,int move){
   auto a=wlMoves(b,limit);if(!visited.insert(canonical(b)).second)return;
   auto same=[&](auto v){return v.second==move;};
   if(none_of(a.begin(),a.end(),same))a.emplace_back(limit,move);
   stable_partition(a.begin(),a.end(),same);
   cases.push_back({path,b,d,limit,current,std::move(a)});
  };
  if(root.cap[w]>lim)push(line,b,2,root.cap[w],lim,m);
  line+=" "+pt(m);b[m]=1;
  for(int z4=0;z4<225;z4++)if(p.cap[z4]){
   int x=transform(t,z4),y=transform(t,p.move[z4]);int best=p.cap[z4];
   bool detail=name=="g7"&&x==z("h9");
   if(!detail&&(best<=lim||best!=root.cap[w]))continue;
   Board c=b;c[x]=8;int target4=target(c).cap;
   int next=p.link[z4];require(next);
   auto after=book.page(next/8);int over=0,high=0;
   for(int j=0;j<225;j++){over+=after.cap[j]>lim;high+=after.cap[j]==best;}
   set<int> seen;vector<int> queue{next/8};seen.insert(next/8);int leaves=0;
   for(int k=0;k<queue.size();k++){
    auto row=book.page(queue[k]);
    for(int j=0;j<225;j++)if(row.cap[j]==best){
     if(!row.link[j])leaves++;
     else if(seen.insert(row.link[j]/8).second)queue.push_back(row.link[j]/8);
    }
   }
   caps<<name<<","<<pt(m)<<","<<pt(x)<<","<<pt(y)<<","<<lim<<","<<target4<<","<<best<<","<<over<<","<<high<<","<<queue.size()<<","<<leaves<<endl;
   if(detail||name=="h5"||name=="h6"||name=="g6"||name=="h7")
    push(line+" "+pt(x),c,4,best,detail?21:lim,y);
  }
 }
 require(caps);cout<<"cases="<<cases.size()<<endl;
 // Keep all the old move candidates, but do not search rotated copies twice.
 struct Job {int k,m,cap;};
 vector<Job> jobs;set<Key> after;
 for(int k=0;k<cases.size();k++){
  auto&c=cases[k];
  for(auto [cap,m]:c.list){
   auto b=c.b;b[m]=1;
   if(after.insert(canonical(b)).second)jobs.push_back({k,m,min(c.wanted,cap)});
  }
 }
 cout<<"jobs="<<jobs.size()<<endl;
 Farm farm(14);mutex guard;
 ofstream out(folder130+"deep_rapfi.csv");
 out<<"path,active_total,target,black,wl_after_black,limit,budget,depth,mate_total,white_reply\n";
 atomic<int> count{0},solved{0};
 parallel129(0,jobs.size(),[&](int i,tactics::Engine&,int worker){
  auto job=jobs[i];auto&c=cases[job.k];auto board=c.b;board[job.m]=1;
  int old=target(board).cap;
  for(int budget:{180000,1600000,6500000}){
   int limit=budget<6500000?job.cap:c.wanted;
   auto result=mate(engines[worker],board,c.d+1,limit,budget,budget==180000?0:budget==1600000?1:5);
   lock_guard<mutex> hold(guard);
   out<<c.path<<","<<c.actual<<","<<c.wanted<<","<<pt(job.m)<<","<<old<<","<<limit<<","<<budget<<","<<result.depth<<","<<result.total<<","<<(result.total?pt(result.m):"")<<endl;
   if(result.total){solved++;break;}
  }
  int done=++count;if(done%5==0||done==jobs.size())printf("done=%d solved=%d\n",done,int(solved));
 },farm.n);
 require(out);
}
