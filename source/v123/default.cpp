// Replay the A1 policy on PASS and then each real outer class, without
// erasing an occupied square or assuming distant stones cannot affect VCT.
#include "tactics.hpp"
struct Row{Board b{},move{},cap{},order{};int link[225]{},ply=0;};
map<int,Row> lines;
int serial=3000000;
int extraRow(Ext&a,Board b,string pre,int d){
 int id=serial++;auto&r=lines[id];r.b=b;r.ply=d;
 for(auto&[w,c]:a.next){
  int m=c.m,v=c.cap;applyUnified(pre+pt(w),m,v);
  r.move[w]=m;r.order[w]=c.order;
  if(c.next.size()){Board p=b;p[w]=8;p[m]=1;r.link[w]=extraRow(c,p,pre+pt(w)+pt(m),d+2)*8;v=25;}
  r.cap[w]=v;
 }return id;
}
void collect(int k){
 auto&u=g[k];if(lines.count(u.id))return;
 auto&r=lines[u.id];r.b=u.pos;r.ply=u.d;auto p=book.page(u.id);
 for(int w=0;w<225;w++)if(p.cap[w]){
  int m=delta[k][w]?delta[k][w]-1:p.move[w];
  r.move[w]=m;r.cap[w]=values[k][w];
  auto it=extra.find({k,w});
  if(it!=extra.end()){
   Board b=u.pos;b[w]=8;b[m]=1;
   r.link[w]=extraRow(it->second,b,"ext-"+to_string(u.id)+"-"+pt(w)+pt(m),u.d+2)*8;
  }else if(!delta[k][w]&&p.link[w]){
   r.link[w]=p.link[w];collect(ix.at(p.link[w]/8));
  }
 }
}
struct TemplateStats{
 int entry,trial,goal,high=0,good=0,leaves=0,blocked=0,white=0,miss=0,late=0;
 Board result{};
 map<tuple<int,int,int>,int> memo;
};
int inv[8][225];
int dfs(TemplateStats&s,tactics::Engine&q,int id,int hole,int added,bool root=false){
 auto key=make_tuple(id,hole,added);
 if(s.memo.count(key))return s.memo.at(key);
 const auto&r=lines.at(id);auto b=r.b;
 if(hole>=0){require(b[hole]==8);b[hole]=0;}
 if(added>=0){require(!b[added]);b[added]=8;}
 int high=0,fail=0;
 fill(q,b,1);
 for(int w=0;w<225;w++)if(!b[w]){
  int v=w,h=hole,x=added;
  if(w==hole){
   if(added>=0){v=added;h=x=-1;}
   else{v=-1;for(int j=0;j<225;j++)if(!r.b[j]&&r.cap[j]&&(!r.link[j]||v<0)){v=j;if(!r.link[j])break;}require(v>=0);h=v;}
  }
  require(r.cap[v]);int m=r.move[v],l=r.link[v],d=r.ply+2;
  int val=0;
  b[w]=8;
  if(won(b,w))s.white++;
  else if(b[m])s.blocked++;
  else if(l){

   b[w]=0;fill(q,b,-1);
   val=dfs(s,q,l/8,h<0?-1:inv[l%8][h],x<0?-1:inv[l%8][x]);
   fill(q,b,1);
  }else{
   s.leaves++;q.update(w,8);q.update(m,1);
   auto hit=testWin(q,d,min(s.goal,int(r.cap[v])+2),r.order[v]);
   val=hit.total;
   if(!val){if(r.cap[v]>s.goal)s.late++;else s.miss++;}
   q.update(m,-1);q.update(w,-8);
  }
  b[w]=0;
  if(!val)fail++;else high=max(high,val);
  if(root){s.result[w]=val;s.good+=val>0;}
 }
 fill(q,b,-1);return s.memo[key]=fail?0:high;
}
#ifndef TEMPLATE_LIB
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)inv[t][transform(t,w)]=w;
 auto root=book.page(0);int start=root.link[0]/8,t=root.link[0]%8;
 collect(ix.at(start));printf("template_rows=%zu\n",lines.size());
 auto base=read("v87.csv");auto&r=base[0];int m=root.move[0];vector<TemplateStats> jobs;
 jobs.push_back({-1,-1,25});
 for(int w=0;w<225;w++)if(r.cap[w]&&!r.link[w]){
  int low=w;for(int j=0;j<8;j++)low=min(low,transform(j,w));
  if(low==w)jobs.push_back({w,inv[t][w],r.cap[w]});
 }
 atomic<int> cursor{0};auto run=[&](){
  auto ptr=make_unique<tactics::Engine>();
  for(;;){int i=cursor++;if(i>=int(jobs.size()))break;auto&s=jobs[i];
   s.high=dfs(s,*ptr,start,s.entry==0?-1:inv[t][0],s.entry==0?-1:s.trial,true);
   printf("white=%s goal=%d total=%d white4_ok=%d rows=%zu leaves=%d\n",s.entry<0?"PASS":pt(s.entry).c_str(),s.goal,s.high,s.good,s.memo.size(),s.leaves);
  }
 };
 vector<thread> ts;for(int i=0;i<12;i++)ts.emplace_back(run);for(auto&th:ts)th.join();
 ofstream f(dest+"default.csv"),err(dest+"exceptions.csv");
 f<<"white2,black3,goal,proved_total,white4_checked,white4_passed,blocked_black,white_five,no_vct,shorter_needed,leaf_tests\n";
 err<<"white2,black3,white4,goal\n";
 int good=0,n=0;
 for(auto&s:jobs){
  set<int> used;
  for(int a=0;a<8;a++){
   int w=s.entry<0?-1:transform(a,s.entry);if(!used.insert(w).second)continue;
   string coord=w<0?"PASS":pt(w);if(w>=0){n++;good+=s.high!=0;require(r.cap[w]==s.goal);}
   int black=transform(a,m);
   f<<coord<<","<<pt(black)<<","<<s.goal<<","<<s.high<<","<<(w<0?223:222)<<","<<s.good<<","<<s.blocked<<","<<s.white<<","<<s.miss<<","<<s.late<<","<<s.leaves<<"\n";
   for(int z=0;z<225;z++)if(z!=112&&z!=black&&z!=w&&!s.result[inv[t][inv[a][z]]])err<<coord<<","<<pt(black)<<","<<pt(z)<<","<<s.goal<<"\n";
  }
 }
 require(n==172);printf("peripheral=%d success=%d\n",n,good);
}
#endif
