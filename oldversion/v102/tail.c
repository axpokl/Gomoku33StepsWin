#define LIB96
#include "search.c"
/* A fallback at the last existing black move, never append a pair.
   Give related positions the same initial hint, still prove each board. */
static int parents101[G],num101;
static volatile LONG tries101;
static unsigned __stdcall tail101(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,DIR "tail_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "tail_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=num101)break;
  int i=parents101[t],ply=g[i].ply+2,hint=NONE,tries=0,hits=0;
  for(int step=0;step<N;step++){
   int w=(step*79+17)%N;
   if(g[i].to[w]>=0)continue;
   int old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
   tries++;
   Option o[N];int n=choices(&b,o,N);
   U seen[N]={0};int mwin=NONE;Answer ans={0};
   /* All legal replies, including those omitted by the former ordering.
      A direct winning point or a compulsory block is sufficient. */
   int forced=(n==1&&o[0].score>=900000);
   for(int x=-2;x<n+(forced?0:N);x++){
     int m=x==-2?hint:x==-1?old:x<n?o[x].m:(x-n+step*37)%N;
     if(m>=N||!free_at(&b,m)||seen[m]++)continue;
     Board z=b;put(&z,0,m);
     int frame=(x<0?1:((m*5+step*3+i)&7));Board y=turn(&z,frame);
     Answer a=solve91(q,y,ply,33,1);if(!a.total)continue;
     if(frame&&a.kind>1)for(int h=1;h<=q->tr.n;h++){
      U *pt=&q->tr.v[h].move;if(*pt<N)*pt=rot[inv[frame]][*pt];
     }
     cert(pf,i,w,a,&q->tr,z,ply);mwin=m;ans=a;hits++;hint=m;InterlockedIncrement(&solved);break;
    }
   if(mwin<N)fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,w,old,g[i].d[w],mwin,ans.total,ans.kind,ans.us,ans.tree);
   InterlockedIncrement(&tries101);
  }
  CHECK(!fflush(pf)&&!fflush(f));
  if(!(InterlockedIncrement(&completed)%500))printf("groups=%ld tested=%ld wins=%ld\n",completed,tries101,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){
 load101();
 for(int i=0;i<G;i++)if(g[i].active&&g[i].cost){
  for(int w=0;w<N;w++)if(g[i].to[w]<0){parents101[num101++]=i;break;}
 }
 printf("tail groups %d\n",num101);workers96(tail101);printf("groups=%ld tested=%ld wins=%ld\n",completed,tries101,solved);return 0;
}


