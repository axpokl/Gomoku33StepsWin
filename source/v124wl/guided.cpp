// Search inside the failed lines only. Consult the engine again when
// a defense leaves a non-tactical black choice. Every accepted child must
// still be a real move with its own bounded tactical proof or all replies.
#define GUIDED_LIBRARY
#include "guide.cpp"
#undef GUIDED_LIBRARY
struct Guided : Search{
 int orientation=0;
 Guide ai;int asks=0,attempts=0;Clock::time_point end;
 int attack(int d,int pref,const string&path){
  if(d>31||q.set[40].n||Clock::now()>=end||result.size()>35000)return 0;
  if(auto v=solve(d,0,pref,path))return v;
  if(d>=29||q.fivepoint(32)==-2)return 0;
  // If there is no tactical finish, a forcing block is often unique.
  int key=q.fivepoint(32);
  if(key<0){
   Board b{};for(int j=0;j<225;++j)b[j]=q.board[j];
   int white=-1;for(int j=0;j<225;j++)if(b[j]==8){white=j;break;}
   require(white>=0);b[white]=0;
   Board rotated{};for(int j=0;j<225;j++)rotated[transform(orientation,j)]=b[j];
   auto a=ai.suggest(rotated,transform(orientation,white),d-1);asks++;key=-1;
   if(a.move>=0)for(int j=0;j<225;j++)if(transform(orientation,j)==a.move){key=j;break;}
  }
  if(key>=0&&key!=pref){
   q.update(key,1);auto h=testWin(q,d,lim);q.update(key,-1);
   if(h.total){result.push_back(path+pt(key)+","+to_string(h.total)+","+to_string(h.order));return h.total;}
  }
  auto opts=moves(key,false,200);
  int number=0;for(auto [prio,m]:opts){
   if(Clock::now()>=end||++number>3)break;
   auto saved=result.size();string stem=path+pt(m);attempts++;
   q.update(m,1);auto whites=moves(-1,true);
   require(whites.size()==225-d);
   int best=-1,count=0,top=0,frequency[225]{},high=0;
   for(auto [risk,w]:whites){
    auto mark=result.size();auto part=stem+pt(w);
    q.update(w,8);int val=attack(d+2,best,part);q.update(w,-8);
    if(!val)break;
    char* token=result.at(mark).data()+part.size();int reply=tactics::coord(token);
    if(++frequency[reply]>top){best=reply;top=frequency[reply];}
    high=max(high,val);count++;
   }
   q.update(m,-1);if(count==225-d)return high;result.resize(saved);
  }
  return 0;
 }
};
#ifndef PAIR_CHECK
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();timeBeginPeriod(1);
 string line;ifstream f(folder+"status.csv");require(getline(f,line));
 while(getline(f,line)){
  auto c=split(line);auto&e=todo.at(lookup.at({ix.at(stoi(c[0])),z(c[2])}));e.total=stoi(c[7]);
 }
 vector<int> work;set<int> visited;
 auto mark=[&](auto&&self,int i)->void{
  auto&e=todo[i];if(e.total||!visited.insert(i).second)return;int d=g[e.k].d;
  if(d>=9&&d<=15)work.push_back(i);
  if(e.child>=0)for(int j=0;j<225;++j)if(values[e.child][j]>31)self(self,lookup.at({e.child,j}));
 };
 for(auto [k,w]:focus)mark(mark,lookup.at({k,w}));
 sort(work.begin(),work.end(),[](int a,int b){return abs(g[todo[a].k].d-11)<abs(g[todo[b].k].d-11);});
 ofstream out(folder+"guided.csv");out<<"id,path,total,order\n";
 atomic<int> cur{0};mutex guard;vector<thread> threads;
 printf("guiding=%zu\n",work.size());
 for(int t=0;t<12;t++)threads.emplace_back([&](){
  auto q=make_unique<Guided>();
  for(;;){
   int j=cur++;if(j>=int(work.size()))return;auto&e=todo[work[j]];auto&u=g[e.k];
   q->lim=31;q->result.clear();q->asks=q->attempts=0;
   fill(q->q,u.pos,1);q->q.update(e.w,8);
   q->end=Clock::now()+chrono::seconds(u.d<=13?55:20);
   e.total=q->attack(u.d+2,e.m,pt(e.w));
   q->q.update(e.w,-8);fill(q->q,u.pos,-1);
   lock_guard<mutex> lock(guard);
   if(e.total){for(auto&r:q->result)out<<u.id<<","<<r<<"\n";out.flush();}
   printf("id=%d w=%s ply=%d calls=%d branches=%d result=%d leaves=%zu\n",u.id,pt(e.w).c_str(),u.d,q->asks,q->attempts,e.total,q->result.size());
  }
 });
 for(auto&t:threads)t.join();timeEndPeriod(1);require(out);
 for(int i=int(todo.size())-1;i>=0;--i)if(!todo[i].total)inherited(todo[i]);
 int restored=0;for(auto [k,w]:focus){int total=todo[lookup.at({k,w})].total;restored+=!!total;printf("white4=%s limit=%d\n",pt(w).c_str(),total);}
 printf("restored=%d/%zu\n",restored,focus.size());return 0;
}
#endif
