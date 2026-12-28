#define L5
#include "local.c"
static Hit *base6;
static U *dup6;
static volatile LONG changes6,ai6;
static int modal6(int id){
 int count[N]={0},dm=0;
 for(int w=0;w<N;w++)if(free_at(&targets[id].board,w)){
  int j=id*N+w;Route r=route[j];Hit a=base6[r.rep];CHECK(a.d);
  int m=rot[inv[r.frame]][rot[route[r.rep].frame][a.m]];count[m]++;if(count[m]>count[dm])dm=m;
 }
 return dm;
}
static unsigned __stdcall compress6(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 logname5(fn,"mode",k,"dat");FILE *f=openfile(fn,"wb");
 logname5(fn,"mode",k,"proof");FILE *pf=openfile(fn,"wb");
 for(;;){
  int id=InterlockedIncrement(&cursor);if(id>=K5)break;Target *t=targets+id;int dm=modal6(id);
  for(int w=0;w<N;w++)if(free_at(&t->board,w)){
   int j=id*N+w;Hit h=base6[j];
   if(route[j].rep!=j||dup6[j]||route[j].old<N||dm==w||h.m==dm)continue;
   Board b=t->board;put(&b,1,w);CHECK(free_at(&b,dm));put(&b,0,dm);
   int lim=h.k==4?t->cap:h.d;Answer a=solve91(q,b,t->ply+2,lim,1);if(!a.total)continue;
   cert(pf,id,w,a,&q->tr,b,t->ply+2);
   append5(f,(Hit){j,a.us,a.work,a.tree,dm,a.total,a.kind,0});InterlockedIncrement(&changes6);if(h.k==4)InterlockedIncrement(&ai6);
  }
 }done(f);done(pf);release(q);return 0;
}
int main(int argc,char **argv){
 begin5();base6=calloc(JOBS,sizeof(Hit));dup6=calloc(JOBS,1);CHECK(base6&&dup6);
 FILE *f=openfile(F5 "scratch_hits.bin","rb");CHECK(fread(base6,sizeof(Hit),JOBS,f)==JOBS);done(f);
 for(int j=0;j<JOBS;j++)if(route[j].limit&&route[j].rep!=j)dup6[route[j].rep]=1;
 if(argc==1){
  HANDLE th[20];for(int j=0;j<20;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,compress6,(void*)(intptr_t)j,CREATE_SUSPENDED,NULL);CHECK(th[j]&&SetThreadAffinityMask(th[j],masks[j]));ResumeThread(th[j]);}
  CHECK(WaitForMultipleObjects(20,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 }
 int applied=0,ai=0,peak=0;Trace tr={0};tr.active=1;int *mode=calloc(K5,4);for(int id=0;id<K5;id++)mode[id]=modal6(id);
 for(int k=0;k<20;k++){
  char fn[128];logname5(fn,"mode",k,"dat");f=openfile(fn,"rb");logname5(fn,"mode",k,"proof");FILE *pf=openfile(fn,"rb");Hit a;
  while(fread(&a,sizeof a,1,f)==1){
   int j=a.id,id=j/N,w=j%N;CHECK(j>=0&&j<JOBS&&route[j].rep==j&&route[j].old==NONE&&!dup6[j]);
   Target *t=targets+id;Hit h=base6[j];CHECK(a.m==mode[id]&&h.m!=a.m&&a.us>=0&&a.us<=100000&&a.k>=1&&a.k<=3&&a.d>=t->ply+2&&a.d<=t->cap&&(h.k==4||a.d<=h.d));
   Board b=t->board;put(&b,1,w);CHECK(!five(&b,1,w)&&free_at(&b,a.m));put(&b,0,a.m);CHECK(!!five(&b,0,a.m)==(a.k==1));
   if(a.k>1){int z;CHECK(fread(&z,4,1,pf)==1&&z==id&&get83(pf)==w&&get83(pf)==a.k&&get83(pf)==a.d);
    tr.n=0;tr.last=decode83(pf,&tr,a.d-t->ply-2,1);CHECK(a.tree==1+tree_size(&tr,tr.last)&&replay_win(&tr,&b,1,a.k-2,a.d-t->ply-2));}
   base6[j]=a;applied++;ai+=h.k==4;if(peak<a.us)peak=a.us;
  }CHECK(feof(f)&&fgetc(pf)==EOF);done(f);done(pf);
 }
 if(argc==1)CHECK(applied==changes6&&ai==ai6);
 f=openfile(F5 "scratch_mode.bin","wb");CHECK(fwrite(base6,sizeof(Hit),JOBS,f)==JOBS);done(f);
 printf("default_replacements=%d formerly_AI=%d max_us=%d\n",applied,ai,peak);
}
