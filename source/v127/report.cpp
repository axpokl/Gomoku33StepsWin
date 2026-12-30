// Join every PASS candidate to its own real-board check. All conclusions here
// are engine results, not certificates. Retain the published numbers separately.
#define _WIN32_WINNT 0x0A00
#include "../game/engine.hpp"
#include "../game/published.hpp"
#include "../v123/trial.hpp"
const string path126="map/v126/";
using Row126=vector<string>;
vector<Row126> table126(string file){
 ifstream f(((file=="rapfi"||file=="tight_rapfi")?string("map/v127/"):path126)+file+".csv");string s;require(getline(f,s));vector<Row126> rows;
 while(getline(f,s))rows.push_back(split(s));
 return rows;
}
int valid(const Row126&a,int i,int d){
 require(a.size()==12&&stoi(a[0])==i&&stoi(a[4])==d&&stoi(a[5])==21&&stoi(a[6])==21);
 int n=stoi(a[8]);
 if(a[11]=="0")return 0;
 require(a[11]=="1"&&n>d&&n%2&&n<=21&&a[7]=="-M"+to_string(n-d)&&a[9].size());
 return n;
}
struct Proof{int n=0,b=-1,v=-1,m=-1,task=-1,retry=-1;};
int main(){
 openCompact(book);applyPublished(book);auto page=book.page(0);
 auto old=read("v87.csv");auto&r=old[0];
 auto a=table126("rapfi"),b=table126("h4_rapfi"),f=table126("fifth_rapfi");
 auto trials=table126("real"),fifths=table126("fifth_real");
 require(a.size()==118&&b.size()==1&&trials.size()==892&&fifths.size()==444);
 int h4=z("h4"),e5=z("e5");
 require(z(b[0][2])==h4&&z(b[0][3])==r.move[h4]);
 int bonus=valid(b[0],0,3);
 vector<Key> keys(f.size());vector<int> done(f.size());
 map<Key,pair<int,int>> retry;
 auto tightened=table126("tight_rapfi");
 for(int j=0;j<tightened.size();j++){
  auto&line=tightened[j];int id=stoi(line[1]),v=z(line[2]),k=z(line[3]),goal=stoi(line[5]);
  auto pos=old.at(id).pos;
  require(!pos[v]&&!pos[k]&&k!=v&&old.at(id).move[v]==k&&goal<=old.at(id).cap[v]);
  pos[v]=8;pos[k]=1;
  if(line[11]=="0")continue;
  int n=stoi(line[8]);
  require(line[11]=="1"&&stoi(line[0])==j&&stoi(line[4])==5&&n>5&&n%2&&n<=goal&&line[7]=="-M"+to_string(n-5));
  require(retry.emplace(canonical(pos),make_pair(n,j)).second);
 }
 Proof pass[225]{};
 int accepted[225]{},preferred[225]{},count5[225]{};
 for(auto&u:fifths){
  int w=z(u[0]),m=z(u[1]),v=z(u[2]),k=z(u[3]),i=stoi(u[5]);
  require((w==h4||w==e5)&&m==r.move[w]);auto&p=old.at(r.link[w]/8);
  require(!p.pos[v]&&p.move[v]==k&&p.cap[v]==stoi(u[4]));
  auto board=p.pos;board[v]=8;require(!board[k]);board[k]=1;
  auto key=canonical(board);auto&c=f.at(i);
  if(!done.at(i)++){
   require(z(c[2])==v&&z(c[3])==k&&stoi(c[1])==r.link[w]/8);keys[i]=key;
  }else require(key==keys[i]);
  int n=valid(c,i,5),task=-1;count5[w]++;
  auto best=retry.find(key);
  if(best!=retry.end()&&best->second.first<n){n=best->second.first;task=best->second.second;}
  if(!n)continue;
  ++accepted[w];preferred[w]+=n<=p.cap[v];if(n>p.cap[v])continue;
  // Map both templates to one black 3 (G9), keeping white 2 virtual.
  for(int t=0;t<8;t++)if(transform(t,m)==r.move[h4]){
   int x=transform(t,w),y=transform(t,v),z5=transform(t,k);
   require(x!=y&&x!=z5&&y!=z5);
   auto&entry=pass[y];if(!entry.n||n<entry.n)entry={n,x,y,z5,i,task};
  }
 }
 require(count5[h4]==222&&count5[e5]==222&&find(done.begin(),done.end(),0)==done.end());
 ofstream p("map/v127/pass_rapfi.csv");
 p<<"white2,black3,white4,black5,virtual_white2,fifth_task,tight_task,rapfi_total\n";
 int good=0,top=0;
 for(int y=0;y<225;y++)if(y!=112&&y!=r.move[h4]){
  auto&c=pass[y];good+=!!c.n;top=max(top,c.n);
  p<<"PASS,g9,"<<pt(y)<<","<<(c.n?pt(c.m):"")<<","<<(c.n?pt(c.b):"")<<","<<(c.n?to_string(c.task):"")<<","<<(c.retry>=0?to_string(c.retry):"")<<","<<c.n<<"\n";
 }
 printf("H4_white4=%d/222 within_own=%d E5_white4=%d/222 within_own=%d pass_white4=%d/223 merged_upper=%d\n",accepted[h4],preferred[h4],accepted[e5],preferred[e5],good,good==223?top:0);
 map<int,int> options[225];int hits=0;set<int> unique;
 for(auto&u:trials){
  int w=z(u[0]),m=z(u[3]),i=stoi(u[4]);auto&c=a.at(i);
  int n=valid(c,i,3);bool same=false;
  int q=z(c[2]),black=z(c[3]);
  for(int t=0;t<8;t++)if(transform(t,q)==w&&transform(t,black)==m)same=true;
  require(same&&w!=m&&w!=112&&m!=112&&r.cap[w]==stoi(u[2]));
  if(q==h4&&black==r.move[h4]&&bonus&&(!n||bonus<n))n=bonus;
  require(options[w].emplace(m,n).second);
  if(n){hits++;unique.insert(i);}
 }
 ofstream out("map/v127/white2.csv");
 out<<"white2,source,reference_total,game_black3,game_total,g7,i7,g9,i9,best_rapfi_black3,rapfi_total,remaining_from_white2,keeps_game_move\n";
 int cnt[2]{},same[2]{},tested[2]{},best[225]{};
 for(int w=0;w<225;w++)if(w!=112){
  int isOld=r.link[w]!=0,bestMove=-1;
  tested[isOld]++;out<<pt(w)<<","<<(isOld?"wl":"outer")<<","<<int(r.cap[w])<<","<<pt(page.move[w])<<","<<int(page.cap[w]);
  for(int m:{96,98,126,128}){
   out<<",";if(w==m){out<<"occupied";continue;}
   int n=options[w].at(m);out<<n;
   if(n&&(!best[w]||n<best[w]||(n==best[w]&&page.move[w]==m))){best[w]=n;bestMove=m;}
  }
  if(best[w]){cnt[isOld]++;same[isOld]+=bestMove==page.move[w];}
  out<<","<<(best[w]?pt(bestMove):"")<<","<<best[w]<<","<<(best[w]?best[w]-1:0)<<","<<(bestMove==page.move[w])<<"\n";
 }
 for(int w=0;w<225;w++)for(int t=0;t<8;t++)require(best[w]==best[transform(t,w)]);
 require(out&&p&&tested[0]==172&&tested[1]==52);
 printf("independent=%zu/118 actual_matches=%d/892 covered=%d/224 outer=%d/172 original=%d/52 same_game_black3=%d H4=%d E5=%d\n",unique.size(),hits,cnt[0]+cnt[1],cnt[0],cnt[1],same[0]+same[1],best[h4],best[e5]);
}
