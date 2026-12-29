#define _WIN32_WINNT 0x0A00
#define KEEP_ENTRIES
#include "tactics.hpp"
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
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 ifstream f(dest+"incoming.proof",ios::binary);require(f.good());
 vector<ProofRec> proofs(worklist.size());vector<int> ref(edges123.size());vector<GroupRow> rows;
 map<pair<int,Board>,int> parents;
 for(int i=0;i<int(edges123.size());i++){
  auto&t=edges123[i];int type=f.get(),d=f.get(),order=f.get(),n;
  require(f.read((char*)&n,4)&&n>=0&&n<=10000000);
  Board b=t.pos;b[t.w]=b[t.m]=0;
  auto it=parents.emplace(make_pair(t.id,b),rows.size());if(it.second)rows.push_back({t.id,b,{}});
  require(rows[it.first->second].edge.emplace(t.w,i).second);
  int k=known.at(canonical(t.pos));ref[i]=k;
  if(t.order<0){require(!type&&!n);continue;}
  require(type>0&&d<=min(t.goal,t.limit));
  auto&r=proofs[k];
  if(!r.type||d<r.d){
   r={type,d,order,{}};r.bytes.resize(n);require(f.read((char*)r.bytes.data(),n));
   worklist[k].pos=t.pos;
  }else f.seekg(n,ios::cur);
 }
 require(f.peek()==EOF);
 Bytes123 data{'G','3','3','D','I','F','0','1'};
 append(data,rows.size());append(data,proofs.size());
 int groups=0,predicted=0,aliases=0,leaves=0,links=0;
 auto ev=make_unique<model::Eval>();
 for(auto&row:rows){
  append(data,row.id);
  auto&u=g[ix.at(row.id)];int changes=0;
  for(int j=0;j<225;j++)changes+=u.pos[j]!=row.b[j];
  data.push_back(changes);
  for(int j=0;j<225;j++)if(u.pos[j]!=row.b[j]){require(!u.pos[j]);data.push_back(j);data.push_back(row.b[j]);}
  map<int,vector<int>> grouped;
  for(auto [w,i]:row.edge)grouped[edges123[i].m].push_back(i);
  ev->setup(row.b.data());data.push_back(grouped.size());
  for(auto&[m,list]:grouped){
   bool exact=true;groups++;
   for(int i:list)if(ev->pick(row.b.data(),edges123[i].w)!=m){exact=false;break;}
   predicted+=exact;data.push_back(exact?225:m);data.push_back(list.size());
   for(int i:list){
    auto&t=edges123[i];auto&rep=worklist[ref[i]];
    int frame=0;
    for(;frame<8;frame++){bool match=true;for(int j=0;j<225;j++)if(rep.pos[transform(frame,j)]!=t.pos[j]){match=false;break;}if(match)break;}
    require(frame<8);aliases+=frame!=0;
    data.push_back(t.w);data.push_back(t.limit);data.push_back(frame);append(data,ref[i]);
    if(t.order<0)links++;else leaves++;
   }
  }
 }
 size_t policySize=data.size();int uniqueLeaves=0;
 for(auto&r:proofs){
  data.push_back(r.type);data.push_back(r.d);data.push_back(r.order);
  append(data,r.bytes.size());data.insert(data.end(),r.bytes.begin(),r.bytes.end());uniqueLeaves+=r.type>0;
 }
 Bytes123 zipped(data.size()+4096);COMPRESSOR_HANDLE h;require(CreateCompressor(5,nullptr,&h));DWORD block=32<<20;require(SetCompressorInformation(h,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&block,4));SIZE_T sz;
 require(Compress(h,data.data(),data.size(),zipped.data(),zipped.size(),&sz));CloseCompressor(h);
 ofstream file(dest+"trial.g33d",ios::binary);int len=data.size();file.write((char*)&len,4);file.write((char*)zipped.data(),sz);file.close();require(file.good());
 ifstream inp(dest+"trial.g33d",ios::binary);int length;require(inp.read((char*)&length,4)&&length==len&&inp.read((char*)zipped.data(),sz));
 DECOMPRESSOR_HANDLE dec;require(CreateDecompressor(5,nullptr,&dec));Bytes123 copy(len);SIZE_T got;
 require(Decompress(dec,zipped.data(),sz,copy.data(),len,&got));CloseDecompressor(dec);require(got==size_t(len)&&copy==data);
 size_t at=8;require(take(copy,at)==int(rows.size())&&take(copy,at)==int(proofs.size()));
 for(auto&row:rows){
  int id=take(copy,at);auto b=g[ix.at(id)].pos;
  for(int n=copy.at(at++);n--;){int j=copy.at(at++);b[j]=copy.at(at++);}
  require(b==row.b&&id==row.id);ev->setup(b.data());int seen=0;
  for(int n=copy.at(at++);n--;){
   int m=copy.at(at++);for(int size=copy.at(at++);size--;){
    int w=copy.at(at++),d=copy.at(at++),rot=copy.at(at++),refId=take(copy,at);
    auto&t=edges123.at(row.edge.at(w));int black=m==225?ev->pick(b.data(),w):m;
    require(t.m==black&&t.limit==d);seen++;
    auto&r=proofs.at(refId);
    for(int j=0;j<225;j++)require(t.pos[j]==worklist[refId].pos[transform(rot,j)]);
    if(t.order<0)require(!r.type&&parents.count({id,t.pos}));
    else require(r.type&&r.d<=min(t.limit,t.goal));
   }
  }
  require(seen==int(row.edge.size()));
 }
 require(at==policySize);
 for(int k=0;k<int(proofs.size());k++){
  int type=copy.at(at++),d=copy.at(at++);at++;int n=take(copy,at);auto&task=worklist[k];
  if(type==1)require(!n&&task.terminal&&d==task.d);
  if(type>=2){
   require(d<=min(task.limit,task.goal)&&d-task.d<=12&&n>0);
   auto p=copy.data()+at;cert::Reader reader{};reader.end=p+n;reader.three=type==3;
   auto b=task.pos;require(reader.skip(p,d-task.d)==reader.end&&reader.replay(b.data(),p,d-task.d,true)<=d-task.d);
  }at+=n;
 }
 require(at==copy.size());
 printf("rows=%zu leaves=%d distinct=%d rotated=%d groups=%d inferred=%d explicit=%d retained_parents=%d raw_policy=%zu total_with_proofs=%zu compressed=%zu roundtrip_ok=1\n",rows.size(),leaves,uniqueLeaves,aliases,groups,predicted,groups-predicted,links,policySize,data.size(),sz+4);
}
