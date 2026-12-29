// From project root, build with g++ -std=c++17 -O3 -march=native -static source/v123/symmetry_audit.cpp -lcabinet -o map/v123/symmetry_audit.exe
// Reuse only the runtime loader/reader. Check every reachable edge, not VCT proofs.
#define _WIN32_WINNT 0x0A00
#include "../game/engine.hpp"
#ifdef PUBLISHED_124
#include "../game/published.hpp"
constexpr auto csvPath="map/v124/symmetry.csv";
#else
#include "../game/compact.hpp"
constexpr auto csvPath="map/v123/symmetry_audit.csv";
#endif
#include <deque>
#include <charconv>
#undef NOMINMAX
namespace cert {
#define main original_verifier
#include "../v121/verify.cpp"
#undef main
}
#undef check
namespace audit {
int rot[8][225],inv[8][225],comp[8][8];
void init(){
 for(int z=0;z<225;++z){
  int a=z%15,b=z/15;
  int image[]={z,15*a+b,15*b+14-a,15*a+14-b,15*(14-b)+a,15*(14-a)+b,224-z,224-15*a-b};
  for(int t=0;t<8;++t){
   int q=image[t]; require(q==transform(t,z));
   rot[t][z]=q;inv[t][q]=z;
  }
 }
 for(int t=0;t<8;++t)for(int u=0;u<8;++u){
  int n=0;
  for(int v=0;v<8;++v){
   int z=0;
   while(z<225&&rot[t][rot[u][z]]==rot[v][z])++z;
   if(z==225){++n;comp[t][u]=v;}
  }
  require(n==1);
 }
}
string square(int z){return string(1,'A'+z%15)+to_string(z/15+1);}
int rep(int z){int r=z;for(auto &a:rot)r=min(r,a[z]);return r;}
void opening(const Page&p){
 ofstream f(csvPath);require(f.good());
 f<<"white,representative,black,cap,child,orientation,raw_frequency,raw_rank,black_orbit,orbit_frequency,matching_transforms,matching_child_frames\n";
 int orbit[225]{},counts[225]{},same[225]{},groups=0;
 int n=0,match=0,exact=0,cap=0,child=0,singles=0,d4=0,strict=0;
 for(int w=0;w<225;++w)if(w!=112){
  require(p.cap[w]);++orbit[rep(p.move[w])];
 }
 for(int w=0;w<225;++w)if(w!=112){
  ++n;int r=rep(w),m=p.move[w],l=p.link[w],b=rep(m);
  int ok=0,okf=0;
  for(int t=0;t<8;++t)if(rot[t][r]==w&&rot[t][p.move[r]]==m&&p.cap[w]==p.cap[r]){
   ++ok;
   if(l/8==p.link[r]/8&&(!l||comp[t][p.link[r]%8]==l%8))++okf;
  }
  ++counts[r];match+=ok>0;same[r]+=ok>0;
  cap+=p.cap[w]==p.cap[r];child+=l/8==p.link[r]/8;exact+=okf>0;
  for(auto &a:rot){++d4;strict+=p.move[a[w]]==a[m]&&p.cap[a[w]]==p.cap[w];}
  if(p.freq[m]==1){++singles;printf("raw_singleton %s -> %s cap=%d orbit=%s\n",square(w).c_str(),square(m).c_str(),int(p.cap[w]),square(r).c_str());}
  f<<square(w)<<','<<square(r)<<','<<square(m)<<','<<int(p.cap[w])<<','<<l/8<<','<<l%8<<','<<p.freq[m]<<','<<p.rank[m]<<','<<square(b)<<','<<orbit[b]<<','<<ok<<','<<okf<<'\n';
 }
 int small=0,large=0;
 for(int r=0;r<225;++r){
  if(orbit[r])printf("black_shape %s count=%d\n",square(r).c_str(),orbit[r]);
  if(counts[r]){
   ++groups;small+=counts[r]==4;large+=counts[r]==8;
   if(counts[r]!=same[r])printf("inconsistent_reply_class=%s matched=%d/%d\n",square(r).c_str(),same[r],counts[r]);
  }
 }
 f.close();require(f.good());
 printf("root white=%d classes=%d size4=%d size8=%d same_cap=%d equivalent_move_cap=%d same_child_id=%d matching_child_frame=%d all_fixed_transforms=%d/%d raw_singletons=%d\n",n,groups,small,large,cap,match,child,exact,strict,d4,singles);
 require(n==224&&groups==35&&small==14&&large==21);
}
struct Node {
 int id=0,d=1,t=0,limit=33,hi=0;
 // Absolute stone coordinates in play order. Even indexes black, odd white.
 Byte stones[33]={112};
};
bool win(const Byte*b,int q,int c){
 for(int step:{1,19,20,21}){
  int k=1;
  for(int v=q+step;b[v]==c;v+=step)++k;
  for(int v=q-step;b[v]==c;v-=step)++k;
  if(k>=5)return true;
 }
 return false;
}
int pad(int z){return 21+z%15+20*(z/15);}
// Test both sides of unequal limits at the lower limit, independently of links.
// No changes to the graph. Record a failed search without treating it as an illegal move.
int trials=0,verified=0;
void shorter(const Node&u,const Page&p,int w,int limit){
 ++trials;State s;
 for(int j=0;j<u.d;++j)s.board[inv[u.t][u.stones[j]]]=j%2?8:1;
 s.board[w]=8;s.board[p.move[w]]=1;s.moves.resize(u.d+2);s.cap=limit;
 try{s.solveLeaf();}
 catch(const runtime_error&){printf("  shorter_check %s search_failed\n",square(rot[u.t][w]).c_str());return;}
 Byte board[225];copy(s.board.begin(),s.board.end(),board);
 cert::Reader r{};auto ptr=s.trace.data();r.end=ptr+s.trace.size();r.three=s.kind==3;
 require(r.skip(ptr,s.len)==r.end&&r.replay(board,ptr,s.len,true)<=s.len);
 if(s.ms<=10&&s.nodes<=5000&&s.len<=12)++verified;
 printf("  shorter_check %s total=%d length=%d nodes=%d us=%d replay=ok\n",square(rot[u.t][w]).c_str(),s.cap,s.len,s.nodes,int(1000*s.ms));
}
void scan(){
 int unmatched=0;
 deque<Node> nodes(1);
 vector<int> index(book.entries.size(),-1);index[0]=0;
 int edges=0,links=0,reused=0,wins=0,unrotated=0,strict=0,maxd=0,sym=0,nonid=0;
 int variants=0,altMoves=0,altCaps=0;
 for(size_t k=0;k<nodes.size();++k){
  auto&u=nodes[k];auto p=book.page(u.id);maxd=max(maxd,u.d);
  Byte b[340]{};
  for(int a=0;a<u.d;++a){
   int z=pad(u.stones[a]);require(!b[z]);b[z]=1+a%2;
  }
  int off=book.entries[u.id]+2;
  for(int j=0;j<3;++j){
   int n=book.data.at(off++);bool seen[225]{};
   while(n--){
    int w=book.data.at(off++);require(w<225&&!seen[w]);seen[w]=true;
    off+=j==2?4:1;
   }
  }
  for(int w=0;w<225;++w){
   int q=pad(rot[u.t][w]),m=p.move[w],x=pad(rot[u.t][m]),l=p.link[w],c=p.cap[w];
   if(b[q]){require(!c&&!l);continue;}
   ++edges;require(c>=u.d+2&&c<=u.limit&&c%2&&q!=x&&!b[x]&&!win(b,q,2));
   u.hi=max(u.hi,c);
   b[q]=2;bool five=win(b,x,1);b[q]=0;
   if(five){++wins;require(!l&&c==u.d+2);}
   else require(c>=u.d+4);
   if(!l)continue;
   ++links;int id=l/8,t=comp[u.t][l%8];require(l>0&&book.entries.at(id)>0);
   if(l%8==0)++unrotated;
   if(index[id]<0){
    index[id]=int(nodes.size());nodes.push_back(u);
    auto &v=nodes.back();v.id=id;v.t=t;v.limit=c;v.hi=0;
    v.stones[v.d++]=rot[u.t][w];v.stones[v.d++]=rot[u.t][m];
   }else{
    ++reused;auto&v=nodes[index[id]];require(v.d==u.d+2);v.limit=min(v.limit,c);
    b[q]=2;b[x]=1;
    // Transform the stored physical witness into this path's frame, color by color.
    for(int a=0;a<v.d;++a)require(b[pad(rot[t][inv[v.t][v.stones[a]]])]==1+a%2);
    b[q]=b[x]=0;
   }
  }
  bool symmetric=false;
  for(int t=1;t<8;++t){
   int a=0;
   for(;a<u.d;++a)if(b[pad(rot[u.t][rot[t][inv[u.t][u.stones[a]]]])]!=1+a%2)break;
   if(a!=u.d)continue;
   symmetric=true;++nonid;
   for(int w=0;w<225;++w)if(p.cap[w]){
    int v=rot[t][w];++variants;require(p.cap[v]);
    bool other=rot[t][p.move[w]]!=p.move[v];
    altMoves+=other;altCaps+=p.cap[w]!=p.cap[v];
    if(other){
     // When the position has several equivalent coordinate frames, test
     // every one. A single chosen transform can map a tied move elsewhere.
     bool found=false;
     for(int k=0;k<8&&!found;++k){
      if(rot[k][w]!=v||rot[k][p.move[w]]!=p.move[v])continue;
      found=true;
      for(int i=0;i<u.d;++i)
       if(b[pad(rot[u.t][rot[k][inv[u.t][u.stones[i]]]])]!=1+i%2){found=false;break;}
     }
     if(!found)++unmatched;
    }
    if(p.cap[w]!=p.cap[v]&&w<v){
     string path;
     for(int j=0;j<u.d;++j)path+=square(u.stones[j])+" ";
     printf("different_limits row=%d path=%s| %s %s (%d,child=%d) / %s %s (%d,child=%d) t=%d same_black_shape=%d\n",u.id,path.c_str(),
       square(rot[u.t][w]).c_str(),square(rot[u.t][p.move[w]]).c_str(),int(p.cap[w]),p.link[w]/8,
       square(rot[u.t][v]).c_str(),square(rot[u.t][p.move[v]]).c_str(),int(p.cap[v]),p.link[v]/8,t,rot[t][p.move[w]]==p.move[v]);
     shorter(u,p,w,min(p.cap[w],p.cap[v]));
     shorter(u,p,v,min(p.cap[w],p.cap[v]));
    }
   }
  }
  sym+=symmetric;
 }
 for(auto&u:nodes){
  require(u.hi<=u.limit);
  auto p=book.page(u.id);
  for(int w=0;w<225;++w)if(p.link[w]){
   auto&v=nodes[index[p.link[w]/8]];
   require(v.hi<=p.cap[w]);strict+=v.hi==p.cap[w];
  }
 }
 int dormant=0;
 for(int i=0;i<int(index.size());++i)dormant+=book.entries[i]&&index[i]<0;
 printf("reachable_rows=%zu shadowed_or_unreachable=%d max_parent_ply=%d white=%d links=%d rotated_links=%d reused=%d leaves=%d direct_five=%d exact_caps=%d conservative_caps=%d root_cap=%d\n",nodes.size(),dormant,maxd,edges,links,links-unrotated,reused,edges-links,wins,strict,links-strict,nodes[0].hi);
 printf("symmetric_rows=%d stabilizers_nonidentity=%d white_transforms=%d different_black=%d different_cap=%d\n",sym,nonid,variants,altMoves,altCaps);
 printf("alternate_frame_matches=%d no_equivalent_black_move=%d\n",altMoves-unmatched,unmatched);
 printf("shorter_pass=%d/%d\n",verified,trials);
 puts("structural_check=PASS missing_white=0 illegal_move=0 premature_white_win=0 invalid_link=0 cap_inversions=0 full_vct_retest=0");
}
}
int main(){
 setbuf(stdout,nullptr);audit::init();tactics::init();cert::init();openCompact(book);
#ifdef PUBLISHED_124
 applyPublished(book);
#else
 applyCorners(book);
#endif
 audit::opening(book.page(0));audit::scan();
}

