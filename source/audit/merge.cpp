// Import only intact v121 subtrees at the same post-black board, within the frozen limit.
#define RESTORE_LIBRARY
#include "restore.cpp"
#include <unordered_set>
#include <random>
using U=uint64_t;
U salt[9][225];int cell[8][225];
struct Position {
 U h[8]{};
 Position(const Board&b){
  for(int i=0;i<225;i++)if(b[i])for(int t=0;t<8;t++)h[t]^=salt[b[i]][cell[t][i]];
 }
 U white(int w)const{
  U key=~U(0);for(int t=0;t<8;t++)key=min(key,h[t]^salt[8][cell[t][w]]);
  return key;
 }
};
unordered_set<U> protectedWhite;
vector<int> safe;
// Exclude *all* intersections with an old choice below the graft. A hash
// collision can only reject a graft. A positive match always compares 225 cells.
bool disjoint(int k){
 if(safe[k])return safe[k]>0;
 auto&u=g[k];Position pos(u.pos);auto p=book.page(u.id);
 safe[k]=-1;
 for(int w=0;w<225;w++)if(p.cap[w]&&protectedWhite.count(pos.white(w)))return false;
 for(int l:p.link)if(l&&!disjoint(ix.at(l/8)))return false;
 safe[k]=1;return true;
}
int main(){
 base=read("v87.csv");result.resize(base.size());
 vector<int> unused;inspect({},unused);safe.resize(g.size());
 string dest="map/v122/";
 ifstream in(dest+"verified.dat",ios::binary);
 for(auto&r:result)for(auto*b:{&r.total,&r.kind,&r.order})require(in.read((char*)b->data(),225));
 require(in.peek()==EOF);
 mt19937_64 rng(122);for(auto&a:salt)for(auto&x:a)x=rng();
 for(int t=0;t<8;t++)for(int j=0;j<225;j++)cell[t][j]=transform(t,j);
 protectedWhite.reserve(1500000);
 for(auto&a:base){Position pos(a.pos);for(int w=0;w<225;w++)if(a.cap[w])protectedWhite.insert(pos.white(w));}
 map<Board,int> index;
 int dup=0,diff=0,diffcap=0;
 for(int k=0;k<int(g.size());k++){
  auto e=index.emplace(g[k].pos,k);if(e.second)continue;
  int prev=e.first->second;auto a=book.page(g[prev].id),b=book.page(g[k].id);
  dup++;bool changed=false;
  for(int w=0;w<225;w++)if(a.cap[w]&&a.move[w]!=b.move[w])changed=true;
  diff+=changed;diffcap+=g[k].hi!=g[prev].hi;
  if(g[k].hi<g[prev].hi)e.first->second=k;
 }
 cout<<"duplicate_boards="<<dup<<" black_variants="<<diff<<" cap_variants="<<diffcap<<endl;
 ofstream out(dest+"reused.csv"),gaps(dest+"remaining.csv"),status(dest+"parents.csv");
 require(out&&gaps&&status);
 out<<"parent,white,black,deadline,game_id,old_to_game,proved_total\n";
 gaps<<"parent,ply,white,black,deadline,game_total,reason,black_stones,white_stones\n";
 status<<"parent,ply,deadline,defenses,covered,pending,proved_total\n";
 int done=0,pending=0,hit=0,late=0,cross=0;
 for(int d=31;d>0;d-=2)for(int i=0;i<int(base.size());i++){
  auto&a=base[i];if(a.ply!=d)continue;auto&r=result[i];
  string b,s;for(int j=0;j<225;j++)if(a.pos[j])(a.pos[j]==1?b:s)+=pt(j);
  for(int w=0;w<225;w++)if(a.cap[w]){
   int m=a.move[w],lim=a.cap[w];
   if(int l=a.link[w]){
    auto&c=result[l/8];r.total[w]=c.failed?0:c.hi;
   }else if(!r.total[w]){
    Board q{};int hi=0;string reason="no_subtree";
    for(int t=0;t<8;t++){
     for(int j=0;j<225;j++)q[cell[t][j]]=j==w?8:j==m?1:a.pos[j];
     auto it=index.find(q);if(it==index.end())continue;
     auto&u=g[it->second];require(u.d==d+2);
     hi=u.hi;
     if(hi>lim){reason="over_limit";late++;break;}
     if(!disjoint(it->second)){reason="overlap";cross++;break;}
     hit++;r.total[w]=hi;
     out<<i<<","<<pt(w)<<","<<pt(m)<<","<<lim<<","<<u.id<<","<<t<<","<<hi<<"\n";break;
    }
    if(!r.total[w]){
     pending++;gaps<<i<<","<<d+2<<","<<pt(w)<<","<<pt(m)<<","<<lim<<","<<hi<<","<<reason<<","<<b+pt(m)<<","<<s+pt(w)<<"\n";
    }
   }else require(r.kind[w]>=1&&r.kind[w]<=3);
   if(int v=r.total[w]){require(v>=d+2&&v%2&&v<=lim&&lim<=a.lim);r.hi=max(r.hi,v);r.done++;}
   else r.failed++;
  }
  require(r.done+r.failed==225-d);done+=!r.failed;
  status<<i<<","<<d<<","<<a.lim<<","<<225-d<<","<<r.done<<","<<r.failed<<","<<(r.failed?0:r.hi)<<"\n";
 }
 require(out&&gaps&&status);
 printf("reused=%d pending=%d over_limit=%d overlap=%d absent=%d parents_done=%d root_ok=%d\n",hit,pending,late,cross,pending-late-cross,done,!result[0].failed);
 for(int i:{1977,1080})printf("id=%d cap=%d done=%d pending=%d\n",i,base[i].lim,result[i].done,result[i].failed);
}

