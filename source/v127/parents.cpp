#include "positions.hpp"
#include "transfer.hpp"
struct Route{
 int m,source,total,kind,weight;Set127 ok;
};
struct Summary127{
 int id,d,n,tries=0,pass=0,used=0,quick=0,multi=0,alt=0,old=0,same=0,change=0,more=0,withAlt=0;
 int high=0,nodes=0,us=0;
 Set127 matched,retain;
 vector<Byte> saved;
};
void analyze(tactics::Engine&q,const Position&u,Summary127&out){
 auto pg=book.page(u.id);auto&r=out;
 r.id=u.id;r.d=u.ply;r.n=225-u.ply;
 Set127 legal;int minCap[225]{},freq[225]{},d=r.d+2;
 vector<int> actions;
 for(int w=0;w<225;w++)if(pg.cap[w]){
  legal.set(w);int m=pg.move[w];
  if(!freq[m]++)actions.push_back(m);
  if(!minCap[m]||pg.cap[w]<minCap[m])minCap[m]=pg.cap[w];
 }
 r.tries=actions.size();require(legal.count()==r.n);
 stable_sort(actions.begin(),actions.end(),[&](int a,int b){
  return minCap[a]!=minCap[b]?minCap[a]<minCap[b]:freq[a]>freq[b];
 });
 fill(q,u.b,1);
 vector<Route> plans;
 auto candidate=[&](int m,int source,int goal,int order=0){
  auto a=solve127(q,m,d,goal,legal,order);
  if(!a.total)return false;
  r.pass++;r.nodes=max(r.nodes,a.nodes);r.us=max(r.us,a.us);r.high=max(r.high,a.total-d);
  auto ok=a.valid;
  for(int w=0;w<225;w++)if(pg.cap[w]<a.total)ok.reset(w);
  // An answer to a single defense does not compress two branches.
  if(ok.count()>=2)plans.push_back({m,source,a.total,a.kind,int(ok.count()),ok});
  return true;
 };
 for(int m:actions){
  // Test each distinct previously played black response. Do not drop
  // slower lines simply because the quickest black move was found.
  if(!candidate(m,0,minCap[m])&&minCap[m]<min(u.upper,d+12))
   candidate(m,0,u.upper);
 }
 // Also look for independent choices that the published book never uses.
 // The attack search only orders moves. A candidate must pass solve127.
 Set127 existing;
 for(auto&a:plans)existing|=a.ok;
 if(existing!=legal){
  int spare=-1;
  for(int j=0;j<q.set[4].n;j++){
   int m=*q.gaps(q.set[4].ids[j]);if(!freq[m]){spare=m;break;}
  }
  if(spare<0&&u.upper>=d+2&&!q.set[4].n){
   q.nodes=0;q.budget=350;q.cut=false;q.out.clear();q.saved.clear();q.three=true;q.order=0;++q.epoch;
   if(q.attack(min(13,u.upper-d+1),nullptr)>0&&!q.out.empty()&&!freq[q.out[0]])spare=q.out[0];
   if(spare<0){
    int score[225]{},best=0;
    for(int s:{3,2})for(int j=0;j<q.set[s].n;j++){
     auto holes=q.gaps(q.set[s].ids[j]);
     for(int t=0;t<5-s;t++){
      int m=holes[t];if(!freq[m]&&(score[m]+=s==3?100:1)>best){best=score[m];spare=m;}
     }
    }
   }
  }
  if(spare>=0){r.alt++;candidate(spare,1,u.upper);}
 }
 fill(q,u.b,-1);
 stable_sort(plans.begin(),plans.end(),[](auto&a,auto&b){
  if(a.source!=b.source)return a.source<b.source;
  if(a.total!=b.total)return a.total<b.total;
  return a.weight>b.weight;
 });
 for(auto&a:plans){
  if(!a.source){if(!r.quick)r.quick=a.weight;r.multi++;}
  auto fresh=a.ok&~r.matched;
  if(!a.source)r.old+=(int)fresh.count();else r.more+=(int)fresh.count();
  if(fresh.any()){
   r.used++;r.saved.push_back(a.m);r.saved.push_back(a.total);r.saved.push_back(a.kind);
   for(int j=0;j<225;j+=8){
    int byte=0;for(int k=0;k<8&&k+j<225;k++)if(fresh[j+k])byte|=1<<k;
    r.saved.push_back(byte);
   }
  }
  r.matched|=a.ok;
  for(int w=0;w<225;w++)if(a.ok[w]&&pg.move[w]==a.m)r.retain.set(w);
 }
 r.same=r.retain.count();r.withAlt=r.matched.count();r.change=r.withAlt-r.same;
 require(r.old+r.more==r.withAlt&&r.withAlt<=r.n&&r.old>=r.quick&&r.same<=r.old);
}
int main(int argc,char**argv){
 loadPositions();int step=argc>1?atoi(argv[1]):1;require(step>=1);
 const string path=step>1?"map/v127/sample_":"map/v127/";
 vector<Summary127> rows((all.size()+step-1)/step);atomic<int> cursor{0},finished{0};
 vector<thread> crew;auto begin=Clock::now();
 for(int k=0;k<17;k++)crew.emplace_back([&]{
  auto q=make_unique<tactics::Engine>();
  for(;;){
   int i=cursor++;if(i>=rows.size())break;analyze(*q,all[i*step],rows[i]);
   int n=++finished;if(n%25000==0)printf("completed=%d sec=%.1f\n",n,chrono::duration<double>(Clock::now()-begin).count());
  }
 });
 for(auto&t:crew)t.join();
 ofstream f(path+"routes.dat",ios::binary),t(path+"depth.csv"),un(path+"uncovered.csv");
 t<<"white_ply,parents,real,book_candidates,extra_candidates,pass_proofs,first,all_book,extra_only,total,same_move,other_move,not_covered,fully_covered,zero,selected_templates\n";
 un<<"page,white_ply,white_points\n";
 ofstream keep(path+"retain.dat",ios::binary);
 f.write("G33PASS1",8);int size=rows.size();f.write((char*)&size,4);
 long long totals[15]{};int length=0,maxNodes=0,maxUs=0;
 for(int ply=1;ply<=27;ply+=2){
  long long s[15]{};
  for(auto&r:rows)if(r.d==ply){
   int counters[15]={1,r.n,r.tries,r.alt,r.pass,r.quick,r.old,r.more,r.withAlt,r.same,r.change,r.n-r.withAlt,r.n==r.withAlt,!r.withAlt,r.used};
   for(int j=0;j<15;j++)s[j]+=counters[j];
   length=max(length,r.high);maxNodes=max(maxNodes,r.nodes);maxUs=max(maxUs,r.us);
   require(r.used<226&&r.saved.size()==32*r.used);
   f.write((char*)&r.id,4);f.put(r.used);
   for(int j=0;j<225;j+=8)keep.put(int(((r.retain>>j)&Set127(255)).to_ulong()));
   if(r.used)f.write((char*)r.saved.data(),r.saved.size());
   if(r.withAlt<r.n){
    auto pg=book.page(r.id);
    un<<r.id<<","<<ply+1<<",";
    for(int w=0;w<225;w++)if(pg.cap[w]&&!r.matched[w])un<<pt(w);
    un<<"\n";
   }
  }
  t<<ply+1;for(int j=0;j<15;j++){totals[j]+=s[j];t<<","<<s[j];}t<<"\n";
 }
 t<<"all";for(auto n:totals)t<<","<<n;t<<"\n";
 require(f&&t&&un&&keep);
 printf("rows=%d time=%.2f first=%lld original=%lld extra=%lld combined=%lld other=%lld max_len=%d max_nodes=%d max_us=%d\n",size,chrono::duration<double>(Clock::now()-begin).count(),totals[5],totals[6],totals[7],totals[8],totals[11],length,maxNodes,maxUs);
}
