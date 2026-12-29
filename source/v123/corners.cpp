// Isolate the four fully closed 25-ply corner lines from all other trials.
#define TEMPLATE_LIB
#include "default.cpp"
#include <compressapi.h>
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
struct Record{int id,w,m;};
unordered_multimap<U,Record> cases;
int checked=0,conflicts=0;
bool overlap(const Position&pos,const Board&b,int w,int m){
 bool okay=true;auto range=cases.equal_range(pos.white(w));
 for(auto i=range.first;i!=range.second;i++){
  auto&r=i->second;auto&c=lines.at(r.id).b;bool same=false,legal=false;
  for(int t=0;t<8;t++){
   bool match=true;
   for(int j=0;j<225;j++){int v=cell[t][j];if((j==w?8:b[j])!=(v==r.w?8:c[v])){match=false;break;}}
   if(match){same=true;if(cell[t][m]==r.m){legal=true;break;}}
  }
  if(same){checked++;if(!legal){okay=false;printf("shared corner_id=%d w=%d m=%d\n",r.id,r.w,r.m);}}
 }return okay;
}
int main(){
 setbuf(stdout,nullptr);tactics::init();cert::init();loadTrial();
 for(int t=0;t<8;t++)for(int w=0;w<225;w++)cell[t][w]=transform(t,w);
 mt19937_64 rng(123);for(auto&a:salt)for(auto&x:a)x=rng();
 auto root=book.page(0);
 for(int w:{0,14,210,224})collect(ix.at(root.link[w]/8));
 vector<Byte> payload;
 auto add=[&](int n){for(int j=0;j<4;j++)payload.push_back(n>>(j*8));};
 map<int,int> idx;int serial=2999999;
 for(auto&[id,r]:lines){while(book.entries.at(serial))serial--;idx[id]=serial--;}
 auto qptr=make_unique<tactics::Engine>();auto&q=*qptr;
 int n=0,alt=0,miss=0,links=0,maxnode=0,maxus=0;
 add(lines.size()+1);
 auto emit=[&](int id,auto&r){
  add(id);int mo[225]{},ca[34]{};
  for(int w=0;w<225;w++)if(r.cap[w]){mo[r.move[w]]++;ca[r.cap[w]]++;}
  int m=max_element(mo,mo+225)-mo,v=max_element(ca,ca+34)-ca;
  payload.push_back(m);payload.push_back(v);
  for(int j=0;j<3;j++){
   int start=payload.size();payload.push_back(0);
   for(int w=0;w<225;w++){
    int x=j==0?r.move[w]:j==1?r.cap[w]:r.link[w];
    if((j==0&&(!r.cap[w]||x==m))||(j==1&&x==v)||(j==2&&!x))continue;
    payload[start]++;payload.push_back(w);if(j==2)add(x);else payload.push_back(x);
   }
  }
 };
 auto original=root;
 for(int w:{0,14,210,224}){
  int l=root.link[w];root.link[w]=idx.at(l/8)*8+l%8;root.cap[w]=25;
  auto&row=lines.at(l/8);for(int z=0;z<225;z++){
   int v=transform(l%8,z);require(row.b[z]==(v==112||v==root.move[w]?1:v==w?8:0));
  }
 }
 emit(0,root);
 for(auto&[id,r]:lines){
  Position pos(r.b);Row data=r;fill(q,r.b,1);require(!q.set[5].n&&!q.set[40].n);
  for(int w=0;w<225;w++){
   require(bool(r.b[w])!=bool(r.cap[w]));if(!r.cap[w])continue;
   int m=r.move[w],d=r.ply+2,l=r.link[w];require(m!=w&&!r.b[m]&&r.cap[w]>=d&&r.cap[w]<=25);
   if(!overlap(pos,r.b,w,m))conflicts++;cases.emplace(pos.white(w),Record{id,w,m});
   q.update(w,8);require(!q.set[40].n);q.update(m,1);
   if(l){
    links++;require(!q.set[5].n);auto&c=lines.at(l/8);
    for(int i=0;i<225;i++)require(c.b[i]==q.board[transform(l%8,i)]&&c.cap[i]<=r.cap[w]);
    data.link[w]=idx.at(l/8)*8+l%8;
   }else{
    n++;Hit h=testWin(q,d,r.cap[w],0,true);
    if(!h.total)miss++;else{alt+=h.order!=0;maxnode=max(maxnode,h.nodes);maxus=max(maxus,h.us);}
   }
   q.update(m,-1);q.update(w,-8);
  }
  fill(q,r.b,-1);emit(idx.at(id),data);
 }
 printf("rows=%zu links=%d leaves=%d alternate_order=%d missing=%d nodes=%d us=%d internal_conflicts=%d\n",lines.size(),links,n,alt,miss,maxnode,maxus,conflicts);
 vector<bool> keep(g.size());keep[0]=true;
 for(int i=0;i<int(g.size());i++)if(keep[i]){
  auto&u=g[i];auto p=book.page(u.id);Position pos(u.pos);bool edited=false;
  for(int w=0;w<225;w++)if(p.cap[w]){
   if(i==0&&root.link[w]!=original.link[w])continue;
   if(!overlap(pos,u.pos,w,p.move[w])){
    int m=delta[i][w]-1;
    printf("overlap id=%d w=%d old=%d child=%d delta=%d cap=%d -> %d\n",u.id,w,p.move[w],p.link[w],m,p.cap[w],values[i][w]);
    if(m<0||!overlap(pos,u.pos,w,m)){conflicts++;continue;}
    auto b=u.pos;b[w]=8;b[m]=1;fill(q,b,1);
    auto hit=testWin(q,u.d+2,values[i][w],0,true);require(hit.total&&hit.total<=p.cap[w]);
    fill(q,b,-1);p.move[w]=m;p.cap[w]=values[i][w];p.link[w]=0;edited=true;
   }
   if(p.link[w])keep[ix.at(p.link[w]/8)]=true;
  }
  if(edited){int count;memcpy(&count,payload.data(),4);count++;memcpy(payload.data(),&count,4);emit(u.id,p);}
 }
 printf("real_intersections=%d conflicts=%d\n",checked,conflicts);
 require(!miss&&!conflicts);
 vector<Byte> zipped(payload.size()+4096);COMPRESSOR_HANDLE h;require(CreateCompressor(5,nullptr,&h));SIZE_T size;
 require(Compress(h,payload.data(),payload.size(),zipped.data(),zipped.size(),&size));CloseCompressor(h);
 unsigned sum=2166136261u;for(int i=0;i<size;i++)sum=(sum^zipped[i])*16777619u;
 ofstream out(dest+"corners.g33c",ios::binary);out.write((char*)zipped.data(),size);out.close();require(out.good());
 printf("raw=%zu compressed=%zu check=%u\n",payload.size(),size,sum);
}

