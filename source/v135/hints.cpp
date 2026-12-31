#include "plan.hpp"
vector<Old> base;
struct Gap135 { int i,w,lim; };
vector<Gap135> gaps135;
mutex gate;

const string dest135="map/v135/";

// A failed shallow tactic may still have a full two-ply continuation.
// Every attempt gets the same absolute deadline. Failed subtrees are rolled back.
thread_local int slot135, calls135;
bool extend135(const Board& b,int ply,int cap,int depth,int&budget,
               tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse,int&high){
 if(ply+2>cap||--budget<0)return false;
 Ref ref(b);
 if(ref.i>=0&&all[ref.i].upper<=cap){
  high=all[ref.i].upper;
  reuse++;
  return true;
 }
 Work130 page;
 page.b=b;page.d=ply;page.lim=cap;
 fill(q,b,1);
 bool lost=q.set[32].n||q.set[40].n||q.set[5].n;
 fill(q,b,-1);
 if(lost)return false;
 level130(page,q,false);
 int d=ply+2;
 if(!depth)gap=page.missing.size();
 if(page.missing.size()>10)return false;
 high=d;
 for(int w=0;w<225;w++)if(!b[w]&&ref.cap(w)<=cap)high=max(high,ref.cap(w));
 int freq[225]{};
 for(auto&e:page.edges){
  high=max(high,e.cap);
  freq[e.m]++;
 }
 reuse+=page.reuse;
 for(int w:page.missing){
  Board white=b;white[w]=8;
  require(!won(white,w));
  bool solved=false;
  vector<int> moves;
  auto add=[&](int m){
   if(m>=0&&m<225&&!white[m]&&find(moves.begin(),moves.end(),m)==moves.end())moves.push_back(m);
  };
    // Ask Rapfi on this exact white defense, then independently close its move.
  if(calls135<6){
   ++calls135;
   auto hint=mate(engines[slot135],white,d-1,cap,18000);
   add(hint.m);
  }
  int popular=max_element(freq,freq+225)-freq;
  if(freq[popular])add(popular);
  add(ref.move(w));
  fill(q,white,1);
  for(int order:{0,3,7,128}){
   q.nodes=0;q.budget=22000;q.cut=false;q.out.clear();q.saved.clear();
   q.order=order;q.three=true;++q.epoch;
   if(q.attack(min(13,cap-d+1),nullptr)>0&&!q.out.empty())add(q.out[0]);
   if(!q.cut)break;
  }
  int score[225]{};
  for(int s:{4,3,2,1,32,24})for(int k=0;k<q.set[s].n;k++){
   auto a=q.gaps(q.set[s].ids[k]);
   for(int j=0;j<5-(s>=8?s/8:s);j++)
    score[a[j]]+=s==32?1000000:s==4?100000:s==3?1500:s==24?800:s==2?30:1;
  }
  for(int n=0;n<32;n++){
   int m=max_element(score,score+225)-score;
   if(!score[m])break;
   add(m);score[m]=0;
  }
  fill(q,white,-1);
  vector<int> next;
  for(int m:moves){
   Board after=white;after[m]=1;
   auto h=direct130(q,after,d,cap);
   if(h.total){
    page.edges.push_back({b,w,m,h.total,d,false});
    high=max(high,h.total);freq[m]++;solved=true;break;
   }
   Ref child(after);
   if(child.i>=0&&all[child.i].upper<=cap){
    int upper=all[child.i].upper;
    page.edges.push_back({b,w,m,upper,d,true});
    high=max(high,upper);reuse++;solved=true;break;
   }
   if(depth<3&&d+2<=cap&&next.size()<5){
    fill(q,after,1);
    if(!q.set[32].n&&!q.set[40].n&&!q.set[5].n)next.push_back(m);
    fill(q,after,-1);
   }
  }
  if(!solved)for(int m:next){
   if(budget<=0)break;
   Board after=white;after[m]=1;
   int oldReuse=reuse,sub=0;
   auto mark=proof.size();
   if(extend135(after,d,cap,depth+1,budget,q,proof,gap,reuse,sub)){
    page.edges.push_back({b,w,m,sub,d,true});
    high=max(high,sub);freq[m]++;solved=true;break;
   }
   proof.resize(mark);reuse=oldReuse;
  }
  if(!solved)return false;
 }
 require(page.edges.size()+page.reuse==225-ply&&high<=cap);
 proof.insert(proof.end(),page.edges.begin(),page.edges.end());
 return true;
}
void expand(int j,tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse){
 auto [id,w,cap]=gaps135[j];
 auto&a=base.at(id);
 int d=a.ply+2,m=a.move[w];
 Board b=a.pos;b[w]=8;b[m]=1;
 require(cap==a.cap[w]&&cap>=d&&cap<=a.lim&&!won(b,w));
 int upper=0,budget=14;
 if(extend135(b,d,cap,0,budget,q,proof,gap,reuse,upper))
  proof.push_back({a.pos,w,m,upper,d,true});
 else proof.clear();
}
int main(){
 start130();
 base=read("v90_variant_wl_v88_reselected_v90_base.csv");
 ifstream in(dest135+"missing.csv");string line;require(getline(in,line));
 while(getline(in,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[2]),lim=stoi(c[4]);
  require(base.at(i).move[w]==z(c[3])&&lim==base[i].cap[w]&&!base[i].link[w]);
  gaps135.push_back({i,w,lim});
 }
 ifstream lims(dest135+"inherited.csv");require(getline(lims,line));
 while(getline(lims,line)){
  auto c=split(line);int i=stoi(c[0]),w=z(c[1]),v=stoi(c[4]),id=stoi(c[7]);
  base[i].cap[w]=v;
  if(id)gaps135.at(id-1).lim=v;
  else if(!stoi(c[8])&&!stoi(c[6]))gaps135.push_back({i,w,v});
 }
 require(gaps135.size()==25167);
 vector<int> todo;
 ifstream tasks(dest135+"pending.csv");require(getline(tasks,line));
 while(getline(tasks,line)){
  auto c=split(line);
  if(c[5]!="search")continue;
  int id=stoi(c[0]);auto [i,w,v]=gaps135.at(id-1);
  require(i==stoi(c[1])&&v==stoi(c[4])&&w==z(c[2]));
  if(base[i].ply+4<=v)todo.push_back(id-1);
 }
 printf("eligible=%zu\n",todo.size());
 Farm farm(5);
 ofstream out(dest135+"round5.tmp",ios::binary),csv(dest135+"round5.csv");
 csv<<"task,parent,white,black,ply,deadline,remaining_gaps,reuse,entries,total\n";
 int n=0,ok=0,expanded=0,reused=0;
 parallel129(0,todo.size(),[&](int index,tactics::Engine&q,int worker){
  slot135=worker;calls135=0;
  int j=todo.at(index);
  vector<Proposal> proof;int gap=0,reuse=0;
  expand(j,q,proof,gap,reuse);
  auto [i,w,cap]=gaps135[j];
  lock_guard<mutex> lock(gate);
  if(!proof.empty()){
   save130(out,j+1,proof);ok++;
   if(proof.size()>1)expanded++;else if(proof.back().inner)reused++;
  }
  csv<<j+1<<","<<i<<","<<pt(w)<<","<<pt(base[i].move[w])<<","<<base[i].ply+2<<","<<cap<<","<<gap<<","<<reuse<<","<<proof.size()<<","<<(proof.empty()?0:proof.back().cap)<<"\n";
  if(++n%500==0||n==todo.size()){
   csv.flush();out.flush();require(csv&&out);
   printf("checked=%d closed=%d expanded=%d reused=%d open=%d\n",n,ok,expanded,reused,n-ok);
  }
 },farm.n);
}

