#include "../v136/tasks.hpp"
#include "large.hpp"
thread_local string tag;thread_local Clock::time_point until141;thread_local int resumed;thread_local bool paused;
struct Wl{int cap,id;};
unordered_map<Key,Wl,Hash> wl;
void readWl(){
 ifstream f("map/v134/wl.csv.tmp");string s;require(getline(f,s));int n=0;
 while(getline(f,s)){
  auto a=split(s);n++;int d=stoi(a[7]),score=stoi(a[4]),v=stoi(a[10]);
  if(d>33||v<d||v>33||!(v%2))continue;
  bool ok=d%2?(a[3]=="w"&&score<-10000&&(a[6]=="upper"||a[6]=="exact")):
      (a[3]=="l"&&score>10000&&(a[6]=="lower"||a[6]=="exact"));
  if(!ok)continue;
  require(v==d+30000-abs(score));auto k=split(a[2],'-');Board b{};
  for(int j:{3,4})for(char*p=k[j].data();*p;){int x=tactics::coord(p);require(!b[x]);b[x]=j==3?1:8;}
  if(!b[112])continue;auto&e=wl[canonical(b)];if(!e.cap||v<e.cap)e={v,stoi(a[0])};
 }
 printf("wl_rows=%d usable=%zu\n",n,wl.size());require(n==1219272);
}
Wl target(const Board&b){
 auto it=wl.find(canonical(b));return it==wl.end()?Wl{}:it->second;
}
vector<pair<int,int>> wlMoves(Board b,int cap){
 vector<pair<int,int>> out;
 for(int m=0;m<225;m++)if(!b[m]){
  b[m]=1;auto v=target(b);b[m]=0;
  if(v.cap&&v.cap<=cap)out.emplace_back(v.cap,m);
 }
 sort(out.begin(),out.end());return out;
}


int narrow(const Board&b,int cap){int v=target(b).cap;return v?min(v,cap):cap;}
thread_local int block, deepest;
thread_local map<Board,vector<Proposal>> memo;
thread_local int rootLimit,finishCount,probeFail,active;
 // A failed shallow tactic may still have a full two-ply continuation.
