// A second try with a different evaluation orientation, keeping all strict tests.
#include "guided.cpp"
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();prepare();timeBeginPeriod(1);
 ofstream save(folder+"search.csv"),out(folder+"guided.csv"),empty(folder+"retry.csv");
 for(auto f:{&save,&out,&empty})*f<<"id,path,total,order\n";
 string l;
 vector<string> input={"map/v125/search.csv","map/v125/retry.csv","map/v125focus/retry.csv","map/v125focus/guided.csv"};
#ifdef TAIL_CHECK
 input={"map/v125pair/search.csv","map/v125pair/guided.csv"};
#endif
 for(string file:input){
  ifstream prev(file);require(getline(prev,l));set<int> touched;
  while(getline(prev,l)){
   auto c=split(l);char*p=c[1].data();auto key=make_pair(ix.at(stoi(c[0])),tactics::coord(p));
   if(!lookup.count(key))continue;
   int idx=lookup.at(key);auto&e=todo[idx];
   if(e.total&&!touched.count(idx))continue;
   touched.insert(idx);e.total=max(e.total,stoi(c[2]));require(e.total<=31);save<<l<<"\n";
  }
 }
 save.close();empty.close();require(save&&empty);
 auto propagate=[](){for(int i=int(todo.size())-1;i>=0;i--)if(!todo[i].total)inherited(todo[i]);};
 propagate();
 vector<int> work;set<int> seen;
 auto mark=[&](auto&&self,int i)->void{
  auto&e=todo[i];if(e.total||!seen.insert(i).second)return;int d=g[e.k].d;
  #ifdef TAIL_CHECK
  if(d>=11&&d<=19)work.push_back(i);
#else
  if(d>=7&&d<=13)work.push_back(i);
#endif
  if(e.child>=0)for(int j=0;j<225;++j)if(values[e.child][j]>31)self(self,lookup.at({e.child,j}));
 };
 for(auto [k,w]:focus)mark(mark,lookup.at({k,w}));
 stable_sort(work.begin(),work.end(),[](int i,int j){return abs(g[todo[i].k].d-11)<abs(g[todo[j].k].d-11);});
 printf("chains=%zu\n",work.size());mutex lock;
 for(int round=0;round<2;round++){
  atomic<int> cur{0};vector<thread> ts;
  for(int i=0;i<10;i++)ts.emplace_back([&](){
   auto s=make_unique<Guided>();
   for(;;){
    int j=cur++;if(j>=work.size())return;
    auto&e=todo[work[j]];auto&u=g[e.k];if(e.total)continue;
    s->lim=31;s->result.clear();s->asks=s->attempts=0;s->orientation=round?7:3;
    #ifdef TAIL_CHECK
    s->orientation=round?6:1;
#endif
    fill(s->q,u.pos,1);s->q.update(e.w,8);
    s->end=Clock::now()+chrono::seconds(u.d>=17?12:u.d<9?20:45);
    e.total=s->attack(u.d+2,e.m,pt(e.w));s->q.update(e.w,-8);fill(s->q,u.pos,-1);
    lock_guard<mutex> guard(lock);
    if(e.total){for(auto&r:s->result)out<<u.id<<","<<r<<"\n";out.flush();}
    printf("round=%d id=%d w=%s ply=%d calls=%d result=%d leaves=%zu\n",round,u.id,pt(e.w).c_str(),u.d,s->asks,e.total,s->result.size());
   }
  });
  for(auto&t:ts)t.join();propagate();
  work.clear();seen.clear();for(auto [k,w]:focus)mark(mark,lookup.at({k,w}));
  if(work.empty())break;
 }
 timeEndPeriod(1);int passed=0;
 for(auto [k,w]:focus){int n=todo[lookup.at({k,w})].total;passed+=!!n;printf("white4=%s total=%d\n",pt(w).c_str(),n);}
 printf("restored=%d/%zu\n",passed,focus.size());require(out);
}
