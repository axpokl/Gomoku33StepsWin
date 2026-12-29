// Compare every new white decision with the retained v123 policy.
// The numerical key only filters lookups. Confirm every intersection by board.
#define _WIN32_WINNT 0x0A00
#include "gains.hpp"
using U=uint64_t;
U salt[9][225];int cell[8][225];
struct Hashed{
 U h[8]{};
 Hashed(const Board&b){
  for(int i=0;i<225;i++)if(b[i])for(int a=0;a<8;a++)h[a]^=salt[b[i]][cell[a][i]];
 }
 U white(int w)const{U v=~U(0);for(int a=0;a<8;a++)v=min(v,h[a]^salt[8][cell[a][w]]);return v;}
};
unordered_multimap<U,int> cases;
int checked=0,conflicts=0;
ofstream issues;
void checkNew(int id,const Hashed&pos,const Board&b,int w,int m,int cap,int child){
 auto r=cases.equal_range(pos.white(w));
 for(auto i=r.first;i!=r.second;i++){
  auto&t=edges123.at(i->second);bool same=false,legal=false;
  for(int a=0;a<8;a++){
   bool match=true;
   for(int z=0;z<225;z++){int v=cell[a][z];if((z==w?8:b[z])!=(v==t.m?0:t.pos[v])){match=false;break;}}
   if(match){same=true;if(cell[a][m]==t.m){legal=true;break;}}
  }
  if(!same)continue;
  checked++;
  if(!legal){
   conflicts++;
   issues<<id<<","<<pt(w)<<","<<pt(m)<<","<<cap<<","<<child<<","<<i->second<<","<<t.id<<","<<pt(t.w)<<","<<pt(t.m)<<","<<t.limit<<"\n";
  }
 }
}
void checkExtra(int id,const Ext&a,Board b,string path){
 Hashed p(b);
 for(auto&[w,c]:a.next){
  int m=c.m,v=c.cap;applyUnified(path+pt(w),m,v);
  checkNew(id,p,b,w,m,v,!c.next.empty());
  if(c.next.size()){Board x=b;x[w]=8;x[m]=1;checkExtra(id,c,x,path+pt(w)+pt(m));}
 }
}
int main(){
 setbuf(stdout,nullptr);prepareOuter();mt19937_64 rng(124);
 for(int a=0;a<8;a++)for(int z=0;z<225;z++)cell[a][z]=transform(a,z);
 for(auto&r:salt)for(auto&x:r)x=rng();
 issues.open(folder+"conflicts.csv");
 issues<<"id,white,black,cap,child,edge,new_id,new_white,new_black,new_cap\n";
 for(int i=0;i<int(edges123.size());i++){
  auto&t=edges123[i];auto b=t.pos;b[t.w]=b[t.m]=0;Hashed p(b);
  checkNew(t.id,p,b,t.w,t.m,t.limit,nextId[i]);cases.emplace(p.white(t.w),i);
 }
 int internal=conflicts,inner=checked;vector<bool>active(g.size());active[0]=true;int total=0,pruned=0;
 for(int k=0;k<int(g.size());k++)if(active[k]){
  auto&u=g[k];auto p=book.page(u.id);Hashed h(u.pos);
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(goals[k]&&values[k][w]>goals[k]&&selected.count(lookup.at({k,w}))){pruned++;continue;}
   int m=delta[k][w]?delta[k][w]-1:p.move[w],l=delta[k][w]?0:p.link[w];
   checkNew(u.id,h,u.pos,w,m,values[k][w],l);total++;
   if(!l&&delta[k][w]){
    auto it=extra.find({k,w});
    if(it!=extra.end()){Board b=u.pos;b[w]=8;b[m]=1;checkExtra(u.id,it->second,b,"ext-"+to_string(u.id)+"-"+pt(w)+pt(m));}
   }
   if(l)active[ix.at(l/8)]=true;
  }
 }
 require(issues);
 printf("retained=%d replaced=%d internal_pairs=%d internal_conflicts=%d retained_pairs=%d retained_conflicts=%d\n",total,pruned,inner,internal,checked-inner,conflicts-internal);
 return conflicts?3:0;
}