// Every attempt gets the same absolute deadline. Failed subtrees are rolled back.
vector<int> bad;
vector<Board> badEdge;
void indexLimits(){
 bad.resize(all.size());badEdge.resize(all.size());
 ifstream in("map/v134/matched_entries.csv");string line;require(getline(in,line));
 while(getline(in,line)){
  auto c=split(line);
  int id=seen.at(stoi(c[3])),cap=stoi(c[6]);
  require(id>=0);
  if(c[1]=="parent"){if(all[id].upper>cap)bad[id]=1;}
  else{
   int w=z(c[4]);if(rows[id].cap[w]>cap)badEdge[id][w]=1;
  }
 }
 for(int i=int(all.size())-1;i>=0;--i){
  for(int w=0;w<225;w++){
   int l=rows[i].link[w];
   if(l&&bad.at(seen.at(l/8)))badEdge[i][w]=1;
   bad[i]|=badEdge[i][w];
  }
 }
}
struct CheckedRef : Ref {
 CheckedRef(const Board& b):Ref(b){}
 int cap(int w)const{
  if(i<0||badEdge.at(i)[rot[t][w]])return 0;
  return Ref::cap(w);
 }
};
thread_local int slot135, calls135;
bool extend135(const Board& b,int ply,int cap,int depth,int&budget,
               tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse,int&high){
 if(Clock::now()>until141){paused=true;return false;}
 deepest=max(deepest,ply); if(ply+2>cap)return false; --budget;
 cap=narrow(b,cap);
 if(ply+2>cap)return false;
 auto cached=memo.find(b);
 if(cached!=memo.end()&&cached->second.back().cap<=cap){
  high=cached->second.back().cap;
  proof.insert(proof.end(),cached->second.begin(),cached->second.end()-1);return true;
 }
 auto initial=proof.size();
 CheckedRef ref(b);
 if(depth&&ref.i>=0&&!bad.at(ref.i)&&all[ref.i].upper<=cap){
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
 level130(page,q,true);
 Ref raw(b);
 for(int w=0;w<225;w++)if(!b[w]&&raw.cap(w)>0&&raw.cap(w)<=cap&&ref.cap(w)==0){
  require(page.reuse>0);page.reuse--;page.missing.push_back(w);
 }
 vector<Proposal> good;
 for(auto&e:page.edges){
  Board a=b;a[e.w]=8;int c=narrow(a,cap);a[e.m]=1;c=narrow(a,c);
  if(e.cap<=c)good.push_back(e);else page.missing.push_back(e.w);
 }
 page.edges.swap(good);
 int d=ply+2;
 if(!depth){gap=page.missing.size();require(page.edges.size()+page.reuse+gap==225-ply);}
 
 high=d;
 for(int w=0;w<225;w++)if(!b[w]&&ref.cap(w)<=cap)high=max(high,ref.cap(w));
 int freq[225]{};
 for(auto&e:page.edges){
  high=max(high,e.cap);
  freq[e.m]++;
 }
 reuse+=page.reuse;
 if(!depth)active=page.missing.size();
 for(int w:page.missing){
  Board white=b;white[w]=8;
  require(!won(white,w));
  auto priorSize=proof.size();
  string file=tag+"_"+to_string(w)+".dat";
  if(!depth){
   ifstream cached(file,ios::binary);int task=0;vector<Proposal> v;
   if(cached&&get141(cached,task,v)){
    auto e=v.back();require(e.b==b&&e.w==w&&e.cap<=cap&&e.d==d);
    page.edges.push_back(e);proof.insert(proof.end(),v.begin(),v.end()-1);
    high=max(high,e.cap);freq[e.m]++;finishCount++;resumed++;continue;
   }
  }
  if(Clock::now()>until141){paused=true;return false;}
  int limit=narrow(white,cap);
  if(limit<d)return false;
  bool solved=false;
  vector<int> moves;
  auto add=[&](int m){
   if(m>=0&&m<225&&!white[m]&&find(moves.begin(),moves.end(),m)==moves.end())moves.push_back(m);
  };
  int confirmed=-1;
  fill(q,white,1);
  if(q.set[4].n)add(q.gaps(q.set[4].ids[0])[0]);
  else if(q.set[32].n)add(q.gaps(q.set[32].ids[0])[0]);
  fill(q,white,-1);
  int popularMove=max_element(freq,freq+225)-freq;
  bool copied=false;
  if(!depth&&moves.empty()&&page.missing.size()>15&&freq[popularMove]>=3&&!white[popularMove]){
    add(popularMove);confirmed=popularMove;copied=true;
  }
  again141:
  if(moves.empty()){
    for(int n:{3500,36000,320000}){
     calls135++;
     auto hint=mate(engines[slot135],white,d-1,limit,n,n==3500?2:n==36000?6:5);
     add(hint.m);
     if(hint.total){confirmed=hint.m;break;}
    }
    if(confirmed>=0){moves.clear();add(confirmed);}
    else probeFail++;
  }else confirmed=moves.front();
  if(!copied){if(limit<cap||target(white).cap)for(auto item:wlMoves(white,limit))add(item.second);
  int popular=max_element(freq,freq+225)-freq;
  if(freq[popular])add(popular);
  add(ref.move(w));
  fill(q,white,1);
  for(int order:{0,4,9,32,96,128,192}){
   q.nodes=0;q.budget=52000;q.cut=false;q.out.clear();q.saved.clear();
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
  for(int n=0;n<46;n++){
   int m=max_element(score,score+225)-score;
   if(!score[m])break;
   add(m);score[m]=0;
  }
  fill(q,white,-1);
  }
  vector<int> next;
  for(int m:moves){
   Board after=white;after[m]=1;
   int allowed=narrow(after,limit);if(allowed<d)continue;auto h=direct130(q,after,d,allowed);
   if(h.total){
    page.edges.push_back({b,w,m,h.total,d,false});
    high=max(high,h.total);freq[m]++;solved=true;break;
   }
   CheckedRef child(after);
   if(child.i>=0&&!bad.at(child.i)&&all[child.i].upper<=allowed){
    int upper=all[child.i].upper;
    page.edges.push_back({b,w,m,upper,d,true});
    high=max(high,upper);reuse++;solved=true;break;
   }
   if(d+2<=allowed&&(confirmed==m||(confirmed<0&&next.size()<2))){
    fill(q,after,1);
    if(!q.set[32].n&&!q.set[40].n&&!q.set[5].n)next.push_back(m);
    fill(q,after,-1);
   }
  }
  if(!solved)for(int m:next){
   if(confirmed<0&&probeFail>5)break;
   
   Board after=white;after[m]=1;
   int oldReuse=reuse,sub=0;
   auto mark=proof.size();
   if(extend135(after,d,limit,depth+1,budget,q,proof,gap,reuse,sub)){
    page.edges.push_back({b,w,m,sub,d,true});
    high=max(high,sub);freq[m]++;solved=true;break;
   }
   proof.resize(mark);reuse=oldReuse;
  }
  if(paused)return false; if(!solved&&copied){moves.clear();copied=false;confirmed=-1;goto again141;}
  if(solved&&!depth){
   finishCount++;
   vector<Proposal> v(proof.begin()+priorSize,proof.end());v.push_back(page.edges.back());
   ofstream piece(file+".part",ios::binary);save141(piece,w,v);piece.close();require(piece.good());
   require(MoveFileExA((file+".part").c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING));
  } if(!solved){if(!depth)block=w;deepest=max(deepest,depth);return false;}
 }
 require(page.edges.size()+page.reuse==225-ply&&high<=cap);
 proof.insert(proof.end(),page.edges.begin(),page.edges.end());
 if(depth&&proof.size()-initial<8000&&memo.size()<256){
  auto&saved=memo[b];saved.assign(proof.begin()+initial,proof.end());saved.push_back({b,0,0,high,d,true});
 }
 return true;
}
void expand(int j,tactics::Engine&q,vector<Proposal>&proof,int&gap,int&reuse){
 auto [id,w,cap]=gaps135[j];
 auto&a=base.at(id);
 int d=a.ply+2,m=a.move[w];
 Board b=a.pos;b[w]=8;b[m]=1;
 require(cap==a.cap[w]&&cap>=d&&cap<=a.lim&&!won(b,w));
 int upper=0,budget=(rootLimit?380:58);
 Board wh=a.pos;wh[w]=8;cap=narrow(wh,cap);if(extend135(b,d,cap,0,budget,q,proof,gap,reuse,upper))
  proof.push_back({a.pos,w,m,upper,d,true});
 else proof.clear();
}

int main(int argc,char**argv){
 setbuf(stdout,nullptr);start130();readWl();seed136();indexLimits();
 string name=argc>1?argv[1]:"round6";
 int workers=argc>2?stoi(argv[2]):6;require(workers>=1&&workers<=12);
 ifstream tasks(string("map/v141/")+name+"jobs.csv");string line;require(getline(tasks,line));
 vector<int> todo;
 while(getline(tasks,line)){
  auto c=split(line);int j=stoi(c[0])-1;
  auto [i,w,v]=gaps135.at(j);
    auto b=base[i].pos;b[w]=8;b[base[i].move[w]]=1;
  require(v==stoi(c[1])&&canonical(b)==canonical(decode130(c[2])));
  todo.push_back(j);
 }
 require(!todo.empty());require(!ifstream("map/v141/"+name+".tmp",ios::binary));
 printf("eligible=%zu\n",todo.size());
 Farm farm(workers);
 ofstream out(string("map/v141/")+name+".tmp",ios::binary),csv(string("map/v141/")+name+".csv");
 csv<<"task,parent,white,black,ply,deadline,remaining_gaps,reuse,entries,total,failed_white,max_ply,closed_gaps,probes,no_mate,paused,resumed\n";
 int n=0,ok=0,expanded=0,reused=0;
 parallel129(0,todo.size(),[&](int index,tactics::Engine&q,int worker){
  slot135=worker;calls135=0;
  int j=todo.at(index);memo.clear();block=-1;deepest=0;rootLimit=0;finishCount=probeFail=active=0;
  vector<Proposal> proof;int gap=0,reuse=0;
  tag="map/v141/pieces/"+to_string(j+1);resumed=0;paused=false;
  until141=Clock::now()+chrono::seconds(argc>3?stoi(argv[3]):15);
  expand(j,q,proof,gap,reuse);
  auto [i,w,cap]=gaps135[j];
  lock_guard<mutex> lock(gate);
  if(!proof.empty()){
   save141(out,j+1,proof);ok++;
   if(proof.size()>1)expanded++;else if(proof.back().inner)reused++;
  }
  csv<<j+1<<","<<i<<","<<pt(w)<<","<<pt(base[i].move[w])<<","<<base[i].ply+2<<","<<cap<<","<<gap<<","<<reuse<<","<<proof.size()<<","<<(proof.empty()?0:proof.back().cap)<<","<<(block<0?"":pt(block))<<","<<deepest<<","<<finishCount<<","<<calls135<<","<<probeFail<<","<<paused<<","<<resumed<<"\n";
  if(++n%1==0||n==todo.size()){
   csv.flush();out.flush();require(csv&&out);
   printf("checked=%d closed=%d expanded=%d reused=%d open=%d\n",n,ok,expanded,reused,n-ok);
  }
 },farm.n);
}








