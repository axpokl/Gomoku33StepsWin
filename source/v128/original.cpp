// Match the original wl positions by both stone sets. Bloom filters only
// discard impossible matches. Every positive lookup requires an exact key.
#include "../v127/positions.hpp"
using U128=unsigned long long;
struct Wl128{
 int source=-1,ply=0,limit=0,exact=0,duplicates=0;
 int minCap=100,maxCap=0,minNow=100,maxNow=0,count=0;
 int page=-1,w=-1,m=-1,kind=-1;string key;
};
U128 salt128[9][225][8];
vector<Byte> bloom(1<<25);
unordered_map<Key,int,Hash> ids;
vector<Wl128> raw;
struct Counts128{
 long long n=0,same=0,slow=0,fast=0;
 map<int,long long> dif;
 void add(int d){n++;same+=d==0;slow+=d>0;fast+=d<0;dif[d]++;}
};
map<string,Counts128> stats;
const string type128[]={"parent","white","leaf"};
int main(){
 loadPositions();for(int c:{1,8})for(int j=0;j<225;j++)for(int t=0;t<8;t++)salt128[c][j][t]=cert::mix(4096*c+transform(t,j));
 vector<Board> total(all.size());ifstream scan("map/v128/solved.tmp",ios::binary);
 require(scan.read((char*)total.data(),225*all.size())&&scan.peek()==EOF);
 const string path="map/v128/";
 ifstream f(path+"wl.csv.tmp");string line;require(getline(f,line));
 int rows=0,valid=0,dups=0,skipped=0;ofstream no(path+"missing_limits.csv");no<<"source,ply,page,white,black,wl_key\n";
 raw.reserve(1200000);ids.reserve(1400000);
 while(getline(f,line)){
  auto a=split(line);rows++;require(a.size()==12);
  int ply=stoi(a[7]),score=stoi(a[4]),original=stoi(a[10]);
  bool black=ply%2;
  bool ok=black?(a[3]=="w"&&score<-10000&&(a[6]=="upper"||a[6]=="exact")):
   (a[3]=="l"&&score>10000&&(a[6]=="lower"||a[6]=="exact"));
  if(ok)require(original==ply+30000-abs(score));
  ok=ok&&original>=ply&&original%2==1;
  valid+=ok;
  if(ply>29){skipped++;continue;}
  auto b=split(a[2],'-');require(b.size()==6);
  Board p{};U128 h[8]{};int n=0;
  for(int j:{3,4})for(char*s=b[j].data();*s;){
   int x=tactics::coord(s);require(x>=0&&x<225&&!p[x]);p[x]=j==3?1:8;n++;
   for(int t=0;t<8;t++)h[t]^=salt128[p[x]][x][t];
  }
  require(n==ply);
  if(p[112]!=1){skipped++;continue;}
  auto idx=cert::mix(*min_element(h,h+8))&((1<<28)-1);bloom[idx>>3]|=1<<(idx&7);
  auto it=ids.emplace(canonical(p),int(raw.size()));
  if(it.second)raw.emplace_back();else dups++;
  auto&r=raw[it.first->second];bool exact=a[6]=="exact";
  if(r.source<0||(ok&&(!r.limit||original<r.limit||(original==r.limit&&exact)))){
   r.source=stoi(a[0]);r.ply=ply;r.limit=ok?original:0;r.exact=exact;r.key=a[2];
  }
 }
 printf("raw_rows=%d usable_all=%d skipped_outside_explicit_plies_or_H8=%d indexed=%zu duplicated_raw=%d\n",rows,valid,skipped,raw.size(),dups);
 ofstream cases(path+"matched_entries.csv"),unique(path+"matched_positions.csv");
 cases<<"source,kind,ply,page,white,black,original,book,delta,replay,exact,wl_key\n";
 unique<<"source,kind,ply,original,book_min,book_max,delta_max,replay_min,replay_max,entries,page,white,black,exact,wl_key\n";
 int hits=0;
 for(int i=0;i<all.size();i++){
  auto&v=all[i];auto p=book.page(v.id);U128 h[8]{};
  for(int j=0;j<225;j++)if(v.b[j])for(int t=0;t<8;t++)h[t]^=salt128[v.b[j]][j][t];
  auto match=[&](int kind,int w,int m,U128 hash,int cap,int fresh){
   auto idx=cert::mix(hash)&((1<<28)-1);if(!(bloom[idx>>3]>>(idx&7)&1))return;
   Board b=v.b;if(w>=0)b[w]=8;if(m>=0)b[m]=1;
   auto it=ids.find(canonical(b));if(it==ids.end())return;
   auto&r=raw[it->second];require(r.ply==v.ply+kind&&fresh>0&&fresh<=cap);
   r.count++;hits++;
   if(cap>r.maxCap||(cap==r.maxCap&&kind==0)){r.maxCap=cap;r.page=v.id;r.w=w;r.m=m;r.kind=kind;}
   r.minCap=min(cap,r.minCap);r.minNow=min(r.minNow,fresh);r.maxNow=max(fresh,r.maxNow);
   if(!r.limit)return;
   auto add=[&](string k){stats[k].add(cap-r.limit);};
   add("entry_"+type128[kind]);add("entry_all");if(kind!=1)add("entry_black");
   if(r.ply==2)add("entry_white2");
   if(r.limit<=33){add("entry_le33");add("entry_le33_"+type128[kind]);}
   if(r.exact)add("entry_exact");
   cases<<r.source<<","<<type128[kind]<<","<<r.ply<<","<<v.id<<","<<(w<0?"":pt(w))<<","<<(m<0?"":pt(m))<<","<<r.limit<<","<<cap<<","<<cap-r.limit<<","<<fresh<<","<<r.exact<<","<<r.key<<"\n";
  };
  match(0,-1,-1,*min_element(h,h+8),v.upper,*max_element(total[i].begin(),total[i].end()));
  for(int w=0;w<225;w++)if(p.cap[w]){
   int m=p.move[w];U128 wh=~0ULL,bh=~0ULL;
   for(int t=0;t<8;t++){
    U128 k=h[t]^salt128[8][w][t];wh=min(wh,k);bh=min(bh,k^salt128[1][m][t]);
   }
   match(1,w,-1,wh,p.cap[w],total[i][w]);
   if(!p.link[w])match(2,w,m,bh,p.cap[w],total[i][w]);
  }
 }
 int shared=0,unknown=0,noentries=0,ambiguous=0,withheld=0;
 for(auto&r:raw){
  if(!r.count)continue;
  shared++;if(!r.limit){unknown++;noentries+=r.count;no<<r.source<<","<<r.ply<<","<<r.page<<","<<(r.w<0?"":pt(r.w))<<","<<(r.m<0?"":pt(r.m))<<","<<r.key<<"\n";continue;}
  ambiguous+=r.minCap!=r.maxCap;withheld+=r.limit>33;
  auto add=[&](string name){stats[name].add(r.maxCap-r.limit);};
  add("unique_all");add("unique_"+type128[r.kind]);
  if(r.kind!=1)add("unique_black");
  if(r.ply==2)add("unique_white2");
  if(r.limit<=33){
   add("unique_le33");add("unique_le33_"+type128[r.kind]);
   if(r.kind!=1)add("unique_le33_black");
  }
  if(r.exact)add("unique_exact");
  stats["unique_best_entry"].add(r.minCap-r.limit);
  stats["unique_replay"].add(r.maxNow-r.limit);
  unique<<r.source<<","<<type128[r.kind]<<","<<r.ply<<","<<r.limit<<","<<r.minCap<<","<<r.maxCap<<","<<r.maxCap-r.limit<<","<<r.minNow<<","<<r.maxNow<<","<<r.count<<","<<r.page<<","<<(r.w<0?"":pt(r.w))<<","<<(r.m<0?"":pt(r.m))<<","<<r.exact<<","<<r.key<<"\n";
 }
 printf("matching_entries=%d unique_positions=%d no_usable_limit_unique=%d no_usable_limit_entries=%d different_caps=%d old_limit_over33=%d\n",hits,shared,unknown,noentries,ambiguous,withheld);
 ofstream totals(path+"limits_summary.csv"),diff(path+"differences.csv");totals<<"set,comparable,faster,equal,slower\n";diff<<"set,book_minus_original,count\n";
 for(auto&kv:stats){
  auto&v=kv.second;totals<<kv.first<<","<<v.n<<","<<v.fast<<","<<v.same<<","<<v.slow<<"\n";
  for(auto&k:v.dif)diff<<kv.first<<","<<k.first<<","<<k.second<<"\n";
 }
 require(totals&&diff&&cases&&unique&&stats["entry_white2"].n==52&&stats["unique_white2"].n==10);
}
