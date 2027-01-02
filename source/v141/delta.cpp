#include "../v135/original_lines.hpp"

vector<Old> base;

struct Gap135 { int i,w,lim; };

vector<Gap135> gaps135;

mutex gate;



const string dest138="map/v141/last/";
const string dest137="map/v137/";

const string dest136="map/v136/";

const string dest135="map/v135/";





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

struct Check135{

 int kinds[4]{};
 int page=0,leaves=0,refs=0,visited=0;

 bool local=true,strict=true,conflict=false;

 map<Board,map<int,const Proposal*>> extra;

 vector<pair<const Proposal*,int>> orders;

 void verify(const Proposal&e,int ply,int deadline,tactics::Engine&q){

  int d=ply+2;

  require(e.d==d&&e.w>=0&&e.m>=0&&e.w<225&&e.m<225&&e.w!=e.m);

  require(!e.b[e.w]&&!e.b[e.m]&&d<=e.cap&&e.cap<=deadline&&e.cap%2);

  visited++;

  Board b=e.b;b[e.w]=8;require(!won(b,e.w));

  int wlWhite=target(b).cap;

  b[e.m]=1;

  int wlBlack=target(b).cap;

  if((wlWhite&&e.cap>wlWhite)||(wlBlack&&e.cap>wlBlack))strict=false;

  if(!e.inner){

      auto h=direct130(q,b,d,e.cap);

   if(h.total&&h.total>d){

    fill(q,b,1);q.order=h.order;

    auto start=Clock::now();int len=q.solve(min(12,e.cap-d),5000);

    auto elapsed=Clock::now()-start;

    if(len<2||len+d>e.cap||q.nodes>5000||elapsed>chrono::milliseconds(10))local=false;

    else{

     cert::Reader r{};r.end=q.out.data()+q.out.size();r.three=q.three;

     auto p=q.out.data();Byte stones[225];memcpy(stones,q.board,225);

     require(r.skip(p,len)==r.end&&r.replay(stones,p,len,true)<=len);

    }

    fill(q,b,-1);

   }

   if(!h.total)local=false; kinds[h.kind]++;

   orders.emplace_back(&e,h.order);

   leaves++;return;

  }

  require(!won(b,e.m));

  Ref ref(b);auto it=extra.find(b);

  if(it==extra.end()){

   require(ref.i>=0&&all[ref.i].upper<=e.cap);

   if(bad.at(ref.i))strict=false;

   refs++;return;

  }

  page++;

  int high=0;

  for(int w=0;w<225;w++)if(!b[w]){

   auto child=it->second.find(w);

   if(child==it->second.end()){

    int c=ref.cap(w);require(c>0&&c<=e.cap);high=max(high,c);

    if(badEdge.at(ref.i)[rot[ref.t][w]])strict=false;

    refs++;continue;

   }

   auto&edge=*child->second;

   verify(edge,d,e.cap,q);high=max(high,edge.cap);

  }

  require(high==e.cap);

 }

};

