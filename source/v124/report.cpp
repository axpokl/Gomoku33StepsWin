// Reconcile real coordinates, not counts from independent experimental batches.
// A local proof never changes the published number in this report.
#define _WIN32_WINNT 0x0A00
#include "../game/engine.hpp"
#include "../game/published.hpp"
#include "../v123/trial.hpp"
const string base124="map/v124/";
#ifdef H7_REPORT
const string outdir="map/v125/";
#else
const string outdir=base124;
#endif
struct Entry{int b,goal,old,now;string batch,path;};
map<pair<int,int>,Entry> trials;
void checkLog(string path,string marker){
 ifstream in(path);string l;while(getline(in,l))if(l.find(marker)!=string::npos)return;
 fprintf(stderr,"missing check %s : %s\n",path.c_str(),marker.c_str());exit(1);
}
void proof(string dir){
 if(dir=="map/v124close/"){
  for(auto mark:{"pending=0","unverified=0","conflicts=0 roundtrip_ok=1"})checkLog(dir+"check.log",mark);
 }else{
  checkLog(dir+"rapfi.log","pending=0");checkLog(dir+"verify.log","unverified=0");
  checkLog(dir+"outer_pack.log","conflicts=0 roundtrip_ok=1");
 }
}
int main(){
 openCompact(book);applyPublished(book);auto root=book.page(0);auto ref=read("v87.csv");
 auto readFile=[](string f,auto fn){
  ifstream in(f);string s;require(getline(in,s));while(getline(in,s))if(s.size())fn(split(s));
 };
 readFile(dest+"white4_pending.csv",[&](auto c){
  int w=z(c[0]),v=z(c[2]),b=z(c[1]),goal=stoi(c[5]),d=stoi(c[6]);
  require(root.move[w]==b&&w!=v&&v!=b&&w!=112&&v!=112&&goal==ref[0].cap[w]&&d>goal);
  require(trials.emplace(make_pair(w,v),Entry{b,goal,d,d}).second);
 });
 require(trials.size()==3588);proof(base124);
 readFile(base124+"probe.csv",[&](auto c){
  int d=stoi(c[9]);if(!d)return;
  for(auto&[key,r]:trials){
   auto[w,v]=key;if(d>r.goal||d>=r.now)continue;
   for(int t=0;t<8;t++){
    int a=transform(t,z(c[0])),s=transform(t,z(c[2]));
    if(transform(t,z(c[1]))!=r.b||!((a==w&&s==v)||(a==v&&s==w)))continue;
    int m=transform(t,z(c[8]));require(m!=w&&m!=v&&m!=112&&m!=r.b);
    r.now=d;r.batch="template";break;
   }
  }
 });
 vector<string> batches={"close","wl","flower"};
 // Do not combine an unfinished extension with prior local proofs.
 ifstream log("map/v124deep/search.log");string ln;bool finished=false;
 while(getline(log,ln)){
  int n=0,k=0;
  if(sscanf(ln.c_str(),"ply=3 opened=%d complete=%d",&n,&k)==2){
   require(k>=0&&k<=n);if(k>0)batches.push_back("deep");finished=true;
  }
 }
 require(finished);
#ifdef H7_REPORT
 batches.push_back("h7");
 auto checkedBatch=[&](string name,string file,int expected){
  ifstream input("map/v125"+name+"/"+file+".log");bool finished=false;
  while(getline(input,ln)){
   int a,b;if(sscanf(ln.c_str(),"restored=%d/%d",&a,&b)==2){
    require(!finished&&a>=0&&a<=b&&b==expected);
    if(a||name=="tail")batches.push_back(name);
    finished=true;
   }
  }
  require(finished);
 };
 checkedBatch("focus","guided",5);
 checkedBatch("pair","pair",2);
 checkedBatch("tail","tail",1);
#endif
 for(string batch:batches){
  string dir=batch=="h7"?"map/v125/":
   (batch=="focus"||batch=="pair"||batch=="tail"?"map/v125":"map/v124")+batch+"/";
  proof(dir);
  readFile(dir+"white4.csv",[&](auto c){
   int w=z(c[0]),v=z(c[2]),d=stoi(c[5]);auto it=trials.find({w,v});
   if(it==trials.end())return;
   auto&r=it->second;require(r.b==z(c[1])&&r.goal==stoi(c[3])&&r.old==stoi(c[4]));
   if(d){require(d>=5&&d%2&&d<=r.goal);if(d<r.now){r.now=d;r.batch=batch;}}
   else if(c.size()>6&&c[6].size())r.path=c[6];
  });
 }
 ofstream total(outdir+"white2.csv"),left(outdir+"white4_pending.csv"),gain(outdir+"white4_gains.csv"),live(outdir+"game_over_limit.csv");
 string head="white2,black3,white4,source,goal,v123,local_upper,batch,first_pending_path\n";
 left<<head;gain<<head;
 total<<"white2,source,black3,goal,game_limit,game_ok,game_fourth_over,v123_fourth_over,template,close,wl,flower,deep,h7,focus,pair,tail,remaining_after_trials\n";
 live<<"white2,black3,white4,black5,source,goal,game_total,excess\n";
 int publicOK=0,prior=0,open=0,nwl=0,wlOpen=0,wlOK=0,seen[225]{},real=0,gameGaps=0;
 map<string,int> gains;
 readFile(dest+"white2.csv",[&](auto c){
  int w=z(c[0]),b=root.move[w],lim=stoi(c[3]),l=root.link[w],current=root.cap[w];
  require(!seen[w]++&&b==z(c[2])&&l&&lim==ref[0].cap[w]);
  auto p=book.page(l/8);int n=0,bad=0,high=0,todo=0,before=0;
  map<string,int> group;
  for(int j=0;j<225;j++)if(p.cap[j]){
   int v=transform(l%8,j),m=transform(l%8,p.move[j]),d=p.cap[j];
   require(v!=w&&v!=112&&v!=b&&m!=112&&m!=v&&m!=w&&m!=b&&d<=current);
   n++;high=max(high,d);
   if(d>lim){bad++;live<<pt(w)<<","<<pt(b)<<","<<pt(v)<<","<<pt(m)<<","<<c[1]<<","<<lim<<","<<d<<","<<d-lim<<"\n";}
   auto it=trials.find({w,v});if(it==trials.end())continue;
   auto&r=it->second;before++;
   if(r.now<=lim){gains[r.batch]++;group[r.batch]++;}else todo++;
   (r.now>lim?left:gain)<<pt(w)<<","<<pt(b)<<","<<pt(v)<<","<<c[1]<<","<<lim<<","<<r.old<<","<<r.now<<","<<r.batch<<","<<(r.now>lim?r.path:"")<<"\n";
  }
  require(n==222&&current==high&&before==stoi(c[9]));
  real+=n;gameGaps+=bad;publicOK+=!bad;prior+=before;open+=todo;
  if(c[1]=="wl"){nwl++;wlOK+=!bad;wlOpen+=todo;}
  total<<pt(w)<<","<<c[1]<<","<<pt(b)<<","<<lim<<","<<current<<","<<!bad<<","<<bad<<","<<before<<","<<group["template"]<<","<<group["close"]<<","<<group["wl"]<<","<<group["flower"]<<","<<group["deep"]<<","<<group["h7"]<<","<<group["focus"]<<","<<group["pair"]<<","<<group["tail"]<<","<<todo<<"\n";
 });
#ifdef H7_REPORT
 ofstream sixth(outdir+"white6_progress.csv");
 sixth<<"white2,black3,white4,original_black5,white6,first_limit,tail_limit,white4_now_within,white4_batch,covered,first_open_path\n";
 map<string,vector<string>> tail;
 readFile("map/v125tail/white6.csv",[&](auto c){
  require(c[0]=="h7"&&c[1]=="g7"&&c[2]=="i8"&&c[3]=="f6"&&tail.emplace(c[4],c).second);
 });
 int all6=0,ok6=0,covered=0;
 readFile(outdir+"white6.csv",[&](auto c){
  auto&r=trials.at({z(c[0]),z(c[2])});bool now=r.now<=r.goal;
  int d=stoi(c[6]);require(!d||d<=r.goal);
  int late=0;string path=c.size()>7?c[7]:"";
  if(c[2]=="i8"){
   auto t=tail.at(c[4]);late=stoi(t[6]);require(late==0||(late>=7&&late<=r.goal&&late%2));
   path=late?"":t.at(7);tail.erase(c[4]);
  }
  bool full=now||d||late;require(full||path.size());
  all6++;ok6+=!!d;covered+=full;
  for(int j=0;j<5;j++)sixth<<c[j]<<",";
  sixth<<d<<","<<late<<","<<now<<","<<r.batch<<","<<full<<","<<(full?"":path)<<"\n";
 });
 require(all6==57&&tail.empty()&&sixth);printf("white6=%d initially_passed=%d covered_including_new_parent=%d pending=%d\n",all6,ok6,covered,all6-covered);
#endif
 require(nwl==52&&prior==3588&&real==49728&&live&&total&&left&&gain);
 printf("game_total=224 game_met=%d game_wl=%d/52 game_v87=%d/172 game_white4_over=%d/49728\n",publicOK,wlOK,publicOK-wlOK,gameGaps);
 printf("trial_prior=%d template=%d close=%d wl=%d flower=%d deep=%d h7=%d focus=%d pair=%d tail=%d recovered=%d left=%d left_wl=%d\n",prior,gains["template"],gains["close"],gains["wl"],gains["flower"],gains["deep"],gains["h7"],gains["focus"],gains["pair"],gains["tail"],prior-open,open,wlOpen);
}
