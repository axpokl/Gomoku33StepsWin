// A fresh round under immutable v87 edge ceilings. Unknown values never count as proof.
#define AUDIT_LIBRARY
#include "../audit/trace.cpp"
#include <charconv>
#include <thread>
#undef NOMINMAX
namespace proof {
#define main audit_main
#include "../v121/verify.cpp"
#undef main
}
#undef check
struct Results{Board total{},kind{},order{};int done=0,failed=0,hi=0;};
vector<Old> base;
vector<Results> result;
atomic<int> currentRow{0},timeouts{0};atomic<long long> work{0};
struct Metrics{int us=0,nodes=0;};Metrics metrics[20];
void workRow(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<tactics::Engine>();auto&q=*ptr;long long used=0;
 for(;;){
  int i=currentRow++;if(i>=int(base.size()))break;
  auto&a=base[i];auto&r=result[i];
  for(int j=0;j<225;j++)if(a.pos[j])q.update(j,a.pos[j]);
  for(int w=0;w<225;w++)if(a.cap[w]&&!a.link[w]){
   int m=a.move[w],ply=a.ply+2,lim=min(12,a.cap[w]-ply);
   q.update(w,8);q.update(m,1);
   if(q.set[5].n){r.total[w]=ply;r.kind[w]=1;}
   else if(lim>=2&&!q.set[32].n&&!q.set[40].n){
    // Hold the incoming black move and board fixed. Only change candidate ordering.
    for(int o:{0,1,2,3,4,5,6,7,64,128,192}){
     q.order=o;auto start=Clock::now();int d=q.solve(lim,5000);
     auto dt=Clock::now()-start;used+=q.nodes;
     if(d<0){if(!q.cut&&o==0)break;continue;}
     if(dt>chrono::milliseconds(10)){timeouts++;continue;}
     proof::Reader reader{};reader.end=q.out.data()+q.out.size();reader.three=q.three;
     auto b=q.out.data();Byte board[225];memcpy(board,q.board,225);
     require(d<=lim&&d>=2&&reader.skip(b,d)==reader.end&&reader.replay(board,b,d,true)<=d);
     r.total[w]=ply+d;r.kind[w]=q.three?3:2;r.order[w]=o;
     metrics[h].nodes=max(metrics[h].nodes,q.nodes);metrics[h].us=max(metrics[h].us,int(chrono::duration_cast<chrono::microseconds>(dt).count()));
     break;
    }
   }
   q.update(m,-1);q.update(w,-8);
  }
  for(int j=0;j<225;j++)if(a.pos[j])q.update(j,-a.pos[j]);
 }
 work+=used;
}
#ifndef RESTORE_LIBRARY
int main(){
 tactics::init();proof::init();base=read("v90_variant_wl_v88_reselected_v90_base.csv");result.resize(base.size());
 vector<thread> ts;for(int i=0;i<20;i++)ts.emplace_back(workRow,i);for(auto&t:ts)t.join();
 int total=0,ok=0,parents=0,edges=0,pass=0,five=0,vcf=0,vct=0;
 string dest="map/v135/";
 ofstream gaps(dest+"missing.csv"),parentsOut(dest+"status.csv"),patch(dest+"verified.dat",ios::binary),targets(dest+"openings.csv");
 require(gaps.good()&&parentsOut.good()&&patch.good()&&targets.good());
 gaps<<"parent,ply,white,black,deadline,budget,black_stones,white_stones\n";
 parentsOut<<"id,ply,target,white_defenses,verified,missing,proved_total\n";
 targets<<"id,white,black,deadline,proved,child,kind\n";
 for(int d=31;d>=1;d-=2)for(int i=0;i<int(base.size());i++){
  auto&a=base[i];if(a.ply!=d)continue;auto&r=result[i];
  string black,white;for(int j=0;j<225;j++)if(a.pos[j])(a.pos[j]==1?black:white)+=pt(j);
  for(int w=0;w<225;w++)if(a.cap[w]){
   int l=a.link[w],m=a.move[w];edges++;
   if(l){
    auto&c=base.at(l/8);require(c.ply==d+2&&c.lim<=a.cap[w]);
    for(int j=0;j<225;j++)require(c.pos[transform(l%8,j)]==(j==w?8:j==m?1:a.pos[j]));
    auto&sub=result[l/8];if(!sub.failed){r.total[w]=sub.hi;r.kind[w]=4;}
   }else{
    total++;ok+=!!r.total[w];five+=r.kind[w]==1;vcf+=r.kind[w]==2;vct+=r.kind[w]==3;
    if(!r.total[w])gaps<<i<<","<<d+2<<","<<pt(w)<<","<<pt(m)<<","<<int(a.cap[w])<<","<<int(a.cap[w])-d-2<<","<<black+pt(m)<<","<<white+pt(w)<<"\n";
   }
   if(r.total[w]){
    require(r.total[w]>=d+2&&r.total[w]<=a.cap[w]&&a.cap[w]<=a.lim);
    r.hi=max(r.hi,int(r.total[w]));r.done++;pass++;
   }else r.failed++;
   if(!i||i==1977||i==1080)targets<<i<<","<<pt(w)<<","<<pt(m)<<","<<int(a.cap[w])<<","<<int(r.total[w])<<","<<l/8<<","<<int(r.kind[w])<<"\n";
  }
  require(r.failed+r.done==225-d);parents+=!r.failed;
  parentsOut<<i<<","<<d<<","<<a.lim<<","<<225-d<<","<<r.done<<","<<r.failed<<","<<(r.failed?0:r.hi)<<"\n";
 }
 for(auto&r:result)for(auto*b:{&r.total,&r.kind,&r.order})patch.write((char*)b->data(),225);
 patch.close();require(patch.good());int peak=0,nodes=0;for(auto&m:metrics){peak=max(peak,m.us);nodes=max(nodes,m.nodes);}
 printf("parents=%zu complete=%d edges=%d passed=%d leaves=%d verified=%d missing=%d five=%d vcf=%d vct=%d max_us=%d max_nodes=%d timeouts=%d work=%lld root_ok=%d\n",base.size(),parents,edges,pass,total,ok,total-ok,five,vcf,vct,peak,nodes,int(timeouts),work.load(),!result[0].failed);
 for(int i:{1977,1080})printf("id=%d cap=%d done=%d pending=%d\n",i,base[i].lim,result[i].done,result[i].failed);
}
#endif

