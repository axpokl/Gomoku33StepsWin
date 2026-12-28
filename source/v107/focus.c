#include "focus.h"
typedef struct{int m,miss,cnt;} Plan107;
typedef struct{Search *q;FILE *pf,*log;Engine *e;int id,queries,budget,focus,attempts;} Solver;
static volatile LONG candidates7,plans7,heavy7;
static int screen7(Solver *s,Board b,int ply,int old,int max,int width,Plan107 *p){
 Option opts[N];int n=choices(&b,opts,N),np=0;
 if(s->focus&&n>1&&ply>=11){
  U used[N]={0};for(int i=0;i<n;i++)used[opts[i].m]=1;
  for(int i=0;i<N;i++)if(!used[i]&&free_at(&b,i))opts[n++]=(Option){i,0};
 }
 if(n==1&&opts[0].score>=900000&&opts[0].m==old)return 0;
 for(int r=0;r<n&&r<width;r++){
  int m=opts[r].m;if(m==old)continue;Board z=b;put(&z,0,m);if(five(&z,0,m))continue;
  int seq[N],total=order4(s->q,z,seq),fail=0,dm=NONE,k=0,freq[N]={0};s->attempts++;
  for(;k<total;k++){
   int w=seq[k];Board y=z;put(&y,1,w);if(five(&y,1,w))break;
   Answer u={0};if(reply4(s->q,y,ply+2,dm,k<6?12:22,k<6?550:1400,&u)){
    int x=u.move;freq[x]++;if(dm==NONE||freq[dm]<freq[x])dm=x;
   }else if(++fail>max||(fail>=4&&fail==k+1))break;
  }
  if(k!=total)continue;
  int h=np++;while(h>0&&p[h-1].miss>fail){p[h]=p[h-1];h--;}
  p[h]=(Plan107){m,fail,0};
  if(!fail)break;
  if(np>=6&&max>p[5].miss)max=p[5].miss;
 }
 return np;
}
static int solve7(Solver *s,Board b,int ply,int old,int limit,int depth,int *chosen,int *upper){
 if(limit<=0)return -1;
 int max=s->focus?24:limit>=5?9:4;
 if(ply<13)max=s->focus?8:1;
 Plan107 plans[N];int np=screen7(s,b,ply,old,max,s->focus?40:limit>5?20:10,plans);
 long start=ftell(s->pf);
 for(int r=0;r<np&&r<(s->focus?14:4);r++){
  int m=plans[r].m,seq[N],cnt=0,cost=0,mx=0,dm=NONE,freq[N]={0};Board z=b;put(&z,0,m);
  int total=order4(s->q,z,seq);CHECK(!fseek(s->pf,start,SEEK_SET));
  for(;cnt<total;cnt++){
   int w=seq[cnt];Board y=z;put(&y,1,w);CHECK(!five(&y,1,w));Answer u={NONE};int d=ply+2;
   if(!reply4(s->q,y,d,dm,18,1400,&u)&&!better4(s->q,y,d,32,&u)){
    Option o[N];int n=choices(&y,o,N);U seen[N]={0};int ok=0;
    for(int j=0;j<n+N;j++){int v=j<n?o[j].m:j-n;if(seen[v]++||!free_at(&y,v))continue;
     if(fast4(s->q,y,d,v,12000,33,&u)){ok=1;break;}
    }
    if(!ok&&s->focus&&ply>=13){
     for(int ix=0;ix<n&&ix<10;ix++){Answer ex={0};if(try4(s->q,y,d,o[ix].m,(ix+3)&7,33,&ex)){u=ex;ok=1;break;}}
    }
    if(!ok&&ply<13){
     if(depth>=3||(!s->focus&&limit<3)||s->attempts>3500)break;
     long at=ftell(s->pf);put83(s->pf,w);put83(s->pf,255);put83(s->pf,8);
     int mm=NONE,dd=0;int c=solve7(s,y,d,NONE,limit-cost,depth+1,&mm,&dd);
     if(c<0)break;
     long end=ftell(s->pf);CHECK(!fseek(s->pf,at+1,SEEK_SET));put83(s->pf,mm);CHECK(!fseek(s->pf,end,SEEK_SET));
     cost+=c;if(dd>mx)mx=dd;continue;
    }
    if(!ok){
     if(cost+1>=limit||s->queries>(s->focus?180:22))break;
     int budgets[]={1500,16000,110000,1250000};u=(Answer){NONE};
     for(int j=0;j<(s->focus?4:limit>=5?3:2)&&!u.total;j++){
      int v=NONE;fprintf(s->e->in,"INFO max_node %d\n",budgets[j]);CHECK(!fflush(s->e->in));s->queries++;
      ask84(s->e,s->id*N+w,y,d-1,NONE,33,budgets[j],&v,s->log);
      CHECK(v<N&&free_at(&y,v));Answer temp={0};if(try4(s->q,y,d,v,(j+3)&7,33,&temp)){u=temp;break;}
      int dd=ask84(s->e,s->id*N+w,y,d-1,v,33,budgets[j],NULL,s->log);
      if(dd)u=(Answer){v,dd,4,0,0,0,0};
     }
     if(!u.total)break;
     if(u.kind==4)cost++;
    }
   }
   CHECK(u.total&&u.total<=33&&u.move<N);if(u.total>mx)mx=u.total;
   int x=u.move;freq[x]++;if(dm==NONE||freq[dm]<freq[x])dm=x;
   if(u.kind==4){put83(s->pf,w);put83(s->pf,x);put83(s->pf,4);put83(s->pf,u.total);}
   else write4(s->pf,s->q,s->id,w,y,d,u);
  }
  if(cnt==total&&cost<limit){*upper=mx;*chosen=m;return cost;}
 }
 CHECK(!fseek(s->pf,start,SEEK_SET));return -1;
}
static unsigned __stdcall worker7(void *arg){
 int k=(int)(intptr_t)arg;char fn[128];Solver s={0};s.q=workspace();s.e=activeEngines+k;
 sprintf(fn,D7 "records_%02d.csv",k);FILE *f=openfile(fn,"wb");
 sprintf(fn,D7 "engine_%02d.csv",k);s.log=openfile(fn,"wb");
 sprintf(fn,D7 "plan_%02d.proof",k);s.pf=openfile(fn,"wb");
 Engine *e=s.e;launch(e);CHECK(SetProcessAffinityMask(e->process,masks[k]));fprintf(e->in,"INFO max_memory 8388608\nINFO time_left 50000000\n");
 for(;;){
  int t=InterlockedIncrement(&cursor);t+=20667;if(t>=nums4)break;
  Trial a=jobs4[t];s.id=t;s.queries=0;s.focus=!!a.refs;s.attempts=0;int m=NONE,dd=0;long pos=ftell(s.pf),log=ftell(s.log);
  int c=solve7(&s,a.b,a.ply,a.old,a.weight,0,&m,&dd);
  if(c>=0){InterlockedIncrement(&plans7);if(a.ply==13&&s.focus)InterlockedIncrement(&heavy7);}
  fprintf(f,"%d,%d,%d,%d,%ld,%ld,%ld,%ld,%d\n",t,m,dd,c,pos,ftell(s.pf),log,ftell(s.log),s.attempts);
  InterlockedExchangeAdd(&candidates7,s.attempts);
  if(!(InterlockedIncrement(&completed)%500))printf("tested=%ld/%d plans=%ld hard=%ld trials=%ld\n",completed,nums4,plans7,heavy7,candidates7);
 }
 long end=ftell(s.pf);CHECK(!fflush(s.pf)&&!_chsize(_fileno(s.pf),end));done(f);done(s.pf);done(s.log);release(s.q);fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);return 0;
}
int main(void){
 tasks7();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 long long st=ticks();vcf_limit=500;workers96(worker7);CloseHandle(group);printf("tested=%ld plans=%ld hard=%ld trials=%ld queries=%ld wall=%.3f\n",completed,plans7,heavy7,candidates7,queries90,(ticks()-st)/(double)hz);
}
