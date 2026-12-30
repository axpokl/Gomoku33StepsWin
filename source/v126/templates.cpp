// Replay H4 / E5 under PASS and every replacement. No successful PASS
// record is counted in lieu of a real white move.
#include "../v123/tactics.hpp"
namespace {
vector<Old> data87;
int seed[2],reply[2];
struct Task126{int base,stone,ok=0;Board total{},black{};};
vector<Task126> batch;
int visit(tactics::Engine&q,int id,int hole,int added,int goal,Task126*root){
 auto&r=data87.at(id);int d=r.ply+2,hi=0,legal=0;
 if(d>goal)return 0;
 Board b=r.pos;
 if(hole>=0){require(b[hole]==8);b[hole]=0;}
 if(added>=0){require(!b[added]);b[added]=8;}
 fill(q,b,1);
 int pick=-1,counts[225]{};
 for(int j=0;j<225;j++)if(r.cap[j]&&!b[r.move[j]]){
  int m=r.move[j];counts[m]++;if(pick<0||counts[m]>counts[pick])pick=m;
 }
 for(int w=0;w<225;w++)if(!b[w]){
  ++legal;
  int src=w,h=hole,x=added;
  if(w==hole){
   if(added>=0){src=added;h=x=-1;}
   else{
    // The formerly occupied point is now legal. Use a real sibling's
    // response with a new missing stone, never an invented occupied point.
    src=-1;
    for(int j=0;j<225;j++)if(r.cap[j]&&r.move[j]==pick&&pick!=w){src=j;break;}
    h=src;
   }
  }
  int val=0,m=-1;
  if(src>=0){
   require(r.cap[src]);m=r.move[src];int l=r.link[src],lim=min(goal,int(r.cap[src]));
   b[w]=8;bool allowed=!b[m]&&!won(b,w);b[w]=0;
   if(allowed&&l){
    fill(q,b,-1);
    int t=l%8;auto&child=data87.at(l/8);
    require(child.ply==d);
    for(int i=0;i<225;i++){
     int u=transform(t,i);require(child.pos[u]==(i==src?8:i==m?1:r.pos[i]));
    }
    val=visit(q,l/8,h<0?-1:transform(t,h),x<0?-1:transform(t,x),lim,nullptr);
    fill(q,b,1);
   }
   if(allowed&&!val){
    q.update(w,8);q.update(m,1);
    // Single bounded ordering for this screening run, replay any hit.
    q.order=0;
    if(q.set[5].n||(lim>=d+2&&!q.set[32].n&&q.solve(min(12,lim-d),5000)>0))
     val=testWin(q,d,lim).total;
    q.update(m,-1);q.update(w,-8);
   }
  }
  if(root){root->ok+=val>0;root->total[w]=val;if(val)root->black[w]=m;}
  else if(!val){fill(q,b,-1);return 0;}
  hi=max(hi,val);
 }
 fill(q,b,-1);
 require(legal==225-r.ply+(hole>=0&&added<0));
 return root&&root->ok!=legal?0:hi;
}
struct Line{int n=0,high=0;Board val{},move{};};
}
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();data87=read("v87.csv");
 auto&r=data87[0];seed[0]=z("h4");seed[1]=z("e5");

 // v87 maps parent to child. The current game format uses the inverse.
 int verified=0;
 for(auto&r:data87)for(int w=0;w<225;w++)if(int l=r.link[w]){
  auto&c=data87.at(l/8);
  for(int j=0;j<225;j++)require(c.pos[transform(l%8,j)]==(j==w?8:j==r.move[w]?1:r.pos[j]));
  verified++;
 }
 printf("old_links=%d\n",verified);
 for(int a:{0,1}){
  int s=seed[a];reply[a]=r.move[s];
  require(r.link[s]%8==0&&r.cap[s]==21);
  for(int w=-1;w<225;w++)if(w!=112&&w!=reply[a])batch.push_back({a,w});
 }
 atomic<int> index{0},finished{0};vector<thread> crew;
 for(int k=0;k<16;k++)crew.emplace_back([&]{
  auto q=make_unique<tactics::Engine>();
  for(;;){
   int i=index++;if(i>=batch.size())break;auto&j=batch[i];int s=seed[j.base];
   visit(*q,r.link[s]/8,j.stone==s?-1:s,j.stone==s?-1:j.stone,21,&j);
   if(j.stone<0||j.stone==s)printf("base=%s white=%s ok=%d\n",pt(s).c_str(),j.stone<0?"PASS":pt(j.stone).c_str(),j.ok);
   if(++finished%50==0)printf("done=%d\n",int(finished));
  }
 });
 for(auto&t:crew)t.join();
 map<pair<int,int>,Line> plans;
 for(auto&j:batch)for(int t=0;t<8;t++){
  int w=j.stone<0?-1:transform(t,j.stone),b=transform(t,reply[j.base]);auto&line=plans[{w,b}];
  for(int v=0;v<225;v++)if(j.total[v]){
   int u=transform(t,v),m=transform(t,j.black[v]);
   require(u!=b&&u!=w&&u!=112&&m!=b&&m!=w&&m!=112&&u!=m);
   if(!line.val[u]||line.val[u]>j.total[v]){line.val[u]=j.total[v];line.move[u]=m;}
  }
 }
 ofstream all("map/v126/template.csv"),miss("map/v126/white4_pending.csv"),pass("map/v126/pass.csv");
 all<<"white2,source,black3,old_goal,legal_white4,covered,missing,full_total\n";
 miss<<"white2,black3,white4,goal\n";pass<<"black3,white4,black5,total\n";
 int outer=0,used=0,ok=0;
 for(int w=-1;w<225;w++)if(w!=112){
  Line*best=nullptr;int b=-1,n=w<0?223:222;
  for(int m:{96,98,126,128})if(w!=m){
   auto&a=plans.at({w,m});for(int v:a.val){a.n+=v>0;a.high=max(a.high,v);}
   if(!best||a.n>best->n||(a.n==best->n&&w>=0&&m==r.move[w])){best=&a;b=m;}
  }
  string name=w<0?"PASS":pt(w);auto&a=*best;
  all<<name<<","<<(w<0?"pass":r.link[w]?"wl":"outer")<<","<<pt(b)<<","<<(w<0?21:int(r.cap[w]))<<","<<n<<","<<a.n<<","<<n-a.n<<","<<(a.n==n?a.high:0)<<"\n";
  for(int v=0;v<225;v++)if(v!=112&&v!=w&&v!=b){
   if(!a.val[v])miss<<name<<","<<pt(b)<<","<<pt(v)<<",21\n";
   if(w<0)pass<<pt(b)<<","<<pt(v)<<","<<(a.val[v]?pt(a.move[v]):"")<<","<<int(a.val[v])<<"\n";
  }
  if(w<0)printf("pass_merged=%d/223\n",a.n);
  else if(!r.link[w]){outer++;used+=a.n;ok+=a.n==222;}
 }
 require(outer==172&&pass&&miss&&all);
 printf("real_plans=%zu outer=%d covered_white4=%d/%d full=%d\n",plans.size()-4,outer,used,outer*222,ok);
}
