// Build v121 from v117. Every cut is solved at the actual incoming coordinate frame.
// A timed failure leaves the original edge fully intact.
#define main checker_main
#include "../v117/verify.cpp"
#undef main
#include <memory>
#include <chrono>
#include <thread>
#undef NOMINMAX
namespace killsearch {
#define main solver_main
#include "../v117/solve.cpp"
#undef main
}
using Bytes=vector<U>;
struct Cut{int w,child,depth,nodes,us,kind; Bytes path;};
struct Info{vector<Cut>cuts;Bytes old;int counts[3]{},affected=0;bool live=false;};
vector<Info> info;
atomic<int> turn{0}, rejected{0},timeoutCount{0};
void run(int h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<h);
 auto ptr=make_unique<killsearch::Engine>();auto&q=*ptr;
 for(;;){
 int i=turn++;if(i>=int(policy.size()))break;
 auto&p=policy[i];bool prepared=false;
 for(int w=0;w<N;w++)if(p.child[w]){
  if(!prepared){for(int z=0;z<N;z++)if(p.pos[z])q.update(z,p.pos[z]);prepared=true;}
  int m=p.move[w],child=idx[p.child[w]/8],limit=min(12,p.cap[w]-p.ply-2);
  q.update(w,8);q.update(m,1);int peak=0,maxwork=0,v=-1;bool ok=true;
  for(int r=0;r<3;r++){
   auto start=chrono::steady_clock::now();v=q.solve(limit,5000);
   auto dt=chrono::steady_clock::now()-start;
   int us=int(chrono::duration_cast<chrono::microseconds>(dt).count());peak=max(peak,us);maxwork=max(maxwork,q.nodes);
   if(v<2||v>limit||q.nodes>5000||dt>chrono::milliseconds(10)){ok=false;if(dt>chrono::milliseconds(10))timeoutCount++;break;}
  }
  if(ok)info[i].cuts.push_back(Cut{w,child,v,maxwork,peak,q.three?2:1,q.out});
  else rejected++;
  q.update(m,-1);q.update(w,-8);
 }
 if(prepared)for(int z=0;z<N;z++)if(p.pos[z])q.update(z,-p.pos[z]);
 }
}
const U* skip(const U*p,const U*end,int d=0){
 check(p<end&&d<=6);int n=*p++;
 while(n--){check(end-p>=3);p=skip(p+2,end,d+1);}return p;
}
void readProof(){
 for(int h=0;h<20;h++){
 char fn[200];sprintf(fn,"map/v117/final/proof%02d.dat",h);ifstream f(fn,ios::binary);check(f);
 while(f.peek()!=EOF){
 int i,n;check(f.read((char*)&i,4)&&f.read((char*)&n,4)&&i>=0&&i<(int)info.size()&&n>=0&&n<100000000);
 auto&a=info[i];check(a.old.empty());a.old.resize(n+1);check(f.read((char*)a.old.data(),n));
 const U*s=a.old.data(),*e=s+n;auto&p=policy[i];
 for(int w=0;w<N;w++)if(p.cap[w]&&!p.child[w]){check(s<e);int mode=*s++/64;check(mode<3);a.counts[mode]++;if(mode)s=skip(s,e);}
 check(s==e);
 }}
}
void coord(FILE*f,int z){fprintf(f,"%c%d",97+z%15,z/15+1);}
#ifndef FOLD_LIBRARY
int main(){
 init();load();killsearch::init();setbuf(stdout,nullptr);info.resize(policy.size());
 vector<thread> pool;for(int j=0;j<20;j++)pool.emplace_back(run,j);for(auto&t:pool)t.join();
 printf("searched_links rejected=%d timing_rejections=%d\n",int(rejected),int(timeoutCount));
 readProof();
 FILE*log=fopen("map/v121/folds.csv","wb");check(log);
 fprintf(log,"parent,white,black,former_child,old_cap,total,remaining,mode,peak_us,peak_nodes,old_direct_five,old_direct_vcf,old_direct_vct\n");
 info[idx[0]].live=true;int applied[3]={},pruned[4][3]={},maxus=0,work=0,depth=0,changed=0;
 for(int d=1;d<=31;d+=2)for(int i=0;i<(int)policy.size();i++){
  auto&p=policy[i];auto&a=info[i];if(p.ply!=d)continue;
  if(!a.live){for(int w=0;w<N;w++)if(p.child[w])info[idx[p.child[w]/8]].affected|=a.affected;continue;}
  for(auto&c:a.cuts){
   int w=c.w;auto&sub=info[c.child];sub.affected|=c.kind;applied[c.kind]++;
   maxus=max(maxus,c.us);work=max(work,c.nodes);depth=max(depth,c.depth);
   int total=p.ply+2+c.depth;check(total<=p.cap[w]);
   fprintf(log,"%d,",p.id);coord(log,w);fputc(',',log);coord(log,p.move[w]);
   fprintf(log,",%d,%d,%d,%d,%s,%d,%d,%d,%d,%d\n",policy[c.child].id,p.cap[w],total,c.depth,c.kind==1?"VCF":"VCT",c.us,c.nodes,sub.counts[0],sub.counts[1],sub.counts[2]);
   p.child[w]=0;p.cap[w]=total;
  }
  for(int w=0;w<N;w++)if(p.child[w])info[idx[p.child[w]/8]].live=true;
 }
 check(!fclose(log));
 FILE*loss=fopen("map/v121/vcf_to_vct.csv","wb");check(loss);fprintf(loss,"former_parent,removed_VCF_leaves,also_covered_by_VCF,removed_direct_five,removed_VCT\n");
 for(int d=31;d>=1;d-=2)for(int i=0;i<(int)policy.size();i++){
  auto&p=policy[i];auto&a=info[i];if(p.ply!=d)continue;
  if(!a.live){
   check(a.affected);for(int k=0;k<3;k++)pruned[a.affected][k]+=a.counts[k];
   if((a.affected&2)&&a.counts[1])fprintf(loss,"%d,%d,%d,%d,%d\n",p.id,a.counts[1],a.affected&1,a.counts[0],a.counts[2]);
   continue;
  }
  int hi=0;for(int w=0;w<N;w++)if(p.cap[w]){
   if(p.child[w]){int lim=policy[idx[p.child[w]/8]].lim;check(lim<=p.cap[w]);p.cap[w]=lim;}
   hi=max(hi,int(p.cap[w]));
  }check(hi&&hi<=p.lim);changed+=hi<p.lim;p.lim=hi;
 }check(!fclose(loss));for(int k=1;k<=3;k++)printf("removed_by=%d five=%d vcf=%d vct=%d\n",k,pruned[k][0],pruned[k][1],pruned[k][2]);
 FILE*csv=fopen("map/v121/play_00.csv","wb"),*cap=fopen("map/v121/cap121.bin","wb");check(csv&&cap);
 fputs("parent,ply,limit,black,white,default,exceptions,links\n",csv);
 FILE*out[20];for(int j=0;j<20;j++){char fn[200];sprintf(fn,"map/v121/final/proof%02d.dat",j);out[j]=fopen(fn,"wb");check(out[j]);}
 int rows=0;Bytes blob;
 for(int i=0;i<(int)policy.size();i++)if(info[i].live){
  auto&p=policy[i];auto&a=info[i];const U*s=a.old.data(),*end=s+a.old.size()-1;size_t k=0;blob.clear();
  fprintf(csv,"%d,%d,%d,",p.id,p.ply,p.lim);
  for(int color:{1,8}){for(int z=0;z<N;z++)if(p.pos[z]==color)coord(csv,z);fputc(',',csv);}
  coord(csv,p.def);fputc(',',csv);bool sep=false;
  for(int w=0;w<N;w++)if(p.cap[w]){
   if(p.move[w]!=p.def){if(sep)fputc(' ',csv);sep=true;coord(csv,w);fputc(':',csv);coord(csv,p.move[w]);}
   if(p.child[w])continue;
   if(k<a.cuts.size()&&a.cuts[k].w==w){auto&c=a.cuts[k++];blob.push_back(64*c.kind+p.cap[w]);blob.insert(blob.end(),c.path.begin(),c.path.end());}
   else{check(s<end);auto at=s;if(*s++>=64)s=skip(s,end);blob.insert(blob.end(),at,s);}
  }check(k==a.cuts.size()&&s==end);
  fputc(',',csv);sep=false;for(int w=0;w<N;w++)if(p.child[w]){if(sep)fputc(' ',csv);sep=true;coord(csv,w);fprintf(csv,":%d:%d",p.child[w]/8,p.child[w]%8);}
  fputc('\n',csv);check(fwrite(p.cap,1,N,cap)==N);
  int size=blob.size();FILE*f=out[rows%20];check(fwrite(&rows,4,1,f)&&fwrite(&size,4,1,f)&&fwrite(blob.data(),1,size,f)==blob.size());rows++;
 }
 for(auto f:out)check(!fclose(f));check(!fclose(csv)&&!fclose(cap));
 printf("parents=%d applied_vcf=%d applied_vct=%d max_us=%d max_work=%d max_length=%d tightened=%d root=%d\n",rows,applied[1],applied[2],maxus,work,depth,changed,policy[idx[0]].lim);
}



#endif
