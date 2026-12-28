#define main solve_all
#include "solve.cpp"
#undef main
#include <numeric>
#include <string>
using L=long long;
struct Edge{int w,id;bool alt=false;};
struct Row{vector<Edge> links;int def,r=-1,work,us,mode;L top[3]{},saved=0,pred=0;};
vector<Row> rec;vector<int> idmap(3000000,-1);
void edges(){
 FILE*f=fopen("map/v117/play_00.csv","r");OK(f);char line[32768];OK(fgets(line,sizeof line,f));int i=0;
 while(fgets(line,sizeof line,f)){
 char*u=line;for(int j=0;j<5;j++)u=strchr(u,',')+1;auto&a=rec.at(i);a.def=coord(u);u=strchr(u+1,',')+1;
 while(*u&&*u!='\n'&&*u!='\r'){int w=coord(u);OK(*u++==':');int id=strtol(u,&u,10);OK(*u++==':');u++;if(*u==' ')u++;a.links.push_back({w,id});}
 idmap.at(jobs[i].id)=i;i++;
 }OK(i==(int)jobs.size());fclose(f);
}
// One-ply deterministic threat score, first cell resolves equal scores.
int rankmoves(Engine&q,int best[4]){
 int s[N]={};
 for(int k:{4,32,3,24,2,16})for(int i=0;i<q.set[k].n;i++){
  B*g=q.gaps(q.set[k].ids[i]);int v=k==4?1000000:k==32?20000:k==3?500:k==24?110:k==2?8:3;
  for(int j=0;j<5-(k<8?k:k/8);j++)s[g[j]]+=v;
 }
 int n=0;for(int m=0;m<N;m++)if(s[m]){
 int i=n;while(i&&s[best[i-1]]<s[m]){if(i<4)best[i]=best[i-1];i--;}
 if(i<4){best[i]=m;n=min(n+1,4);}
 }return n;
}
DWORD WINAPI estimate(LPVOID h){
 SetThreadAffinityMask(GetCurrentThread(),1ULL<<intptr_t(h));
 auto engine=make_unique<Engine>();auto&q=*engine;
 for(;;){
 int i=current++;if(i>=(int)jobs.size())break;auto&p=jobs[i];auto&a=rec[i];
 for(auto [m,c]:p.stone)q.update(m,c);
 int lim=*max_element(p.cap,p.cap+N);
 auto start=Clock::now();int v=q.solve(min(12,lim-p.ply),5000);
 a.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
 a.work=q.nodes;a.mode=int(q.three);if(v>=0&&a.us<=10000)a.r=v;
 int freq[N]={};
 for(int w=0;w<N;w++)if(p.cap[w]){
 int m=p.move[w];freq[m]++;if(m==a.def)continue;
 q.update(w,8);int top[4];if(rankmoves(q,top)&&top[0]==m)a.pred++;
 q.update(w,-8);
 }
 sort(freq,freq+N,greater<int>());
 for(int j=0;j<3;j++)a.top[j]=freq[j];
 // Two-byte pairs vs. groups (move,count,white list or bitmap) with a group count.
 int saving=0;for(int j=1;j<=2;j++)saving+=max(0,2*freq[j]-min(31,2+freq[j]));
 a.saved=max(0,saving-1);
 for(auto&edge:a.links){
 int w=edge.w;int b[4];q.update(w,8);int n=rankmoves(q,b);
 for(int j=0,tries=0;j<n&&tries<3;j++){
 int m=b[j];if(m==p.move[w])continue;tries++;q.update(m,1);
 auto ts=Clock::now();
 int d=q.set[5].n?0:q.solve(min(12,p.cap[w]-p.ply-2),256);
 if(d>=0&&Clock::now()-ts<=chrono::milliseconds(10))edge.alt=true;
 q.update(m,-1);if(edge.alt)break;
 }q.update(w,-8);
 }
 for(auto [m,c]:p.stone)q.update(m,-c);
 }return 0;
}
void graph(int method){
 vector<int> live(rec.size());live[idmap[0]]=1;L parents=0,leaves=0,cuts=0;
 for(int ply=1;ply<=31;ply+=2)for(int i=0;i<(int)jobs.size();i++)if(live[i]&&jobs[i].ply==ply){
 auto&r=rec[i];parents++;leaves+=N-ply-r.links.size();
 for(auto&e:r.links){
 int k=idmap.at(e.id);OK(k>=0);if(((method&1)&&rec[k].r>=0)||((method&2)&&e.alt)){cuts++;leaves++;}
 else live[k]=1;
 }
 }printf("model=%d parents=%lld leaves=%lld cuts=%lld\n",method,parents,leaves,cuts);
}
int main(){
 init();load();rec.resize(jobs.size());edges();
 HANDLE pool[W];for(int i=0;i<W;i++){pool[i]=CreateThread(nullptr,0,estimate,(void*)intptr_t(i),0,nullptr);OK(pool[i]);}
 OK(WaitForMultipleObjects(W,pool,TRUE,INFINITE)==WAIT_OBJECT_0);
 L n=0,top[3]={},groups=0,hits=0,alt=0,links=0,cand=0,vcf=0;
 FILE*f=fopen("map/v117/fold.csv","w");OK(f);fprintf(f,"parent,remaining,work,us,type\n");
 for(int i=0;i<(int)jobs.size();i++){auto&r=rec[i];n+=N-jobs[i].ply;
 for(int j=0;j<3;j++){top[j]+=r.top[j];}groups+=r.saved;hits+=r.pred;
 if(r.r>=0){cand++;vcf+=!r.mode;fprintf(f,"%d,%d,%d,%d,%s\n",jobs[i].id,r.r,r.work,r.us,r.mode?"VCT":"VCF");}
 for(auto&e:r.links){links++;alt+=e.alt;}
 }fclose(f);printf("white=%lld first=%lld second=%lld third=%lld group_saved_bytes=%lld predicted=%lld fold=%lld vcf=%lld alternate=%lld links=%lld\n",n,top[0],top[1],top[2],groups,hits,cand,vcf,alt,links);
 for(int j=0;j<4;j++)graph(j);
}
