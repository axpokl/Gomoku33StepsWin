#define main old5
#include "search.c"
#undef main
#include "schema.h"
static volatile LONG jobs5,missing5;
static Answer goal5(Search *q,Board b,int ply,int cap,int m,int thorough){
 Answer a={0};a.move=m;if(m>=N||!free_at(&b,m))return a;
 put(&b,0,m);a=solve91(q,b,ply+1,cap,thorough);a.move=m;return a;
}
static Answer select5(Search *q,Board b,int ply,int cap,int prior,int pref,int *freq){
 U tried[N]={0};Answer a={0};a.move=NONE;
 if(prior<N)return goal5(q,b,ply,cap,prior,1);
 for(int step=-1;step<2;step++){
  int m=NONE;
  if(step<0)m=pref;else for(int x=0;x<N;x++)if(freq[x]&&!tried[x]&&free_at(&b,x)&&(m==NONE||freq[x]>freq[m]))m=x;
  if(m>=N||!free_at(&b,m))continue;tried[m]=1;a=goal5(q,b,ply,cap,m,0);if(a.total)return a;
 }
 long long st=ticks();q->quick=2;q->deadline=st+hz*99/1000;int m=NONE,d=prove(q,&b,ply,cap,100000000,&m);
 if(d&&m<N){Board c=b;put(&c,0,m);a=(Answer){m,d,q->vct?3:2,q->used,1+tree_size(&q->tr,q->tr.last),elapsed_us(st),0};
  if(five(&c,0,m)){a.kind=1;a.tree=1;}if(a.us<=100000)return a;}
 Option opts[10];int n=choices(&b,opts,10);
 for(int i=0;i<n;i++){
  m=opts[i].m;if(tried[m]&&i>=3)continue;
  a=goal5(q,b,ply,cap,m,1);if(a.total)return a;
 }
 return (Answer){NONE};
}
static unsigned __stdcall local5(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char file[128];
 logname5(file,"local",k,"dat");FILE *out=openfile(file,"wb");
 logname5(file,"local",k,"proof");FILE *pf=openfile(file,"wb");
 logname5(file,"gap",k,"csv");FILE *miss=openfile(file,"wb");
 for(;;){
  int id=InterlockedIncrement(&cursor);if(id>=K5)break;
  Target *t=targets+id;int freq[N]={0},hint=NONE,work=0,gaps=0;
  q->deadline=ticks()+hz/20;q->quick=2;prove(q,&t->board,t->ply+1,t->cap,100000,&hint);
  int pass=hint;
  for(int w=0;w<N;w++)if(free_at(&t->board,w)){
   int j=id*N+w;Route u=route[j];if(u.rep!=j)continue;
   Board b=t->board;put(&b,1,w);CHECK(!five(&b,1,w)&&u.limit==t->cap);
   Answer a=select5(q,b,t->ply+1,t->cap,u.old,hint,freq);
   if(!a.total){fprintf(miss,"%d,%d,%d,%d\n",j,t->cap,u.old,hint);gaps++;continue;}
   CHECK(a.kind>=1&&a.kind<=3&&a.us<=100000&&a.total<=t->cap&&a.total>=t->ply+2);
   put(&b,0,a.move);CHECK(!!five(&b,0,a.move)==(a.total==t->ply+2));
   cert(pf,id,w,a,&q->tr,b,t->ply+2);
   append5(out,(Hit){j,a.us,a.work,a.tree,a.move,a.total,a.kind,0});
   freq[a.move]++;if(hint>=N||freq[hint]<freq[a.move])hint=a.move;if(pass<N&&freq[pass]>=freq[hint])hint=pass;work++;
  }
  InterlockedExchangeAdd(&jobs5,work);InterlockedExchangeAdd(&missing5,gaps);
  if(!(InterlockedIncrement(&completed)%1000)){printf("parents=%ld local=%ld gaps=%ld\n",completed,jobs5,missing5);CHECK(!fflush(miss));}
 }
 done(out);done(pf);done(miss);release(q);return 0;
}
static void begin5(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);LARGE_INTEGER f;CHECK(QueryPerformanceFrequency(&f));hz=f.QuadPart;init();init_lines();load_targets();start_cpu();CHECK(cpuN==20);vcf_limit=14000;routes5();cursor=-1;
}
#ifndef L5
int main(void){
 begin5();long long st=ticks();HANDLE th[20];
 for(int j=0;j<20;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,local5,(void*)(intptr_t)j,CREATE_SUSPENDED,NULL);CHECK(th[j]&&SetThreadAffinityMask(th[j],masks[j]));ResumeThread(th[j]);}
 CHECK(WaitForMultipleObjects(20,th,TRUE,INFINITE)==WAIT_OBJECT_0);CHECK(completed==K5);
 printf("parents=%ld local=%ld gaps=%ld seconds=%.3f\n",completed,jobs5,missing5,(ticks()-st)/(double)hz);return 0;
}
#endif
