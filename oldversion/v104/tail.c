#include "core.h"
static volatile LONG total4,local4;
static unsigned __stdcall run4(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[128];int prev=-1,pref=NONE;
 sprintf(name,D4 "tail_%02d.csv",tid);FILE *f=openfile(name,"wb");sprintf(name,D4 "tail_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=nums4)break;Trial a=jobs4[t];
  if(prev!=a.i){prev=a.i;pref=NONE;}
  Option o[N];int n=choices(&a.b,o,N);int force=n==1&&o[0].score>=900000;
  U tried[N]={0};Answer ans={0};int passes=0;
  for(int x=-2;x<n+(force?0:N);x++){
   int m=x==-2?pref:x==-1?a.old:x<n?o[x].m:x-n;
   if(m>=N||!free_at(&a.b,m)||tried[m]++||(force&&m!=o[0].m))continue;
   passes++;
   if(!try4(q,a.b,a.ply,m,(m+t*3+5)&7,33,&ans))continue;
   Board z=a.b;put(&z,0,m);cert(pf,t,a.w,ans,&q->tr,z,a.ply);
   fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d\n",t,m,ans.total,ans.kind,ans.us,ans.tree,ans.work,passes);
   InterlockedIncrement(&solved);if(a.depth)InterlockedIncrement(&expanded);else InterlockedIncrement(&local4);pref=m;break;
  }
  InterlockedExchangeAdd(&total4,passes);
  if(!(InterlockedIncrement(&completed)%5000))printf("tasks=%ld/%d wins=%ld tail=%ld parent=%ld trials=%ld\n",completed,nums4,solved,local4,expanded,total4);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){prime4();long long st=ticks();workers96(run4);printf("tasks=%ld wins=%ld tail=%ld parent=%ld trials=%ld wall=%.3f\n",completed,solved,local4,expanded,total4,(ticks()-st)/(double)hz);return 0;}

