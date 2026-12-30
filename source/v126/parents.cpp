#define _WIN32_WINNT 0x0A00
#include "../game/engine.hpp"
#include "../game/published.hpp"
#include "../game/focus126.hpp"
#include "../v123/tactics.hpp"
struct Position{Board b{};int id=0,ply=1,upper=33;};
struct Result{int id,m,w,ply,limit,matched,shown,recorded,pass,kind;};
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();openCompact(book);applyPublished(book);focus126::load();
 vector<Position> all;all.reserve(520000);all.emplace_back().b[112]=1;
 vector<int> seen(book.entries.size(),-1);seen[0]=0;int edges=0,links=0;
 for(int i=0;i<int(all.size());i++){
  auto&v=all[i];auto p=book.page(v.id);int high=0;
  for(int w=0;w<225;w++){
   int m=p.move[w],l=p.link[w],d=p.cap[w];
   if(v.b[w]){require(!d&&!l);continue;}
   require(d>=v.ply+2&&d<=v.upper&&d%2&&w!=m&&!v.b[m]);
   edges++;high=max(high,d);if(!l)continue;links++;
   Position child;child.id=l/8;child.ply=v.ply+2;child.upper=d;
   for(int j=0;j<225;j++){int z=transform(l%8,j);child.b[j]=z==w?8:z==m?1:v.b[z];}
   auto&where=seen.at(child.id);
   if(where<0){require(all.size()<all.capacity());where=all.size();all.push_back(child);}
   else require(all[where].b==child.b&&all[where].upper==d);
  }
  require(high==v.upper);
 }
 printf("parents=%zu edges=%d links=%d\n",all.size(),edges,links);
 require(all.size()==515806&&edges==109406886&&links==543699);
 vector<Result> results(all.size());atomic<int> cursor{0};vector<thread> crew;
 for(int k=0;k<10;k++)crew.emplace_back([&]{
  auto q=make_unique<tactics::Engine>();
  for(;;){
   int i=cursor++;if(i>=all.size())break;
   const auto&u=all[i];auto page=book.page(u.id);Board cap{},moves{};
   vector<int> frames{0};
   for(int t=1;t<8;t++){
    int v=0;while(v<225&&u.b[v]==u.b[transform(t,v)])v++;
    if(v==225)frames.push_back(t);
   }
   for(int w=0;w<225;w++){cap[w]=page.cap[w];moves[w]=page.move[w];}
   auto a=focus126::select(u.b,cap,moves,frames);
   require(a.anchor>=0&&a.reply==moves[a.anchor]&&a.limit==cap[a.anchor]);
   for(int w=0;w<225;w++){
    require(!u.b[w]||(!a.show[w]&&!a.matches[w]));
    for(int t:frames)require(a.show[w]==a.show[transform(t,w)]);
    if(a.matches[w]){
     bool exact=false;for(int t:frames)exact|=moves[w]==transform(t,a.reply);
     require(exact&&cap[w]&&cap[w]<=a.limit);
    }
   }
   fill(*q,u.b,1);q->update(a.reply,1);
   auto hit=testWin(*q,u.ply+2,a.limit);
   q->update(a.reply,-1);fill(*q,u.b,-1);
   results[i]={u.id,a.reply,a.anchor,u.ply,a.limit,a.covered,a.shown,a.recorded,hit.total,hit.kind};
   if(i%100000==0)printf("tested=%d\n",i);
  }
 });
 for(auto&t:crew)t.join();
 ofstream o("map/v126/defaults.csv"),d("map/v126/depth.csv");
 o<<"page,ply,virtual_white,black,anchor_cap,direct_pass,kind,matching_real,original_mask,main_points\n";
 d<<"ply,parents,original_parents,direct_pass,virtual_only,real_white,matched_real,other,main_points\n";
 long long rows=0,direct=0,matched=0,shown=0,original=0;
 for(int ply=1;ply<=27;ply+=2){
  int n=0,src=0,shorts=0,hits=0,vis=0;
  for(auto&a:results)if(a.ply==ply){
   n++;src+=a.recorded;shorts+=a.pass>0;hits+=a.matched;vis+=a.shown;
   o<<a.id<<","<<ply<<","<<pt(a.w)<<","<<pt(a.m)<<","<<a.limit<<","<<a.pass<<","<<a.kind<<","<<a.matched<<","<<a.recorded<<","<<a.shown<<"\n";
  }
  rows+=n;direct+=shorts;matched+=hits;shown+=vis;original+=src;
  d<<ply<<","<<n<<","<<src<<","<<shorts<<","<<n-shorts<<","<<n*(225-ply)<<","<<hits<<","<<n*(225-ply)-hits<<","<<vis<<"\n";
 }
 require(rows==all.size()&&o&&d);
 printf("verified_anchors=%lld direct_pass=%lld virtual_only=%lld same_move_and_bound=%lld others=%lld original_pages=%lld main_points=%lld\n",rows,direct,rows-direct,matched,edges-matched,original,shown);
}
