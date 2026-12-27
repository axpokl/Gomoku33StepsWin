#include "core.h"
#include "again.h"
static volatile LONG tried4;
static unsigned __stdcall retry4(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];sprintf(fn,D4 "again_%02d.csv",k);FILE *f=openfile(fn,"wb");sprintf(fn,D4 "again_%02d.proof",k);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=initial4+InterlockedIncrement(&cursor);if(t>=nums4)break;Trial a=jobs4[t];
  Option o[N];int n=choices(&a.b,o,N),forced=n==1&&o[0].score>=900000;
  U used[N]={0};int work=0,hit=0;
  for(int h=-1;h<n+(forced?0:N)&&!hit;h++){
   int m=h==-1?a.old:h<n?o[h].m:h-n;
   if(m>=N||used[m]++||!free_at(&a.b,m)||(forced&&m!=o[0].m))continue;
   int rounds=h<6?3:1;
   for(int r=0;r<rounds;r++){
    work++;int cap=r==0?33:r==1?29:25;if(cap<=a.ply)continue;
    Answer ans={0};if(!try4(q,a.b,a.ply,m,(t*5+h+3*r+2)&7,cap,&ans))continue;
    Board z=a.b;put(&z,0,m);cert(pf,t,a.w,ans,&q->tr,z,a.ply);InterlockedIncrement(&solved);
    fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",t,m,ans.total,ans.kind,ans.us,ans.tree,ans.work);hit=1;break;
   }
  }
  InterlockedExchangeAdd(&tried4,work);
  if(!(InterlockedIncrement(&completed)%100)){CHECK(!fflush(f)&&!fflush(pf));}
 }done(f);done(pf);release(q);return 0;
}
int main(void){prime4();remaining4();long long st=ticks();workers96(retry4);printf("retested=%ld choices=%ld wins=%ld wall=%.3f\n",completed,tried4,solved,(ticks()-st)/(double)hz);return 0;}