#include "large.hpp"
const string normdir141="map/v141/";
struct Tree{
 map<Board,map<int,Proposal>> pages;
 map<Board,int> done;
 vector<Proposal> clean;
 bool ok=true;
 int rebuild(Proposal e){
 if(!e.inner){clean.push_back(e);return e.cap;}
 auto b=e.b;b[e.w]=8;b[e.m]=1;
 auto it=pages.find(b);
 if(it==pages.end()){clean.push_back(e);return e.cap;}
 if(!done.count(b)){
  Ref ref(b);int high=0;
  for(int w=0;w<225;w++)if(!b[w]){
   auto child=it->second.find(w);
   int c=child==it->second.end()?ref.cap(w):rebuild(child->second);
   require(c);high=max(high,c);
  }
  done[b]=high;
 }
 if(done[b]>e.cap)ok=false;
 e.cap=done[b];clean.push_back(e);return e.cap;
 }
};
void norm25(){
 string l;map<int,string> jobs;map<int,int> round;
 ifstream j(normdir141+"round19jobs.csv");require(getline(j,l));string header=l;
 while(getline(j,l))jobs[stoi(split(l)[0])]=l;
 ifstream a(normdir141+"result/audit.csv");require(getline(a,l));
 while(getline(a,l)){auto c=split(l);if(stoi(c[1])==24&&c[10]=="0")round[stoi(c[0])]=stoi(c[1]);}
 ofstream out(normdir141+"round25.tmp",ios::binary),log(normdir141+"round25.csv"),tasks(normdir141+"round25jobs.csv");
 log<<"task,source,before,after,old_cap,new_cap,ok\n";tasks<<header<<"\n";
 for(int r:{24}){
  ifstream f(normdir141+"round"+to_string(r)+".tmp",ios::binary);int id;vector<Proposal> v;
  while(get141(f,id,v))if(round.count(id)&&round.at(id)==r){
   Tree tree;
   for(int i=0;i+1<v.size();i++){
    auto&e=v[i];auto&row=tree.pages[e.b];auto it=row.find(e.w);
    if(it==row.end()||tie(e.cap,e.inner,e.m)<tie(it->second.cap,it->second.inner,it->second.m))row[e.w]=e;
   }
   int high=tree.rebuild(v.back());
   log<<id<<","<<r<<","<<v.size()<<","<<tree.clean.size()<<","<<v.back().cap<<","<<high<<","<<tree.ok<<"\n";
   if(tree.ok){tasks<<jobs.at(id)<<"\n";save141(out,id,tree.clean);}
  }
 }
}

