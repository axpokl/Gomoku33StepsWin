// Recompute each leaf through the actual game book and check every link and orientation.
#include "engine.hpp"
#include <thread>
#include <atomic>
atomic<int> job{0},errors{0};
int main(){
 tactics::init();book.open();FILE*f=fopen("short.bin","rb"),*csv=fopen("map/v121/play_00.csv","r");
 require(f&&csv);char line[32768];require(fgets(line,sizeof line,csv));struct R{int id,ply;Byte pos[225]{},cap[225]{};};vector<R>rec;rec.reserve(520000);vector<int>index(3000000,-1);
 while(fgets(line,sizeof line,csv)){
  auto& r=rec.emplace_back();r.id=atoi(line);r.ply=atoi(strchr(line,',')+1);index[r.id]=rec.size()-1;char*u=line;
  for(int i=0;i<3;i++)u=strchr(u,',')+1;
  for(int c:{1,8}){while(*u!=',')r.pos[tactics::coord(u)]=c;++u;}
  require(fread(r.cap,1,225,f)==225);
 }
 int n=rec.size();require(n==515530);vector<int>hi(n);
 for(int i=0;i<n;i++)hi[i]=*max_element(rec[i].cap,rec[i].cap+225);
 long long nodes[20]{},leaves[20]{},links[20]{};
 vector<thread> pool;for(int k=0;k<20;k++)pool.emplace_back([&,k](){
  SetThreadAffinityMask(GetCurrentThread(),1ULL<<k);
  auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;
  for(;;){
   int i=job++;if(i>=n)break;auto&r=rec[i];auto p=book.page(r.id);
   require(!memcmp(r.cap,p.cap,225));
   for(int z=0;z<225;z++)if(r.pos[z])q.update(z,r.pos[z]);
   for(int w=0;w<225;w++)if(p.cap[w]){
    int m=p.move[w],code=p.link[w];require(!r.pos[w]&&!r.pos[m]&&w!=m);
    if(code){int j=index[code/8];require(j>=0&&hi[j]==p.cap[w]);
     for(int z=0;z<225;z++){int a=transform(code%8,z);require(rec[j].pos[z]==(a==w?8:a==m?1:r.pos[a]));}
     links[k]++;continue;}
    leaves[k]++;q.update(w,8);q.update(m,1);
    int l=p.cap[w]-r.ply-2;
    if(q.set[5].n)require(!l);
    else{
     int len=q.solve(l,5000);nodes[k]+=q.nodes;
     if(len<0||len>l){if(errors++<20)printf("bad id=%d w=%d l=%d\n",r.id,w,l);}
    }
    q.update(m,-1);q.update(w,-8);
   }
   for(int z=0;z<225;z++)if(r.pos[z])q.update(z,-r.pos[z]);
  }
 });
 for(auto&t:pool)t.join();
 printf("parents=%d links=%lld leaves=%lld search_nodes=%lld errors=%d\n",n,accumulate(links,links+20,0LL),accumulate(leaves,leaves+20,0LL),accumulate(nodes,nodes+20,0LL),int(errors));return errors?1:0;
}
