#include "positions.hpp"
#include "transfer.hpp"
// Validate by constructing the actual board, removing only branches in
// which White tries to play an already occupied cell, and using v121's
// independent geometric replay. No bitset tests are used by the reader.
const Byte* prune127(const Byte*src,cert::Reader&r,int left,int extra,Trace& out){
 int n=*src++;size_t first=out.size();out.push_back(0);
 for(int i=0;i<n;i++){
  int w=*src++,m=*src++;
  if(w==extra){src=r.skip(src,left-2);continue;}
  out[first]++;out.push_back(w);out.push_back(m);
  src=prune127(src,r,left-2,extra,out);
 }
 return src;
}
int main(){
 loadPositions();auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
 long long types[2][4]{},sample=0,parents=0;
 for(int i=0;i<all.size();i++){
  auto&u=all[i];if(i>35&&i%239)continue;
  parents++;cert::row=u.id;
  auto p=book.page(u.id);Set127 moves,legal;
  for(int w=0;w<225;w++)if(p.cap[w]){legal.set(w);moves.set(p.move[w]);}
  fill(q,u.b,1);
  for(int mode=0;mode<2;mode++){
   for(int a=0;a<225;a++){
    if(mode?(!legal[a]||p.link[a]||(a+17*i)%61):!moves[a])continue;
    int m=mode?p.move[a]:a;
    if(mode)q.update(a,8);
    auto got=solve127(q,m,u.ply+2,mode?p.cap[a]:u.upper,legal);
    if(got.total){
     if(mode)got.valid&=~Transfer::gaps(q,32);
     sample++;int left=got.total-u.ply-2;
     for(int x=0;x<225;x++)if(got.valid[x]&&got.total<=p.cap[x]&&(!mode||x!=a)){
      cert::defense=x;
      State st;for(int j=0;j<225;j++)st.board[j]=q.board[j];
      require(!st.board[x]&&!st.board[m]&&m!=x&&!st.won(x,8));
      st.board[x]=8;
      if(!left)require(got.kind==1&&st.won(m,1));
      else{
       Byte b[225];memcpy(b,q.board,225);b[x]=8;b[m]=1;
       cert::Reader r{};r.end=q.out.data()+q.out.size();r.three=got.kind==3;
       Trace reduced;
       require(prune127(q.out.data(),r,left,x,reduced)==r.end);
       r.end=reduced.data()+reduced.size();
       require(r.skip(reduced.data(),left)==r.end&&r.replay(b,reduced.data(),left,true)<=left);
      }
      types[mode][got.kind]++;
     }
    }
    if(mode)q.update(a,-8);
   }
  }
  fill(q,u.b,-1);
 }
 long long total=0;
 for(int k=0;k<2;k++){
  for(auto n:types[k])total+=n;
  printf("virtual=%d win=%lld vcf=%lld vct=%lld\n",k,types[k][1],types[k][2],types[k][3]);
 }
 printf("sample_pages=%lld templates=%lld real_replays=%lld failures=0\n",parents,sample,total);
}