int main(int argc,char**argv){

 setbuf(stdout,nullptr);start130();

 base=read("v90_variant_wl_v88_reselected_v90_base.csv");

 ifstream in(dest135+"missing.csv");string line;require(getline(in,line));

 while(getline(in,line)){

  auto c=split(line);int i=stoi(c[0]),w=z(c[2]),lim=stoi(c[4]);

  require(base.at(i).move[w]==z(c[3])&&lim==base[i].cap[w]&&!base[i].link[w]);

  gaps135.push_back({i,w,lim});

 }



  indexLimits();readWl();

 vector<Board> raw135(base.size());

 ofstream changed(dest138+"source_limits.csv");

 changed<<"id,white,old_limit,wl_parent,wl_white,wl_black,effective\n";

 int reduced=0;

 for(int i=0;i<base.size();i++){

  auto&a=base[i];int p=target(a.pos).cap;

  for(int w=0;w<225;w++)if(!a.pos[w]){

   Board b=a.pos;b[w]=8;int u=target(b).cap;

   b[a.move[w]]=1;int v=target(b).cap;

   int value=min({int(a.cap[w]),p?p:33,u?u:33,v?v:33});

   raw135[i][w]=value;

   if(value<a.cap[w]){

    reduced++;

    changed<<i<<","<<pt(w)<<","<<int(a.cap[w])<<","<<p<<","<<u<<","<<v<<","<<value<<"\n";

   }

  }

 }

 printf("v90_edges_above_wl=%d\n",reduced);

 // Keep the original task IDs stable, including old gaps with tighter ancestors.

 vector<Board> rerun(base.size());

 ifstream limits(dest135+"inherited.csv");require(getline(limits,line));

 while(getline(limits,line)){

  auto c=split(line);

  int i=stoi(c[0]),w=z(c[1]),v=stoi(c[4]),id=stoi(c[7]);

  require(v<=raw135.at(i)[w]&&base[i].cap[w]==stoi(c[3]));

  raw135[i][w]=v;

  if(id){

   auto&t=gaps135.at(id-1);

   require(t.i==i&&t.w==w);t.lim=v;

  }else if(!stoi(c[8])){

   if(int total=stoi(c[6])){require(total<=v);rerun[i][w]=total;}

   else gaps135.push_back({i,w,v});

  }

 }

 require(gaps135.size()==25167);

 vector<int> rate135(gaps135.size()+1,-1);

 vector<int> actual(gaps135.size()+1);

 vector<int> candidate(gaps135.size()+1),admit(candidate.size()),strict(candidate.size());

 auto engine=make_unique<tactics::Engine>();

 ofstream counts(dest138+"classes.csv");counts<<"task,round,five,vcf,vct,no_hit\n";
 ofstream report(dest138+"audit.csv"),orders(dest138+"orders.csv");

 report<<"task,round,parent,white,black,deadline,total,pages,tactics,book_refs,local_pass,wl_pass,rapfi_entry,conflict\n";

 orders<<"task,edge,order\n";

  // Add a higher-budget fixed-move confirmation only on the exact starting board.

 map<int,pair<int,Board>> renewed;

 ifstream previous(dest136+"opening31.csv");require(getline(previous,line));

 int former=0;

 while(getline(previous,line)){

  auto c=split(line);if(c[1]!="engine_failed")continue;

  former++;int task=stoi(c[0]),total=stoi(c[4]);

  if(total)renewed[task]={total,decode130(c[9])};

 }

 require(former==8&&renewed.size()==8);

 map<int,vector<string>> replacements;
 ifstream job18("map/v140/round18jobs.csv");require(getline(job18,line));
 while(getline(job18,line)){auto c=split(line);replacements[stoi(c[0])]=c;}
 ofstream replacementsOut(dest138+"replacement.csv");
 replacementsOut<<"task,old,actual,local,cap,path\n";
 const string prev="map/v141/result/";
 ifstream pa(prev+"audit.csv");require(getline(pa,line));
 while(getline(pa,line)){
  auto c=split(line);int id=stoi(c[0]);candidate[id]=stoi(c[1]);rate135[id]=stoi(c[12]);actual[id]=stoi(c[6]);strict[id]=stoi(c[10])&&stoi(c[11]);admit[id]=strict[id]&&rate135[id]==1;
  report<<line<<"\n";
 }
 auto carry=[&](string name,ofstream&f){
 ifstream old(prev+name+".csv");require(getline(old,line));while(getline(old,line))f<<line<<"\n";
 };
 carry("classes",counts);carry("orders",orders);carry("replacement",replacementsOut);
 norm25();
 ifstream normal("map/v141/round25.csv");require(getline(normal,line));
 ofstream gate25("map/v141/round25entryadmission.csv");gate25<<"source,entries,rejected,admitted\n";
 while(getline(normal,line)){auto c=split(line);int id=stoi(c[0]);require(rate135[id]==1&&actual[id]==stoi(c[5])&&stoi(c[6]));gate25<<id<<",1,0,1\n";}
 gate25.close();
 int rounds=argc>1?stoi(argv[1]):17;require(rounds>=5&&rounds<=25);

 for(int n=25;n<=rounds;n++){

  const string& folder=n<=5?dest135:n<=7?dest136:n>=19?string("map/v141/"):n>=17?string("map/v140/"):dest137;

  

  if(n==5){

   ifstream latest(dest135+"round5.csv");

   string row;int cnt=0;

   require(getline(latest,row));while(getline(latest,row))if(split(row).size()==10)cnt++;

   if(cnt!=8860){printf("round=5 partial checkpoint %d/8860, deferred\n",cnt);continue;}

  }

  if(n>=17){
   while(n!=25&&!ifstream((n>=19?string("map/v141/"):string("map/v140/"))+"ready"+to_string(n)))Sleep(1000);
  }
  string name="round"+to_string(n);

  ifstream bin(folder+name+".tmp",ios::binary);require(bin);

  ifstream status(folder+name+(n>=14?"entryadmission.csv":"admission.csv"));

  map<int,int> admitted;

  if(getline(status,line))while(getline(status,line)){

   auto c=split(line);admitted.emplace(stoi(c[0]),stoi(c[3]));

  }

  // A checkpoint covers a whole tree only when every fixed black move has passed.

  if(admitted.empty()){

   ifstream results(folder+name+"fixed.csv");

   vector<int> found,limits,ply;

   if(getline(results,line))while(getline(results,line)){

    auto c=split(line);if(c.size()!=7)break;

    require(stoi(c[0])==found.size());

    found.push_back(stoi(c[3]));limits.push_back(stoi(c[2]));ply.push_back(stoi(c[1]));

   }

   unordered_map<Key,int,Hash> cache;

   vector<int> tight;

   int task;vector<Proposal> moves;

   ifstream src(folder+name+".tmp",ios::binary);

   while(get141(src,task,moves)){

    int state=1;

    for(auto&e:moves){

     Board b=e.b;b[e.w]=8;b[e.m]=1;

     auto item=cache.emplace(canonical(b),cache.size());

     if(item.second)tight.push_back(e.cap);

     int idx=item.first->second;

     tight[idx]=min(tight[idx],e.cap);

     if(idx>=found.size())state=min(state,-1);

     else{

      require(ply[idx]==e.d);

      if(!found[idx]||found[idx]>e.cap)state=min(state,0);

     }

    }

    admitted.emplace(task,state);

   }

   require(found.size()<=tight.size());

   for(int i=0;i<found.size();i++)require(limits[i]==tight[i]);

  }

  int id,count=0,local=0,inTime=0,accepted=0,leaves=0,reused=0,pages=0;

  vector<Proposal> proof;

  while(get141(bin,id,proof)){

   auto [i,w,lim]=gaps135.at(id-1);auto&a=base[i];

   const auto&top=proof.back();

   require((!candidate.at(id)||(n>=8&&!admit[id]))&&top.b==a.pos&&top.w==w&&(n==3||n==18||n==20||top.m==a.move[w]));

   if(n==18||n==20){
    if(n==20&&!replacements.count(id)){
     ifstream job20(string("map/v141/")+"round20jobs.csv");require(getline(job20,line));
     while(getline(job20,line)){auto c=split(line);require(!replacements.count(stoi(c[0])));replacements[stoi(c[0])]=c;}
    }
    auto c=replacements.at(id);auto seq=split(c[2],' ');
    auto bb=a.pos;bb[w]=8;bb[a.move[w]]=1;
    int t=orientation(decode130(c[2]),bb);
    int actual=rot[inv129[t]][top.m];auto opts=split(c[6],' ');
    require(rot[t][z(seq.back())]==a.move[w]&&find(opts.begin(),opts.end(),pt(actual))!=opts.end());
    replacementsOut<<id<<","<<seq.back()<<","<<pt(actual)<<","<<pt(top.m)<<","<<top.cap<<","<<c[2].substr(0,c[2].find_last_of(' ')+1)<<pt(actual)<<"\n";
   }
   Check135 test;

   for(int j=0;j+1<proof.size();j++){

    auto&e=proof[j];auto entry=test.extra[e.b].emplace(e.w,&e);

    if(!entry.second){

     auto prior=entry.first->second;

     if(prior->m!=e.m||prior->cap!=e.cap||prior->inner!=e.inner)test.conflict=true;

    }

   }

   if(test.conflict)test.local=false;

   else{

    test.verify(top,a.ply,a.cap[w],*engine);

    if(top.cap>raw135[i][w])test.strict=false;

    require(test.visited>=proof.size());

   }

      int rate=admitted.count(id)?admitted[id]:-1;

   if(n==1&&rate==0&&renewed.count(id)){

    Board last=top.b;last[top.w]=8;last[top.m]=1;

    auto [total,board]=renewed.at(id);

    require(proof.size()==1&&top.d==3&&lim==33&&total<=top.cap&&canonical(last)==canonical(board));

    rate=1;

   }

   rate135[id]=rate;candidate[id]=n;actual[id]=top.cap;

   strict[id]=test.local&&test.strict;

   admit[id]=strict[id]&&rate==1;

   count++;local+=test.local;inTime+=strict[id];accepted+=admit[id];

   leaves+=test.leaves;pages+=test.page;reused+=test.refs;

   counts<<id<<","<<n<<","<<test.kinds[1]<<","<<test.kinds[2]<<","<<test.kinds[3]<<","<<test.kinds[0]<<"\n";
   report<<id<<","<<n<<","<<i<<","<<pt(w)<<","<<pt(top.m)<<","<<lim<<","<<top.cap<<","<<test.page<<","<<test.leaves<<","<<test.refs<<","<<test.local<<","<<test.strict<<","<<rate<<","<<test.conflict<<"\n";

   for(auto [ptr,order]:test.orders)if(order&&test.local&&test.strict&&rate==1)orders<<id<<","<<(ptr-proof.data())<<","<<order<<"\n";

  }

  require(bin.eof()&&report&&orders);

  printf("round=%d tasks=%d rechecked=%d strict=%d admitted=%d pages=%d tactics=%d refs=%d\n",n,count,local,inTime,accepted,pages,leaves,reused);

 }

 vector<Board> pool(base.size()),ready(base.size()),orderOnly(base.size());

 ifstream passed(dest135+"verified.dat",ios::binary);require(passed);

 for(int i=0;i<base.size();i++){

  Board kind{},order{};

  for(auto b:{&pool[i],&kind,&order})require(passed.read((char*)b->data(),225));

  for(int w=0;w<225;w++){

   if(base[i].link[w])pool[i][w]=0;

   require(pool[i][w]<=base[i].cap[w]);

   if(pool[i][w]>raw135[i][w])pool[i][w]=0;

   if(rerun[i][w])pool[i][w]=rerun[i][w];

  }

 }

 ready=orderOnly=pool;

 ofstream pending(dest138+"pending.csv");

  vector<string> routes(gaps135.size()+1);

 for(string file:{"routes.csv","inherited.csv"}){

  ifstream paths(dest135+file);string row;require(getline(paths,row));

  int fresh=24354;

  while(getline(paths,row)){

   auto c=split(row);

   if(file=="routes.csv")routes.at(stoi(c[0]))=c[5];

   else if(!stoi(c[7])&&!stoi(c[8])&&!stoi(c[6]))routes.at(++fresh)=c[9];

  }

 }

 pending<<"task,parent,white,black,deadline,reason,path\n";

 int unresolved=0,waiting=0,conflict=0;

 for(int id=1;id<candidate.size();id++){

  auto [i,w,lim]=gaps135[id-1];require(!pool[i][w]);

  require(lim==raw135[i][w]);

  if(!candidate[id])unresolved++;

  else if(!strict[id])conflict++;

  else{

   pool[i][w]=actual[id];

   if(candidate[id]!=3&&candidate[id]!=18&&candidate[id]!=20)orderOnly[i][w]=actual[id];

   if(admit[id]){ready[i][w]=actual[id];continue;}

   waiting++;

  }

  require(!routes[id].empty());

  pending<<id<<","<<i<<","<<pt(w)<<","<<pt(base[i].move[w])<<","<<lim<<","<<(!candidate[id]?"search":!strict[id]?"recheck":rate135[id]==0?"engine_failed":"engine")<<","<<routes[id]<<"\n";

 }

 printf("unresolved=%d recheck=%d engine_gate=%d\n",unresolved,conflict,waiting);

 ofstream summary(dest138+"parents.csv"),openings(dest138+"root.csv");

 summary<<"id,ply,deadline,legal,original_pending,candidate_pending,admitted_pending\n";

 openings<<"white,black,deadline,original_bound,candidate_bound,admitted_bound\n";

 for(int d=31;d>=1;d-=2)for(int i=0;i<base.size();i++)if(base[i].ply==d){

  auto&a=base[i];

  int count[3]{},n=0;

  for(auto v:{&orderOnly,&pool,&ready}){

   for(int w=0;w<225;w++)if(!a.pos[w]){

    require(a.cap[w]>0&&a.cap[w]<=a.lim);

    if(int l=a.link[w]){

     auto&child=v->at(l/8);

     if(std::count(child.begin(),child.end(),0)==d+2){

      int upper=*max_element(child.begin(),child.end());

      if(upper<=raw135[i][w])v->at(i)[w]=upper;

     }

    }

    require(v->at(i)[w]<=a.cap[w]);

    count[n]+=!v->at(i)[w];

   }

   n++;

  }

  summary<<i<<","<<d<<","<<a.lim<<","<<225-d<<","<<count[0]<<","<<count[1]<<","<<count[2]<<"\n";

  if(!i)for(int w=0;w<225;w++)if(!a.pos[w])

   openings<<pt(w)<<","<<pt(a.move[w])<<","<<int(a.cap[w])<<","<<int(orderOnly[i][w])<<","<<int(pool[i][w])<<","<<int(ready[i][w])<<"\n";

 }

  require(report&&summary&&pending&&orders&&openings);

 ofstream state(dest138+"bound.dat",ios::binary);

 for(auto&b:ready)state.write((char*)b.data(),225);

 state.close();require(state.good());

}
































