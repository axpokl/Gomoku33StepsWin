// Look for a short existing white4 subtree after changing only one white stone.
// Exclude the entire subtree on the first uncovered real defense.
#define TEMPLATE_LIB
#include "default.cpp"
struct Target{int w,b,v,lim;};
struct Try{int id,hole,added,t,w,v,m,n;};
struct Search{
 int limit,count=0;
 map<tuple<int,int,int>,int> memo;
 int visit(tactics::Engine&q,int id,int h,int x){
  auto key=make_tuple(id,h,x);auto it=memo.find(key);if(it!=memo.end())return it->second;
  const auto&r=lines.at(id);Board b=r.b;
  if(h>=0){require(b[h]==8&&!b[x]);b[h]=0;b[x]=8;}
  int high=0,done=0;
  // A failure on a non-default defense is common. Check those first.
  fill(q,b,1);
  for(int phase=0;phase<2;phase++)for(int w=0;w<225;w++)if(!b[w]){
   int v=w==h?x:w,child=r.link[v];if((child>0)!=(!phase))continue;
   int m=r.move[v],d=r.ply+2;require(r.cap[v]);int val=0;
   b[w]=8;
   if(!b[m]&&!won(b,w)){
    if(child){
     int t=child%8; b[w]=0;fill(q,b,-1);
     val=visit(q,child/8,(h<0||w==h)?-1:inv[t][h],(h<0||w==h)?-1:inv[t][x]);
     fill(q,b,1);
    }else{
     q.update(w,8);q.update(m,1);
     val=testWin(q,d,min(limit,int(r.cap[v])+2),r.order[v]).total;
     q.update(m,-1);q.update(w,-8);count++;
    }
   }
   b[w]=0;
   if(!val){fill(q,b,-1);return memo[key]=0;}
   high=max(high,val);done++;
  }
  fill(q,b,-1);require(done==225-r.ply&&high<=limit);return memo[key]=high;
 }
};
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 auto root=book.page(0);vector<Target> tasks;
 ifstream f(dest+"white4_pre_swap.csv");string l;require(getline(f,l));set<Key> seen;
 while(getline(f,l)){
  auto c=split(l);int w=z(c[0]),b=z(c[1]),v=z(c[2]),lim=stoi(c[5]);
  int low=w;for(int t=1;t<8;t++)low=min(low,transform(t,w));
  if(w!=low)continue;
  Board pos{};pos[w]=pos[v]=8;pos[112]=pos[b]=1;
  if(!seen.insert(canonical(pos)).second)continue;
  tasks.push_back({w,b,v,lim});
 }
 vector<vector<Try>> options(tasks.size());
 vector<int> rows(g.size());
 for(int k=int(g.size())-1;k>=0;k--){
  rows[k]=1;auto p=book.page(g[k].id);
  for(int j=0;j<225;j++)if(p.link[j]&&!delta[k][j])rows[k]=min(100000000,rows[k]+rows[ix.at(p.link[j]/8)]);
 }
 int all=0;
 for(int i=0;i<int(tasks.size());i++){
  auto [w,b,v,lim]=tasks[i];auto&list=options[i];set<tuple<int,int,int>> tried;
  for(int a=0;a<8;a++)for(int src=0;src<225;src++)if(src!=112&&transform(a,root.move[src])==b){
   int r=root.link[src],k=ix.at(r/8);auto p=book.page(r/8);
   int first=transform(a,src);bool same=first==w||first==v;
   int target=first==w?v:w;
   for(int j=0;j<225;j++)if(p.link[j]&&!delta[k][j]&&values[k][j]<=lim){
    int second=transform(a,transform(r%8,j));
    if(!same&&second!=w&&second!=v)continue;
    if(same&&second==target)continue;
    int code=p.link[j],id=code/8,t=-1;
    for(int u=0;u<8;u++)if(transform(u,17)==transform(a,transform(r%8,transform(code%8,17)))){t=u;break;}
    require(t>=0);
    int h=inv[t][same?second:first],x=inv[t][same?target:(second==v?w:v)],m=transform(a,transform(r%8,p.move[j]));
    if(m==w||m==v||g[ix.at(id)].pos[x]||!tried.emplace(id,h,x).second)continue;
    require(g[ix.at(id)].pos[h]==8);
    Board row{};row[w]=row[v]=8;row[112]=row[b]=row[m]=1;
    for(int o=0;o<225;o++)require(row[transform(t,o)]==(o==x?8:o==h?0:g[ix.at(id)].pos[o]));
    list.push_back({id,h,x,t,first,second,m,rows[ix.at(id)]});
   }
  }
  sort(list.begin(),list.end(),[](auto&x,auto&y){return x.n<y.n;});
  if(list.size()>110)list.resize(110);for(auto&c:list)collect(ix.at(c.id));all+=list.size();
 }
 printf("targets=%zu probes=%d rows=%zu\n",tasks.size(),all,lines.size());
 atomic<int> index{0},pass{0};mutex lock;ofstream out(dest+"probe.csv");
 out<<"white2,black3,white4,goal,id,hole,added,rotation,black5,total,rows,leaves\n";
 auto worker=[&](){
  auto ptr=make_unique<tactics::Engine>();
  for(;;){
   int i=index++;if(i>=int(tasks.size()))break;auto a=tasks[i];Try t{};int value=0,size=0,count=0;
   for(auto&c:options[i]){
    Search s{a.lim};int d=s.visit(*ptr,c.id,c.hole,c.added);
    if(d){value=d;t=c;size=s.memo.size();count=s.count;pass++;break;}
   }
   lock_guard<mutex> guard(lock);
   out<<pt(a.w)<<","<<pt(a.b)<<","<<pt(a.v)<<","<<a.lim<<","<<t.id<<","<<t.hole<<","<<t.added<<","<<t.t<<","<<(value?pt(t.m):"")<<","<<value<<","<<size<<","<<count<<endl;
   if(i%50==0)printf("task=%d found=%d\n",i,int(pass));
  }
 };
 vector<thread> workers;for(int i=0;i<9;i++)workers.emplace_back(worker);for(auto&t:workers)t.join();
 printf("probe_hits=%d/%zu\n",int(pass),tasks.size());
}

