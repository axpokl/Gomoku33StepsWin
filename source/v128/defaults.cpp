#include "../v127/positions.hpp"
#include "../v127/transfer.hpp"
#include <bitset>
#include "../game/defaults127.hpp"
using Mask127=bitset<225>;
Mask127 readBits(ifstream&in){
 Mask127 b;for(int j=0;j<225;j+=8){
  int x=in.get();require(x>=0&&(j<224||x<2));b|=Mask127(x)<<j;
 }
 return b;
}
int getId(ifstream&in){int id;require(in.read((char*)&id,4));return id;}
constexpr int OFF128=100;
struct Group128{
 int lo=OFF128,hi=0,other=OFF128,a=-1,b=-1,c=-1;
 void include(int w,int cap,int value){
  if(!value){if(cap<other)other=cap,c=w;return;}
  if(value<lo)lo=value,a=w;
  if(value>hi)hi=value,b=w;
 }
};
struct Check128{
 long long none=0,noOther=0,slow=0,fast=0,same=0;map<int,int> hist;
 void add(int d){
  if(d==-1000)none++;
  else if(d==-999)noOther++;
  else{slow+=d>0;fast+=d<0;same+=!d;hist[d]++;}
 }
};
int main(){
 loadPositions();string dir="map/v128/"; vector<Board> assigned(all.size()),answer(all.size());
 vector<Mask127> picked(all.size()),hide(all.size());
 vector<bool> touched(all.size());
 int ct[3]{},uncovered=0,existing=0;char h[8];
 for(int t=0;t<3;t++){
  string name=t==0?"routes":t==1?"long":"mix";
  ifstream f(dir+name+".dat.tmp",ios::binary);
  require(f.read(h,8)&&!memcmp(h,t==0?"G33PASS1":t==1?"G33LONG1":"G33MIX01",8));
  if(!t)require(getId(f)==int(all.size()));
  fill(touched.begin(),touched.end(),false);
  while(f.peek()!=EOF){
   int id=getId(f),i=seen.at(id),n=f.get();
   require(i>=0&&!touched[i]&&n>=0&&n<=225);touched[i]=true;
   auto page=book.page(id);
   for(int j=0;j<n;j++){
    int x=f.get(),m=f.get(),lim=f.get();Mask127 mask;
    if(t==0){require(lim>=1&&lim<=3);lim=m;m=x;mask=readBits(f);}
    else{
     require(x>=0&&x<225);mask.set(x);
     if(t==1){require(m>=0&&m<225&&page.cap[m]>=lim&&f.get()>=0);m=page.move[m];}
    }
    require(m>=0&&m<225&&!all[i].b[m]&&lim>=all[i].ply+2&&lim%2&&lim<=all[i].upper);
    require(mask.any()&&!mask[m]&&(picked[i]&mask).none());
    for(int w=0;w<225;w++)if(mask[w]){require(page.cap[w]>=lim);assigned[i][w]=lim;answer[i][w]=m;}
    picked[i]|=mask;ct[t]+=mask.count();
   }
  }
  if(!t)require(count(touched.begin(),touched.end(),true)==int(all.size()));
 }
 defaults127::view.load();require(defaults127::view.ready);
 vector<int> direct(all.size(),OFF128);
 atomic<int> cursor{0};vector<thread> ts;
 for(int k=0;k<16;k++)ts.emplace_back([&]{
  auto engine=make_unique<tactics::Engine>();auto&q=*engine;
  for(;;){
   int i=cursor++;if(i>=all.size())break;
   auto&v=all[i];auto p=book.page(v.id);Set127 legal;int lim[225]{};
   for(int w=0;w<225;w++)if(p.cap[w]){
    legal.set(w);int m=p.move[w];if(!lim[m]||p.cap[w]<lim[m])lim[m]=p.cap[w];
   }
   fill(q,v.b,1);
   for(int m=0;m<225;m++)if(lim[m]){
    auto r=solve127(q,m,v.ply+2,lim[m],legal);
    if(!r.total&&lim[m]<min(v.upper,v.ply+14))r=solve127(q,m,v.ply+2,v.upper,legal);
    if(r.total)direct[i]=min(direct[i],r.total);
   }
   fill(q,v.b,-1);
  }
 });
 for(auto&t:ts)t.join();
 unordered_map<Key,int,Hash> records;records.reserve(all.size());
 ofstream du(dir+"duplicate_parents.csv"),bad(dir+"slower_defaults.csv"),roll(dir+"default_check.csv"),dist(dir+"default_delta.csv");
 du<<"first_page,page,ply,first_cap,page_cap,exact_orientation,first_black,first_white\n";
 bad<<"group,page,white_ply,black_stones,white_stones,default_white,default_black,default_total,ordinary_white,ordinary_black,ordinary_total,slower_by\n";
 roll<<"scope,rule,shorter,equal,slower,meet,comparable,no_default,no_ordinary,total\n";
 dist<<"rule,default_minus_ordinary,pages\n";
 constexpr int num=10;
 string names[num]={"game_best","game_worst","any_real_best","any_real_worst","assigned_best","assigned_worst","bare_direct","virtual_best","main_frequency_best","game_primary_best"};
 vector<array<int,num>> dedup(all.size());for(auto&row:dedup)row.fill(-1000);
 Check128 stats[2][num];int parentDiff=0,exactSame=0,covered=0,viewed=0,references=0,rotated=0,collision=0;long long entriesWorse[3]{},entryTotals[3]{};
 vector<int> frequency(all.size());
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto p=book.page(v.id);
  auto rep=records.emplace(canonical(v.b),i);int j=rep.first->second;
  string black,white;
  auto render=[&](){if(black.empty())for(int x=0;x<225;x++)if(v.b[x])((v.b[x]==1)?black:white)+=pt(x);};
  if(i!=j){
   render();parentDiff+=v.upper!=all[j].upper;exactSame+=v.b==all[j].b;
   du<<all[j].id<<","<<v.id<<","<<v.ply<<","<<all[j].upper<<","<<v.upper<<","<<(v.b==all[j].b)<<","<<black<<","<<white<<"\n";
  }
  Group128 game,any,plans,rank,primary;int lo=OFF128;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int cap=p.cap[w],m=p.move[w],val=assigned[i][w];lo=min(lo,cap);
   bool on=defaults127::view.covered(v.id,w);require(!on||val);hide[i][w]=on;
   game.include(w,cap,on?cap:0);any.include(w,cap,val?cap:0);plans.include(w,cap,val);
   rank.include(w,cap,p.rank[m]==1?cap:0);
   primary.include(w,cap,on&&p.rank[m]==1?cap:0);
   covered+=bool(val);viewed+=on;if(p.link[w]){frequency[seen[p.link[w]/8]]++;rotated+=p.link[w]%8!=0;}
  }
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(hide[i][w]&&game.other<OFF128){entryTotals[0]++;entriesWorse[0]+=p.cap[w]>game.other;}
   if(picked[i][w]&&any.other<OFF128){
    entryTotals[1]++;entriesWorse[1]+=p.cap[w]>any.other;
    entryTotals[2]++;entriesWorse[2]+=assigned[i][w]>any.other;
   }
  }
  auto record=[&](int n,int d,Group128 &g,int w){
   int delta=(d<=0||d==OFF128)?-1000:g.other==OFF128?-999:d-g.other;
   stats[0][n].add(delta);dedup[j][n]=max(delta,dedup[j][n]);
   if(delta>0&&(n==0||n==2||n==4)){
    render();int a=n==4?answer[i][w]:p.move[w];
    bad<<names[n]<<","<<v.id<<","<<v.ply+1<<","<<black<<","<<white<<","<<pt(w)<<","<<pt(a)<<","<<d<<","<<pt(g.c)<<","<<pt(p.move[g.c])<<","<<g.other<<","<<delta<<"\n";
   }
  };
  record(0,game.lo,game,game.a);record(1,game.hi,game,game.b);
  record(2,any.lo,any,any.a);record(3,any.hi,any,any.b);
  record(4,plans.lo,plans,plans.a);record(5,plans.hi,plans,plans.b);
  record(6,direct[i],any,-1);record(7,min(lo,direct[i]),any,-1);
  record(8,rank.lo,rank,rank.a);record(9,primary.lo,primary,primary.a);
 }
 for(auto&kv:records)for(int k=0;k<num;k++)stats[1][k].add(dedup[kv.second][k]);
 for(auto n:frequency)if(n>1){references++;collision+=n-1;}
 for(int type=0;type<2;type++)for(int k=0;k<num;k++){
  auto&r=stats[type][k];auto m=r.fast+r.same+r.slow;
  roll<<(type?"unique":"page")<<","<<names[k]<<","<<r.fast<<","<<r.same<<","<<r.slow<<","<<r.fast+r.same<<","<<m<<","<<r.none<<","<<r.noOther<<","<<m+r.none+r.noOther<<"\n";
  if(!type)for(auto&a:r.hist)dist<<names[k]<<","<<a.first<<","<<a.second<<"\n";
 }
 printf("covered=%d same=%d parent_distinct=%zu extra_parents=%zu duplicate_different_bound=%d exact_same=%d rotated_links=%d multiply_linked=%d reused_links=%d\n",covered,viewed,records.size(),all.size()-records.size(),parentDiff,exactSame,rotated,references,collision);
 for(int i=0;i<3;i++)printf("per_entry_mode=%d eligible=%lld slower=%lld\n",i,entryTotals[i],entriesWorse[i]);
 require(covered==108513749&&viewed==108044205&&du&&bad&&dist&&roll);
}
