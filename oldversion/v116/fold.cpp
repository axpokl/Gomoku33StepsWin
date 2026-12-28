#define main unused_full_run
#include "solve.cpp"
#undef main
struct Result{int step,work,mode,us;};vector<Result> vals;
DWORD WINAPI experiment(LPVOID arg){
 auto ctx=make_unique<Engine>();auto&q=*ctx;SetThreadAffinityMask(GetCurrentThread(),1ULL<<intptr_t(arg));
 for(;;){int i=current++;if(i>=(int)jobs.size())break;auto&p=jobs[i];
 int lim=0;for(int j=0;j<N;j++)lim=max(lim,int(p.cap[j]));
 for(auto [m,c]:p.stone)q.update(m,c);
 auto s=Clock::now();int v=q.solve(min(12,lim-p.ply),5000);
 vals[i]={v,q.nodes,int(q.three),int(chrono::duration_cast<chrono::microseconds>(Clock::now()-s).count())};
 for(auto [m,c]:p.stone)q.update(m,-c);
 }return 0;
}
int main(){
 init();load();vals.resize(jobs.size());HANDLE pool[W];for(int i=0;i<W;i++)pool[i]=CreateThread(nullptr,0,experiment,(void*)intptr_t(i),0,nullptr);
 OK(WaitForMultipleObjects(W,pool,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE*f=fopen("map/v116/parent_candidates.csv","w");OK(f);fprintf(f,"parent,ply,remaining,mode,work,us,children\n");
 long long covered[3]={},uniform=0,single=0,n=0,vcf=0,cand=0,leaves=0,terminal=0;
 for(int i=0;i<(int)jobs.size();i++){auto&p=jobs[i];int freq[N]={},edges=0;
 for(int j=0;j<N;j++)if(p.cap[j]){freq[p.move[j]]++;edges+=p.link[j]==0;terminal+=!p.link[j]&&p.cap[j]==p.ply+2;n++;}
 partial_sort(freq,freq+3,freq+N,greater<int>());for(int j=0;j<3;j++)covered[j]+=freq[j];
 uniform+=freq[1]==0;single+=freq[1]==1&&freq[2]==0;
 auto r=vals[i];if(r.step>=0&&r.us<=10000){cand++;vcf+=!r.mode;leaves+=edges;fprintf(f,"%d,%d,%d,%s,%d,%d,%d\n",p.id,p.ply,r.step,r.mode?"VCT":"VCF",r.work,r.us,edges);}
 }fclose(f);
 printf("total=%lld top1=%lld top2=%lld top3=%lld uniform=%lld one_exception=%lld terminal=%lld candidates=%lld vcf=%lld leaf_below=%lld\n",n,covered[0],covered[0]+covered[1],covered[0]+covered[1]+covered[2],uniform,single,terminal,cand,vcf,leaves);
}
