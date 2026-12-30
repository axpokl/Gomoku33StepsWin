#include "base.hpp"
struct Goal{
 int src,d,goal,was,gap,i=-1,w=-1,fixed=0,best=0,move=-1,order=0;
 string kind,path;Board b{};
};
vector<Goal> goals;
unordered_map<Key,int,Hash> whites129,blacks129,pages129;
Filter wf,bf;
void indexGoals(){
 ifstream f("map/v128/slower_paths.csv");string line;require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);Goal a{};
  a.src=stoi(c[0]);a.kind=c[1];a.d=stoi(c[2]);a.goal=stoi(c[3]);a.was=stoi(c[4]);a.gap=stoi(c[5]);a.path=c[7];
  stringstream ss(a.path);string p;int j=0;
  while(ss>>p){int x=z(p);require(!a.b.at(x));a.b[x]=j++%2?8:1;}
  require(a.d==j&&a.b[112]==1);goals.push_back(a);
 }
 require(goals.size()==4741);
 stable_sort(goals.begin(),goals.end(),[](auto&a,auto&b){return a.gap>b.gap;});
 for(int k=0;k<goals.size();k++){
  auto&a=goals[k];(a.d%2?bf:wf).add(a.b);
  require((a.d%2?blacks129:whites129).emplace(canonical(a.b),k).second);
 }
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto&r=rows[i];Finger h(v.b);
  require(pages129.emplace(canonical(v.b),i).second);
  for(int w=0;w<225;w++)if(r.cap[w]){
   int m=r.m[w];bool wc=wf.has(h.key(w)),bc=bf.has(h.key(w,m));
   if(!wc&&!bc)continue;
   auto b=v.b;b[w]=8;
   auto mark=[&](auto&table){
    auto it=table.find(canonical(b));if(it==table.end())return;
    auto&a=goals[it->second];require(r.cap[w]<=a.was);
    if(a.i<0){a.i=i;a.w=w;}
    else require(rows[a.i].cap[a.w]==r.cap[w]);
   };
   if(wc)mark(whites129);
   if(bc){b[m]=1;mark(blacks129);}
  }
 }
}
void seek(tactics::Engine&q,Goal&a){
 if(a.i<0)return;
 auto&v=all[a.i];auto&r=rows[a.i];int w=a.w,d=v.ply+2,cap=r.cap[w],orig=r.m[w];
 if(cap<=a.goal)return;
 fill(q,v.b,1);q.update(w,8);
 int tried[225]{};int ceiling=min(cap-2,d+12);a.best=cap;
 auto attempt=[&](int m){
  if(m<0||m>=225||q.board[m]||tried[m]++||a.best<=a.goal)return;
  q.update(m,1);int top=min(a.best-2,ceiling);
  for(int l=max(d,min(top,a.goal));l<=top;l+=2){
   auto win=testWin(q,d,l,0,false);
   if(!win.total)continue;
   if(m!=orig){
    Board pos=v.b;pos[w]=8;pos[m]=1;
    if(pages129.count(canonical(pos)))break;
   }
   a.best=win.total;a.move=m;a.order=win.order;
   if(m==orig)a.fixed=a.best;break;
  }
  q.update(m,-1);
 };
 attempt(orig);
 if(!(a.d%2)&&a.best>a.goal){
  for(int mode:{0,1}){
   if(a.best<=a.goal)break;
   q.order=mode?192:0;q.budget=15000;q.cut=false;q.nodes=0;q.three=true;q.out.clear();q.saved.clear();++q.epoch;
   int t=q.attack(min(13,a.best-d-1),nullptr);
   if(t>0&&!q.out.empty()){int m=q.out[0];attempt(m);}
  }
  int scores[225]{};
  for(int s:{4,3,2,1})for(int j=0;j<q.set[s].n;j++){
   auto holes=q.gaps(q.set[s].ids[j]);
   for(int t=0;t<5-s;t++)scores[holes[t]]+=s==4?100000:s==3?1000:s==2?25:1;
  }
  vector<int> other;for(int x=0;x<225;x++)if(!q.board[x]&&!tried[x])other.push_back(x);
  stable_sort(other.begin(),other.end(),[&](int x,int y){return scores[x]>scores[y];});
  int n=a.gap>=12?225:a.gap>=8?45:a.gap>=4?20:8;
  for(int j=0;j<min(n,int(other.size()))&&a.best>a.goal;j++)attempt(other[j]);
 }
 q.update(w,-8);fill(q,v.b,-1);
}
int main(){
 readRows("pruned");indexGoals();
 ofstream report(base129+"priorities.csv"),tasks(base129+"candidates.csv");
 report<<"source,kind,ply,original,prior,gap,path,page,white,old_black,pruned,fixed,trial,trial_black,status\n";
 tasks<<"source,page,white,black,ply,cap,order,changed,stones\n";
 for(int s=0,e;s<goals.size();s=e){
  e=s+1;while(e<goals.size()&&goals[s].gap==goals[e].gap)e++;
  parallel129(s,e,[&](int j,tactics::Engine&q,int){seek(q,goals[j]);});
  int shorter=0,removed=0,met=0;
  for(int k=s;k<e;k++){
   auto&a=goals[k];report<<a.src<<","<<a.kind<<","<<a.d<<","<<a.goal<<","<<a.was<<","<<a.gap<<","<<a.path<<",";
   if(a.i<0){removed++;report<<",,,,,,,not_explicit\n";continue;}
   auto&v=all[a.i];auto&r=rows[a.i];int w=a.w,m=r.m[w];
   report<<v.id<<","<<pt(w)<<","<<pt(m)<<","<<int(r.cap[w])<<","<<a.fixed<<","<<a.best<<","<<(a.move<0?"":pt(a.move))<<","<<(r.cap[w]<=a.goal?"met":a.move<0?"deeper_required":"candidate")<<"\n";
   if(a.move<0)continue;
   shorter++;met+=a.best<=a.goal;
   tasks<<a.src<<","<<v.id<<","<<w<<","<<a.move<<","<<v.ply+2<<","<<a.best<<","<<a.order<<","<<(a.move!=m)<<",";
   for(int x:v.b)tasks<<x;tasks<<"\n";
  }
  printf("gap=%d entries=%d no_longer_explicit=%d candidates=%d hitting_target=%d\n",goals[s].gap,e-s,removed,shorter,met);report.flush();tasks.flush();
 }
 require(report&&tasks);
}
