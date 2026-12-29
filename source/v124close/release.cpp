#define _WIN32_WINNT 0x0A00
#include "gains.hpp"
#include "../game/compact.hpp"
#include "../v124sym/symmetry.hpp"
#define main localAudit
#include "audit.cpp"
#undef main
struct Clone { Page p; Board b; int d,goal,orig; };
map<int,Clone> rows;
map<pair<int,int>,int> copied;
int serial124=2950000;
Book old;
struct Choice {int id,w;};
vector<Choice> changed;
int allocate(){
 while(old.entries.at(serial124))serial124--;
 return serial124--;
}
int tree(Ext&x,const Board&b,int d,int goal){
 int id=allocate();
 auto&r=rows[id];r.b=b;r.d=d;r.goal=goal;r.orig=-1;require(x.next.size()==225-d);
 for(auto&[w,a]:x.next){
  auto c=b;c[w]=8;c[a.m]=1;require(!b[w]&&!b[a.m]&&w!=a.m&&!won(c,w));
  r.p.move[w]=a.m;
  if(a.next.empty())r.p.cap[w]=a.cap;
  else{
   require(!won(c,a.m));int h=tree(a,c,d+2,goal);
   r.p.link[w]=8*h;r.p.cap[w]=sym124::maxCap(rows.at(h).p);
  }
  changed.push_back({id,w});
 }
 return id;
}
int clone124(int k,int goal){
 auto key=make_pair(k,goal);if(copied.count(key))return copied.at(key);
 auto&u=g[k];int id=allocate();copied.emplace(key,id);
 auto&r=rows[id];r.b=u.pos;r.d=u.d;r.goal=goal;r.orig=u.id;
 auto&p=r.p;p=old.page(u.id);
 for(int w=0;w<225;w++)if(p.cap[w]>goal){
  auto it=lookup.find({k,w});
  if(it!=lookup.end()&&selected.count(it->second)){
   auto&x=roots.at(it->second);p.move[w]=x.m;p.link[w]=0;p.cap[w]=x.cap;
   if(!x.next.empty()){
    auto b=u.pos;b[w]=8;b[x.m]=1;
    require(!won(b,w)&&!won(b,x.m));int h=tree(x,b,u.d+2,goal);
    p.link[w]=8*h;p.cap[w]=sym124::maxCap(rows.at(h).p);
   }
   changed.push_back({id,w});
  }else if(delta[k][w]){
   require(!extra.count({k,w}));p.move[w]=delta[k][w]-1;p.link[w]=0;p.cap[w]=values[k][w];changed.push_back({id,w});
  }else{
   int l=p.link[w];require(l>0);int h=clone124(ix.at(l/8),goal);
   p.link[w]=h*8+l%8;p.cap[w]=sym124::maxCap(rows.at(h).p);
  }
  require(p.cap[w]&&p.cap[w]<=goal);
 }
 return id;
}
struct Group124{
 Board b;vector<Choice> items;
 int m=-1,cap=99,link=0,match=0,retained=-1,retainedCap=99;
};
vector<Group124> groups;
unordered_multimap<U,int> indexed;
int frame(const Board&b,int w,const Board&v,int preferred=-1,int desired=-1){
 for(int t=0;t<8;t++){
  if(preferred>=0&&cell[t][preferred]!=desired)continue;
  bool ok=true;
  for(int j=0;j<225;j++)if((j==w?8:b[j])!=v[cell[t][j]]){ok=false;break;}
  if(ok)return t;
 }
 return -1;
}
int alignGroup(const Board&b,int w,int m,int cap,int l,int id){
 U key=Hashed(b).white(w);auto range=indexed.equal_range(key);
 int index=-1,t=0;
 for(auto i=range.first;i!=range.second;i++){
  int rot=frame(b,w,groups[i->second].b);
  if(rot>=0){index=i->second;t=rot;break;}
 }
 if(index<0){index=groups.size();indexed.emplace(key,index);auto&r=groups.emplace_back();r.b=b;r.b[w]=8;}
 auto&r=groups[index];r.items.push_back({id,w});int black=cell[t][m];
 if(cap<r.cap||(cap==r.cap&&!l&&r.link)){r.m=black;r.cap=cap;r.link=l;}
 return index;
}
struct Update124{int id,w,rot,index;};vector<Update124> unify;
void compareRetained(const Hashed&h,const Board&b,int w,int m,int cap,int l,int id){
 auto range=indexed.equal_range(h.white(w));
 for(auto i=range.first;i!=range.second;i++){
  auto&r=groups.at(i->second);int t=frame(b,w,r.b);if(t<0)continue;
  r.match++;checked++;
  if(frame(b,w,r.b,m,r.m)>=0)continue;
  if(l||cap>r.cap||r.link){
   unify.push_back({id,w,t,i->second});continue;
  }
  int black=cell[t][m];
  if(r.retained!=-1&&r.retained!=black)conflicts++;
  r.retained=black;r.retainedCap=min(r.retainedCap,cap);
 }
}
void scan(){
 mt19937_64 rng(124);for(int a=0;a<8;a++)for(int z=0;z<225;z++)cell[a][z]=transform(a,z);
 for(auto&r:salt)for(auto&x:r)x=rng();
 map<int,Board> updates;
 for(auto [id,w]:changed){
  auto&r=rows.at(id);auto&p=r.p;
  alignGroup(r.b,w,p.move[w],p.cap[w],p.link[w],id);updates[id][w]=1;
 }
 map<int,Board> corners;
 vector<bool> seen(3000000);vector<int> queue{0};seen[0]=true;
 int count=0;
 for(int j=0;j<int(queue.size());j++){
  int id=queue[j];bool fresh=rows.count(id);auto p=fresh?rows.at(id).p:old.page(id);
  auto b=fresh?rows.at(id).b:ix.at(id)>=0?g[ix.at(id)].pos:corners.at(id);
  Hashed h(b);Board*mark=fresh?&updates[id]:nullptr;
  for(int w=0;w<225;w++)if(p.cap[w]){
   int m=p.move[w],l=p.link[w];count++;
   if(!mark||!(*mark)[w])compareRetained(h,b,w,m,p.cap[w],l,id);
   if(!l||seen[l/8])continue;
   if(ix.at(l/8)<0&&!rows.count(l/8)){
    auto&c=corners[l/8];for(int a=0;a<225;a++){int v=cell[l%8][a];c[a]=v==w?8:v==m?1:b[v];}
   }
   seen[l/8]=true;queue.push_back(l/8);
  }
 }
 int replaced=0,adjusted=0;
 for(auto&r:groups){
  if(r.retained!=-1){r.m=r.retained;r.cap=r.retainedCap;adjusted++;}
  for(auto [id,w]:r.items){
   auto&u=rows.at(id);auto&p=u.p;int t=frame(u.b,w,r.b);
   require(t>=0&&r.cap<=p.cap[w]);
   if(frame(u.b,w,r.b,p.move[w],r.m)>=0)continue;
   require(!p.link[w]&&!r.link);p.move[w]=inv[t][r.m];p.cap[w]=r.cap;replaced++;
  }
 }
 ofstream aligned(folder+"shared.csv");aligned<<"id,white,old_move,old_cap,old_link,new_move,new_cap,new_link\n";
 for(auto [id,w,t,index]:unify){
  require(ix.at(id)>=0);auto&v=g.at(ix[id]);
  if(!rows.count(id))rows[id]={old.page(id),v.pos,v.d,33,id};
  auto&u=rows.at(id);auto&p=u.p;auto&r=groups[index];
  int m=inv[t][r.m],l=0;require(p.cap[w]>=r.cap&&!u.b[m]&&m!=w);
  if(r.link){
   auto&sub=rows.at(r.link/8);int rot=0;
   for(;rot<8;rot++){
    bool same=true;
    for(int a=0;a<225;a++){int z=cell[rot][a];if(sub.b[a]!=(z==w?8:z==m?1:u.b[z])){same=false;break;}}
    if(same)break;
   }
   require(rot<8);l=(r.link/8)*8+rot;
  }
  aligned<<id<<","<<pt(w)<<","<<pt(p.move[w])<<","<<p.cap[w]+0<<","<<p.link[w]<<","<<pt(m)<<","<<r.cap<<","<<l<<"\n";
  p.move[w]=m;p.cap[w]=r.cap;p.link[w]=l;changed.push_back({id,w});
 }
 require(aligned);
 printf("unified_retained=%zu\n",unify.size());
 printf("pages=%zu edges=%d overlay=%zu copied=%zu changed=%zu unique_white=%zu overlaps=%d realigned=%d use_retained=%d conflicts=%d\n",queue.size(),count,rows.size(),copied.size(),changed.size(),groups.size(),checked,replaced,adjusted,conflicts);
 require(!conflicts);
 vector<vector<int>> levels(32);
 for(int id:queue)levels[rows.count(id)?rows.at(id).d:ix.at(id)>=0?g[ix.at(id)].d:0].push_back(id);
 int capUpdates=0;
 for(int d=31;d>=1;d-=2)for(int id:levels[d]){
  if(!rows.count(id)){
   auto p=old.page(id);bool edit=false;
   for(int w=0;w<225;w++)if(int c=p.link[w]/8;c&&rows.count(c)){
    int h=sym124::maxCap(rows.at(c).p);require(h<=p.cap[w]);
    if(h<p.cap[w]){edit=true;p.cap[w]=h;capUpdates++;}
   }
   if(!edit)continue;
   auto&u=g.at(ix[id]);rows[id]={p,u.pos,u.d,33,id};
  }
  auto&r=rows.at(id);
  for(int w=0;w<225;w++)if(int c=r.p.link[w]/8;c&&rows.count(c)){
   int h=sym124::maxCap(rows.at(c).p);require(h<=r.p.cap[w]);r.p.cap[w]=h;
  }
 }
 printf("adjusted_caps=%d release_pages=%zu\n",capUpdates,rows.size());
 auto former=old.page(0);int altered=0;
 for(int w=0;w<225;w++)if(former.cap[w]!=rows[0].p.cap[w])altered++;
 require(altered==12);
}
void build(){
 prepareOuter();openCompact(old);applyCorners(old);applySymmetry124(old);
 auto&root=rows[0];root.b[112]=1;root.p=old.page(0);root.d=1;root.goal=33;root.orig=0;
 int n=0;
 for(int w=0;w<225;w++)if(w!=112){
  int l=root.p.link[w],k=ix.at(l/8);if(k<0||!goals[k])continue;
  int h=clone124(k,goals[k]);root.p.link[w]=h*8+l%8;root.p.cap[w]=sym124::maxCap(rows.at(h).p);
  require(root.p.cap[w]<=goals[k]);n++;
 }
 require(n==12);scan();
}

