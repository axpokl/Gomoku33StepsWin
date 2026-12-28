#define main bulk_run
#include "solve.cpp"
#undef main
#include <map>
int main(int argc,char**argv){
 bool tune=argc==2&&!strcmp(argv[1],"tune");
 init();load();SetThreadAffinityMask(GetCurrentThread(),1);
 map<int,int> index;for(int i=0;i<(int)jobs.size();i++)index[jobs[i].id]=i;
 auto engine=make_unique<Engine>();auto&q=*engine;
 FILE*cfg=fopen("map/v116/order.csv",tune?"w":"r");OK(cfg);
 if(!tune){int i,w,t;while(fscanf(cfg,"%d,%d,%d",&i,&w,&t)==3)jobs.at(i).order[w]=t;}
 int peak=0,count=0,fail=0,high=0;
 for(int k=0;k<(tune?1:20);k++){
 char fn[128];sprintf(fn,"map/v116/final/limit%02d.tmp",k);FILE*f=fopen(tune?"map/v116/before.csv":fn,"r");OK(f);if(tune)OK(fgets(fn,sizeof fn,f));
 int id,v,cap,us,n;char a[8],b[8];
 while(fscanf(f,"%d,%7[^,],%7[^,],%d,%d,%d,%d",&id,a,b,&v,&cap,&us,&n)==7){
 if(tune&&n<=5000)continue;
 int i=index.at(id);auto&p=jobs[i];char*u=a;int w=coord(u),m=p.move[w];u=b;OK(m==coord(u)&&p.cap[w]-p.ply-2==cap);
 for(auto [z,c]:p.stone)q.update(z,c);
 q.update(w,8);q.update(m,1);int best=5001,ord=-1;
 for(int j=tune?1:p.order[w];j<=(tune?255:p.order[w]);j++){
 q.order=j;auto tic=Clock::now();int r=q.solve(cap,5000);
 int dt=chrono::duration_cast<chrono::microseconds>(Clock::now()-tic).count();
 if(r>=0&&q.nodes<best){best=q.nodes;ord=j;}
 if(!tune){peak=max(peak,dt);high+=dt>10000;printf("%d,%s,%s,%d,%d,%d,%d\n",id,a,b,r,cap,dt,q.nodes);}
 if(tune&&best<1800)break;
 }
 if(ord<0){fail++;printf("miss %d %s %s\n",id,a,b);}else if(tune)fprintf(cfg,"%d,%d,%d\n",i,w,ord);
 q.update(m,-1);q.update(w,-8);for(auto [z,c]:p.stone)q.update(z,-c);count++;
 }OK(feof(f));fclose(f);
 }fclose(cfg);printf("total=%d misses=%d peak_us=%d over10=%d\n",count,fail,peak,high);return fail?1:0;
}
