// One bit per leaf (in original row and white point order).
// Representative = entry with the smallest cap, then earliest encounter.
#define main archived_checker
#include "../v117/verify.cpp"
#undef main
#include <numeric>
int main(){
 init();load();check(policy.size()==540539);
 for(int c:{1,8})for(int m=0;m<N;m++)seed[c][m]=mix(c*4096+m);
 const unsigned mask=(1u<<27)-1;
 vector<unsigned> ref(mask+1);vector<unsigned short> tag(mask+1);int unique=0,n=0,tighter=0,turned=0;
 for(int i=0;i<int(policy.size());i++){
  auto&p=policy[i];Q h[8]={};
  for(int z=0;z<N;z++)if(p.pos[z])for(int t=0;t<8;t++)h[t]^=seed[p.pos[z]][symmetry[t][z]];
  for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]){
   n++;int m=p.move[w];Q key=~0ULL;
   for(int t=0;t<8;t++)key=min(key,h[t]^seed[8][symmetry[t][w]]^seed[1][symmetry[t][m]]);
   for(unsigned k=mix(key)&mask;;k=(k+1)&mask){
    if(!ref[k]){ref[k]=i*N+w+1;tag[k]=key>>48;unique++;check(unique<125000000);break;}
    if(tag[k]!=(key>>48))continue;
    unsigned old=ref[k]-1;auto&q=policy[old/N];int y=old%N,b=q.move[y];if(q.ply!=p.ply)continue;
    int match=-1;
    for(int t=0;t<8;t++){
     bool equal=true;
     for(int z=0;z<N;z++){
      int a=symmetry[t][z];
      if((a==w?8:a==m?1:p.pos[a])!=(z==y?8:z==b?1:q.pos[z])){equal=false;break;}
     }
     if(equal){match=t;break;}
    }
    if(match<0)continue;
    if(match)turned++;
    if(p.cap[w]<q.cap[y]){ref[k]=i*N+w+1;tighter++;}
    break;
   }
  }
 }
 check(n==114115627&&unique==95391876);
 for(unsigned v:ref)if(v){v--;policy[v/N].bound[v%N]=1;}
 vector<U> bits((n+7)/8);int k=0,marked=0;
 for(auto&p:policy)for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]){
  if(p.bound[w]){marked++;bits[k/8]|=1u<<(k%8);}k++;
 }
 check(marked==unique&&k==n);
 FILE*f=fopen("map/v118/unique.bits","wb");check(f&&fwrite(bits.data(),1,bits.size(),f)==bits.size()&&!fclose(f));
 printf("leaves=%d unique=%d duplicates=%d different_frame=%d tighter_representative=%d bytes=%zu\n",n,unique,n-unique,turned,tighter,bits.size());return 0;
}