struct Screening{map<Key,int> needs;map<Key,int> present;};
void checkAI(bool listOnly){
 Screening x;
 for(auto edge:changed){
  auto[id,w]=edge;auto&r=rows.at(id);int m=r.p.move[w];
  auto b=r.b;require(!b[w]&&!b[m]&&w!=m);b[w]=8;require(!won(b,w));b[m]=1;
  if(won(b,m)){require(r.p.cap[w]==r.d+2&&!r.p.link[w]);continue;}
  Key key=canonical(b);auto it=x.needs.emplace(key,r.p.cap[w]);it.first->second=min(it.first->second,int(r.p.cap[w]));
 }
 ifstream localAI(folder+"outer_rapfi.csv");string record;require(getline(localAI,record));int task=0;
 for(auto&t:worklist){
  require(getline(localAI,record));auto c=split(record);
  require(stoi(c[0])==task++&&stoi(c[1])==t.id&&z(c[2])==t.w&&z(c[3])==t.m&&stoi(c[4])==t.d&&stoi(c[5])==t.limit&&stoi(c[11])==1);
  if(t.terminal){require(c[7]=="five");continue;}
  int total=stoi(c[8]);require(total>t.d&&total<=t.limit&&c[7]=="-M"+to_string(total-t.d)&&!t.pos[z(c[9])]);
  auto key=canonical(t.pos);auto i=x.needs.find(key);
  if(i!=x.needs.end()&&t.limit<=i->second)x.present[key]=1;
 }
 require(!getline(localAI,record));
 int local=x.present.size();
 ifstream f(dest+"rapfi.csv");string s;require(getline(f,s));
 while(getline(f,s)){
  auto c=split(s);if(c[7]=="five")continue;
  int id=stoi(c[1]);auto&u=g.at(ix.at(id));int d=stoi(c[4]);
  if(u.d+2!=d)continue;
  auto b=u.pos;int w=z(c[2]),m=z(c[3]);require(!b[w]&&!b[m]);b[w]=8;b[m]=1;
  auto key=canonical(b);auto it=x.needs.find(key);if(it==x.needs.end())continue;
  int n=stoi(c[8]);
  if(n>u.d+2&&n<=it->second&&c[7]=="-M"+to_string(n-d)&&stoi(c[11]))x.present[key]=2;
 }
 ofstream miss(folder+"extra_ai.csv");miss<<"id,white,black,ply,cap,black_stones,white_stones\n";
 for(auto [id,w]:changed){
  auto&r=rows.at(id);int m=r.p.move[w];auto b=r.b;b[w]=8;b[m]=1;auto key=canonical(b);
  if(won(b,m)||x.present.count(key))continue;
  string a,c;for(int j=0;j<225;j++)if(b[j])(b[j]==1?a:c)+=pt(j);
  miss<<id<<","<<pt(w)<<","<<pt(m)<<","<<r.d+2<<","<<x.needs.at(key)<<","<<a<<","<<c<<"\n";
 }
 miss.close();require(miss);if(listOnly)return;
 int baseline=x.present.size()-local;
 ifstream extras(folder+"extra_ai.csv"),res(folder+"extra_rapfi.csv");
 if(res){
  string entry;require(getline(extras,entry)&&getline(res,s));set<Key> seen;int count=0;
  while(getline(extras,entry)){
   auto c=split(entry);Board b{};for(int j:{5,6}){char*h=c[j].data();while(*h)b[tactics::coord(h)]=j==5?1:8;}
   auto key=canonical(b);if(!seen.insert(key).second)continue;
   require(getline(res,s));auto a=split(s);
   require(stoi(a[0])==count++&&a[1]==c[0]&&a[2]==c[1]&&a[3]==c[2]&&a[4]==c[3]&&a[5]==c[4]&&stoi(a[11])==1);
   int d=stoi(a[4]),v=stoi(a[8]);require(v>d&&v<=x.needs.at(key)&&a[7]=="-M"+to_string(v-d)&&!b[z(a[9])]);
   x.present[key]=3;
  }
  require(!getline(res,s));
 }
 printf("v123_reused=%d additional=%zu\n",baseline,x.present.size()-baseline-local);
 printf("needed_ai=%zu local=%d covered=%zu missing=%zu\n",x.needs.size(),local,x.present.size(),x.needs.size()-x.present.size());
 require(x.needs.size()==x.present.size());
}
void emit(){
 vector<Byte> data;
 auto push=[&](int n){for(int i=0;i<4;i++)data.push_back(unsigned(n)>>(i*8));};
 push(rows.size());int edits=0;
 for(auto&[id,u]:rows){
  auto&p=u.p;
  push(id);push(old.entries.at(id)?sym124::signature(old.page(id)):0);
  int moves[225]{},caps[34]{};
  for(int w=0;w<225;w++)if(p.cap[w]){moves[p.move[w]]++;caps[p.cap[w]]++;}
  int m=max_element(moves,moves+225)-moves,v=max_element(caps,caps+34)-caps;
  for(int w=0;w<225;w++)if(!p.cap[w])p.move[w]=m;
  if(old.entries.at(id))edits++;
  sym124::encode(p,m,v,data);
 }
 vector<Byte> compressed(data.size()+4096);size_t bytes=0;COMPRESSOR_HANDLE z;
 require(CreateCompressor(5,nullptr,&z));require(Compress(z,data.data(),data.size(),compressed.data(),compressed.size(),&bytes));CloseCompressor(z);
 unsigned sum=2166136261u;for(size_t i=0;i<bytes;i++)sum=(sum^compressed[i])*16777619u;
 ofstream f(folder+"close.g33c",ios::binary);f.write((char*)compressed.data(),bytes);f.close();require(f);
 ofstream h("source/v124close/fingerprint.hpp");
 h<<"#pragma once\nnamespace close124 {\ninline constexpr unsigned checksum="<<sum<<"u;\ninline constexpr int rawSize="<<data.size()<<", bytes="<<bytes<<", pages="<<rows.size()<<";\n}\n";h.close();require(h);
 printf("pages=%zu patched=%d new=%zu raw=%zu compressed=%zu checksum=%u\n",rows.size(),edits,rows.size()-edits,data.size(),bytes,sum);
}
int main(int argc,char**argv){
 bool listOnly=argc==2&&string(argv[1])=="--prepare";
 setbuf(stdout,nullptr);build();checkAI(listOnly);if(!listOnly)emit();return 0;
}

