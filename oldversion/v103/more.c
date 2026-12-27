#define L5
#include "local.c"
typedef struct {int j,hint;} Need;
static Need *need5;
static int nneed;
static void read5(void){
 need5=malloc(sizeof(Need)*JOBS);CHECK(need5);
 for(int i=0;i<20;i++){
  char name[128];logname5(name,"gap",i,"csv");FILE *f=openfile(name,"r");
  int j,lim,prior,h;
  while(fscanf(f,"%d,%d,%d,%d",&j,&lim,&prior,&h)==4){
   CHECK(j>=0&&j<JOBS&&route[j].rep==j&&route[j].limit==lim&&route[j].old==prior);
   need5[nneed++]=(Need){j,h};
  }CHECK(feof(f));done(f);
 }
 printf("initial gaps %d\n",nneed);
}
static unsigned __stdcall other5(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 logname5(fn,"more",k,"dat");FILE *f=openfile(fn,"wb");logname5(fn,"more",k,"proof");FILE *pf=openfile(fn,"wb");
 for(;;){
  int ix=InterlockedIncrement(&cursor);if(ix>=nneed)break;
  int j=need5[ix].j,id=j/N,w=j%N;
  Target *t=targets+id;Board b=t->board;put(&b,1,w);int ply=t->ply+2;
  Option opts[N];int n=choices(&b,opts,N);int forced=n==1&&opts[0].score>=900000;
  U seen[N]={0};int prior=route[j].old;
  for(int x=-1;x<n+(forced?0:N);x++){
   int m=x<0?need5[ix].hint:x<n?opts[x].m:x-n;
   if(m>=N||!free_at(&b,m)||seen[m]++||(prior<N&&m!=prior))continue;
   Board z=b;put(&z,0,m);int frame=1+((m+j)%7);Board y=turn(&z,frame);
   Answer a=solve91(q,y,ply,t->cap,1);if(!a.total)continue;
   if(a.kind>1)for(int h=1;h<=q->tr.n;h++){U *s=&q->tr.v[h].move;if(*s<N)*s=rot[inv[frame]][*s];}
   cert(pf,id,w,a,&q->tr,z,ply);
   append5(f,(Hit){j,a.us,a.work,a.tree,m,a.total,a.kind,0});InterlockedIncrement(&solved);break;
  }
  if(!(InterlockedIncrement(&completed)%5000))printf("tested=%ld solved=%ld\n",completed,solved);
 }
 done(f);done(pf);release(q);return 0;
}
#ifndef R5
int main(void){
 begin5();read5();long long st=ticks();HANDLE th[20];
 for(int j=0;j<20;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,other5,(void*)(intptr_t)j,CREATE_SUSPENDED,NULL);CHECK(th[j]&&SetThreadAffinityMask(th[j],masks[j]));ResumeThread(th[j]);}
 CHECK(WaitForMultipleObjects(20,th,TRUE,INFINITE)==WAIT_OBJECT_0);CHECK(completed==nneed);
 printf("tested=%ld solved=%ld seconds=%.3f\n",completed,solved,(ticks()-st)/(double)hz);return 0;
}
#endif
