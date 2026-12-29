// Reuse a complete template after a white-stone exchange. Keep its response if
// it still works, otherwise find a new one on the real board. A successful
// subtree is serialized before the independent Rapfi/VCT verification.
#define TEMPLATE_LIB
#include "../v123/default.cpp"
const string outputPath="map/v124/";
struct Target{int w,b,v,lim;};
struct Try{int id,hole,added,t,w,v,m,n;};
int answer(tactics::Engine&q,int d,int lim,int prefer,int&total){
 if(q.set[40].n)return -1;
 if(q.set[4].n){total=d;return *q.gaps(q.set[4].ids[0]);}
 int forced=q.fivepoint(32);if(forced==-2||lim<d+2)return -1;
 auto test=[&](int m){
  if(m<0||q.board[m]||(forced>=0&&forced!=m))return false;
  q.update(m,1);auto h=testWin(q,d,lim);q.update(m,-1);
  if(!h.total)return false;total=h.total;return true;
 };
 if(test(prefer))return prefer;
 if(forced>=0)return test(forced)?forced:-1;
 q.nodes=0;q.cut=false;q.budget=5000;q.three=true;q.order=0;
 q.out.clear();q.saved.clear();++q.epoch;
 int v=q.attack(min(13,lim-d+1),nullptr);
 if(v>0&&!q.out.empty()){
  int move=q.out.front();if(test(move))return move;
 }
 // Also try a non-forcing first black move, followed by a strict VCT.
 int score[225]{};
 for(int n:{3,2})for(int i=0;i<q.set[n].n;i++){
  auto*a=q.gaps(q.set[n].ids[i]);for(int j=0;j<5-n;j++)score[a[j]]+=n==3?10:1;
 }
 for(int i=0;i<10;i++){
  int m=max_element(score,score+225)-score;if(!score[m])break;
  score[m]=0;if(m!=prefer&&test(m))return m;
 }
 return -1;
}

struct Search{
 int limit,count=0,fix=0;
 map<tuple<int,int,int>,int> memo;
 vector<Row> tree;
 int visit(tactics::Engine&q,int id,int h,int x){
  auto key=make_tuple(id,h,x);auto it=memo.find(key);if(it!=memo.end())return it->second;
  const auto&r=lines.at(id);Board b=r.b;
  if(h>=0){require(b[h]==8&&!b[x]);b[h]=0;b[x]=8;}
  if(tree.size()>55||count>12500)return 0;
  Row row{};row.b=b;row.ply=r.ply;
  int high=0,done=0,reuse[225]{},pref=-1;
  fill(q,b,1);
  for(int phase=0;phase<2;phase++)for(int w=0;w<225;w++)if(!b[w]){
   int v=w==h?x:w,child=r.link[v];if((child>0)!=(!phase))continue;
   int m=r.move[v],d=r.ply+2;require(r.cap[v]);int val=0;
   b[w]=8;bool legal=!won(b,w),available=!b[m];b[w]=0;
   if(legal&&available&&child&&d<limit){
    int t=child%8;fill(q,b,-1);
    int sub=visit(q,child/8,(h<0||w==h)?-1:inv[t][h],(h<0||w==h)?-1:inv[t][x]);
    fill(q,b,1);
    if(sub){val=*max_element(tree.at(sub-1).cap.begin(),tree.at(sub-1).cap.end());row.link[w]=sub*8+t;}
   }
   if(legal&&!val&&d<=limit){
    q.update(w,8);count++;
    if(available){
     q.update(m,1);
     auto hit=testWin(q,d,limit,r.order[v]);
     q.update(m,-1);val=hit.total;row.order[w]=hit.order;
    }
    if(!val){
     m=answer(q,d,limit,pref,val);
     if(m>=0){require(val);fix++;}else val=0;
    }
    q.update(w,-8);
   }
   if(!val){fill(q,b,-1);return memo[key]=0;}
   row.move[w]=m;row.cap[w]=val;high=max(high,val);done++;
   ++reuse[m];if(pref<0||reuse[m]>reuse[pref])pref=m;
  }
  fill(q,b,-1);require(done==225-r.ply&&high<=limit);tree.push_back(row);
  return memo[key]=int(tree.size());
 }
};
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 auto root=book.page(0);vector<Target> tasks;
 ifstream f(dest+"white4_pending.csv");string l;require(getline(f,l));set<Key> seen;
 while(getline(f,l)){
  auto c=split(l);int w=z(c[0]),b=z(c[1]),v=z(c[2]),lim=stoi(c[5]);
  int low=w;for(int t=1;t<8;t++)low=min(low,transform(t,w));
  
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
   for(int j=0;j<225;j++)if(p.link[j]&&!delta[k][j]&&values[k][j]<=lim+2){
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
  if(list.size()>144)list.resize(144);for(auto&c:list)collect(ix.at(c.id));all+=list.size();
 }
 printf("targets=%zu probes=%d rows=%zu\n",tasks.size(),all,lines.size());
 atomic<int> index{0},pass{0};mutex lock;ofstream out(outputPath+"probe.csv");ofstream plans(outputPath+"plans.dat",ios::binary);
 out<<"white2,black3,white4,goal,id,hole,added,rotation,black5,total,rows,checks,fixed,subroot\n";
 auto worker=[&](){
  auto ptr=make_unique<tactics::Engine>();
  for(;;){
   int i=index++;if(i>=int(tasks.size()))break;auto a=tasks[i];Try t{};int value=0,size=0,count=0,rootID=0,fix=0;vector<Row> selected;
   for(auto&c:options[i]){
    Search s{a.lim};int d=s.visit(*ptr,c.id,c.hole,c.added);
    if(d){rootID=d;selected=move(s.tree);auto& rr=selected.at(d-1);value=*max_element(rr.cap.begin(),rr.cap.end());t=c;size=selected.size();count=s.count;fix=s.fix;pass++;break;}
   }
   lock_guard<mutex> guard(lock);
   if(value)require(plans.write((char*)selected.data(),sizeof(Row)*size));
   out<<pt(a.w)<<","<<pt(a.b)<<","<<pt(a.v)<<","<<a.lim<<","<<t.id<<","<<t.hole<<","<<t.added<<","<<t.t<<","<<(value?pt(t.m):"")<<","<<value<<","<<size<<","<<count<<","<<fix<<","<<rootID<<endl;
   if(i%25==0)printf("task=%d found=%d\n",i,int(pass));
  }
 };
 vector<thread> workers;for(int i=0;i<15;i++)workers.emplace_back(worker);for(auto&t:workers)t.join();
 plans.close();require(plans&&out);printf("probe_hits=%d/%zu\n",int(pass),tasks.size());
}



