#define _WIN32_WINNT 0x0A00
#define KEEP_ENTRIES
#define OUTER_CHECK
#include "gains.cpp"
#include <compressapi.h>
namespace model{
using namespace cert;
// Same deterministic evaluator as source/v120/policy.cpp
// One scoring function. A difference array handles the current white move.
// Transform ties by lexicographic order of both coloured sets, then by point.
struct Eval{
 int base[N],delta[N][N],frames[8],nf;
 static int weight(int x){
  switch(x){case 4:return 1000000;case 32:return 20000;case 3:return 500;
   case 24:return 110;case 2:return 8;case 16:return 3;default:return 0;}
 }
 using Bits=array<Q,4>;
 Bits whites[8];
 static void add(Bits&a,int z){a[z/64]|=1ULL<<(63-z%64);}
 void setup(const U*b){
  Bits highest{};nf=0;
  for(int t=0;t<8;t++){
   Bits v{};whites[t]={};
   for(int z=0;z<N;z++)if(b[z])add(b[z]==1?v:whites[t],symmetry[t][z]);
   if(v>highest){highest=v;nf=0;}if(v==highest)frames[nf++]=t;
  }
  memset(base,0,sizeof base);memset(delta,0,sizeof delta);
  for(auto l:runs){
   int sum=0,free[5],n=0;
   for(int j=0;j<5;j++){int z=l.first+j*l.step;sum+=b[z];if(!b[z])free[n++]=z;}
   int a=weight(sum),d=weight(sum+8)-a;
   if(!a&&!d)continue;
   for(int j=0;j<n;j++){base[free[j]]+=a;for(int k=0;k<n;k++)delta[free[k]][free[j]]+=d;}
  }
 }
 int pick(const U*b,int w)const{
  int t=frames[0];if(nf>1){
   Bits mx{};for(int j=0;j<nf;j++){int f=frames[j];auto v=whites[f];add(v,symmetry[f][w]);if(v>mx){mx=v;t=f;}}
  }
  int best=-1,m=-1;
  for(int z=0;z<N;z++)if(!b[z]&&z!=w){
   int a=base[z]+delta[w][z];
   if(a>best||(a==best&&symmetry[t][z]<symmetry[t][m])){best=a;m=z;}
  }
  require(m>=0);return m;
 }
};

}
using Bytes123=vector<Byte>;
void append(Bytes123&v,int n){require(n>=0);do{v.push_back((n&127)+(n>127?128:0));n>>=7;}while(n);}
int take(const Bytes123&v,size_t&at){
 int n=0;for(int i=0;i<28;i+=7){int b=v.at(at++);n|=(b&127)<<i;if(b<128)return n;}throw runtime_error("invalid integer");
}
struct ProofRec{int type,d,order;Bytes123 bytes;};
struct GroupRow{int id;Board b;map<int,int> edge;};
#ifdef SWAP_CHECK
const string bundle="swap";
#else
const string bundle="outer";
#endif
int main(){
 setbuf(stdout,nullptr);prepareOuter();
 ifstream f(dest+bundle+"_incoming.proof",ios::binary);require(f.good());
 int size=edges123.size();require(nextId.size()==size);
 vector<ProofRec> input(size);map<pair<int,Board>,int> parents;vector<GroupRow> all;
 vector<int> child(size,-1),rot(size);vector<int> root;
 for(int i=0;i<size;i++){
  auto&t=edges123[i];int type=f.get(),d=f.get(),o=f.get(),n;
  require(f.read((char*)&n,4)&&n>=0&&n<=10000000);
  input[i]={type,d,o,{}};input[i].bytes.resize(n);require(f.read((char*)input[i].bytes.data(),n));
  if(type){require(d<=t.limit&&d<=t.goal&&d>=t.d);t.limit=d;t.order=o;}
  else require(nextId[i]&&!n);
  Board b=t.pos;b[t.w]=b[t.m]=0;
  auto it=parents.emplace(make_pair(t.id,b),all.size());if(it.second)all.push_back({t.id,b,{}});
  auto&r=all[it.first->second];auto old=r.edge.emplace(t.w,i);if(!old.second){
   auto&a=edges123[old.first->second];require(a.m==t.m);if(t.limit<a.limit)old.first->second=i;
  }
  #ifdef WL_CHECK
  if(t.d==g[ix.at(t.id)].d+2)root.push_back(it.first->second);
#else
  if(t.d==5)root.push_back(it.first->second);
#endif
 }
 require(f.peek()==EOF);
 for(int i=0;i<size;i++)if(edges123[i].order<0){
  auto&t=edges123[i];int l=nextId[i];Board c{};
  for(int j=0;j<225;j++)c[j]=t.pos[transform(l%8,j)];
  child[i]=parents.at({l/8,c});rot[i]=l%8;
  auto&sub=all[child[i]];require(sub.edge.size()==225-t.d);
  for(auto [w,k]:sub.edge)require(edges123[k].limit<=t.limit);
 }
 // Resolve all occurrences of a white decision before making anything reachable.
 // Keep the original coordinate system for each tactical proof.
 vector<Task> orig=edges123;
 vector<int> bestOf(size);map<Key,int> winners;
 for(int i=0;i<size;i++){
  auto&t=orig[i];auto b=t.pos;b[t.m]=0;
  auto it=winners.emplace(canonical(b),i);
  auto&v=it.first->second;auto&u=orig[v];
  if(t.limit<u.limit||(t.limit==u.limit&&child[i]<0&&child[v]>=0))v=i;
 }
 auto oldChild=child,oldRot=rot;int switched=0;
 for(int i=0;i<size;i++){
  auto&t=edges123[i];auto b=t.pos;b[t.m]=0;
  int v=winners.at(canonical(b));bestOf[i]=v;if(i==v)continue;
  auto&u=orig[v];int a=0;
  for(;a<8;a++){bool match=true;for(int j=0;j<225;j++){int z=transform(a,j);if(b[j]!=(z==u.m?0:u.pos[z])){match=false;break;}}if(match)break;}
  require(a<8&&u.limit<=t.limit);int m=inv[a][u.m];require(!b[m]);
  switched+=t.m!=m;t.pos[t.m]=0;t.pos[m]=1;t.m=m;t.limit=u.limit;t.order=u.order;
  child[i]=oldChild[v];
  if(child[i]>=0){
   int h=0;for(;h<8;h++){
    bool same=true;for(int j=0;j<225;j++)if(transform(a,transform(h,j))!=transform(oldRot[v],j)){same=false;break;}
    if(same)break;
   }
   require(h<8);rot[i]=h;
   auto&sub=all[child[i]];require(sub.edge.size()==225-t.d);
   for(int j=0;j<225;j++)require(sub.b[j]==t.pos[transform(h,j)]);
   for(auto [w,k]:sub.edge)require(edges123[k].limit<=t.limit);
  }
 }
 printf("changed_black_decisions=%d\n",switched);
 vector<int> idx(all.size(),-1),queue;
 auto add=[&](int j){if(idx[j]<0){idx[j]=queue.size();queue.push_back(j);}};
 for(int j:root)add(j);
 vector<int> ref(size),represent;
 map<Key,int> index;
 for(int j=0;j<int(queue.size());j++){
  auto&r=all[queue[j]];
  for(auto [w,i]:r.edge){
   auto&t=edges123[i];
   if(child[i]>=0){add(child[i]);continue;}
   auto it=index.emplace(canonical(t.pos),represent.size());
   if(it.second)represent.push_back(bestOf[i]);ref[i]=it.first->second;
   auto&v=represent[ref[i]];if(t.limit<orig[v].limit)v=bestOf[i];
  }
 }
 Bytes123 data{'G','3','3','O','U','T','0','1'};
 append(data,queue.size());append(data,represent.size());int groups=0,pred=0,leaf=0,link=0;
 auto eval=make_unique<model::Eval>();map<Key,pair<int,int>> policy;int conflicts=0;
 for(int j:queue){
  auto&r=all[j];eval->setup(r.b.data());map<int,vector<int>> moves;
  append(data,r.id);int stones=0;for(auto c:r.b)stones+=c!=0;data.push_back(stones);
  for(int z=0;z<225;z++)if(r.b[z]){data.push_back(z);data.push_back(r.b[z]);}
  for(auto [w,i]:r.edge)moves[edges123[i].m].push_back(i);
  data.push_back(moves.size());
  for(auto&[m,list]:moves){
   bool exact=true;for(int i:list)if(eval->pick(r.b.data(),edges123[i].w)!=m){exact=false;break;}
   pred+=exact;groups++;data.push_back(exact?225:m);data.push_back(list.size());
   for(int i:list){
    auto&t=edges123[i];Board white=t.pos;white[m]=0;
    auto it=policy.emplace(canonical(white),make_pair(i,m));
    if(!it.second){
     int k=it.first->second.first;bool same=false;
     for(int a=0;a<8&&!same;a++)if(transform(a,m)==edges123[k].m){
      same=true;for(int z=0;z<225;z++)if(t.pos[z]!=edges123[k].pos[transform(a,z)]){same=false;break;}
     }
     if(!same)conflicts++;
    }
    data.push_back(t.w);data.push_back(t.limit);
    if(child[i]>=0){data.push_back(8+rot[i]);append(data,idx[child[i]]);link++;}
    else{
     auto&rep=orig[represent[ref[i]]];int a=0;
     for(;a<8;a++){bool same=true;for(int z=0;z<225;z++)if(t.pos[z]!=rep.pos[transform(a,z)]){same=false;break;}if(same)break;}
     require(a<8&&rep.limit<=t.limit);data.push_back(a);append(data,ref[i]);leaf++;
    }
   }
  }
 }
 require(!conflicts);
 for(int i:represent){auto&r=input[i];data.push_back(r.type);data.push_back(r.d);data.push_back(r.order);append(data,r.bytes.size());data.insert(data.end(),r.bytes.begin(),r.bytes.end());}
 Bytes123 zipped(data.size()+4096);COMPRESSOR_HANDLE h;require(CreateCompressor(5,nullptr,&h));DWORD block=32<<20;require(SetCompressorInformation(h,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));SIZE_T sz;
 require(Compress(h,data.data(),data.size(),zipped.data(),zipped.size(),&sz));CloseCompressor(h);
 ofstream file(dest+bundle+".g33d",ios::binary);int len=data.size();file.write((char*)&len,4);file.write((char*)zipped.data(),sz);file.close();require(file.good());
 ifstream inp(dest+bundle+".g33d",ios::binary);int length;require(inp.read((char*)&length,4)&&length==len&&inp.read((char*)zipped.data(),sz));
 DECOMPRESSOR_HANDLE dec;require(CreateDecompressor(5,nullptr,&dec));Bytes123 copy(len);SIZE_T got;
 require(Decompress(dec,zipped.data(),sz,copy.data(),len,&got));CloseDecompressor(dec);require(got==size_t(len)&&copy==data);

 size_t at=8;require(take(copy,at)==int(queue.size())&&take(copy,at)==int(represent.size()));
 for(int j:queue){
  auto&r=all[j];require(take(copy,at)==r.id);Board b{};
  for(int n=copy.at(at++);n--;){int z=copy.at(at++);b[z]=copy.at(at++);}require(b==r.b);eval->setup(b.data());
  int gotN=0;
  for(int n=copy.at(at++);n--;){
   int m=copy.at(at++);for(int z=copy.at(at++);z--;){
    int w=copy.at(at++),d=copy.at(at++),a=copy.at(at++),k=take(copy,at);
    int i=r.edge.at(w);auto&t=edges123[i];require(d==t.limit&&(m==225?eval->pick(b.data(),w):m)==t.m);
    if(a>=8)require(child[i]>=0&&queue.at(k)==child[i]&&a-8==rot[i]);
    else{require(k==ref[i]);for(int h=0;h<225;h++)require(t.pos[h]==orig[represent[k]].pos[transform(a,h)]);}
    gotN++;
   }
  }
  require(gotN==int(r.edge.size()));
 }
 for(int i:represent){
  auto&t=orig[i];int type=copy.at(at++),d=copy.at(at++);at++;int n=take(copy,at);
  if(type==1)require(t.terminal&&t.d==d&&!n);
  else{
   require((type==2||type==3)&&n>0&&d==t.limit);
   auto p=copy.data()+at;cert::Reader reader{};reader.end=p+n;reader.three=type==3;
   auto b=t.pos;require(reader.skip(p,d-t.d)==reader.end&&reader.replay(b.data(),p,d-t.d,true)<=d-t.d);
  }at+=n;
 }
 require(at==copy.size());
 printf("rows=%zu leaves=%d distinct=%zu groups=%d inferred=%d explicit=%d links=%d compressed=%zu conflicts=%d roundtrip_ok=1\n",queue.size(),leaf,represent.size(),groups,pred,groups-pred,link,sz+4,conflicts);
}


