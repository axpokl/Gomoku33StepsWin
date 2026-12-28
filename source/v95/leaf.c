#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define FOLDER "map/v95/"
#define SIZE95 501783
static Board boards[SIZE95];static int plys[SIZE95],caps[SIZE95];
static void read95(void){
 FILE *f=openfile("map/v94/pending_unique.csv","r");char buf[512],*v[24];int n=0;CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  buf[strcspn(buf,"\r\n")]=0;CHECK(n<SIZE95&&fields76(buf,v)==3);
  Board b=parse_board(v+1),can;CHECK(!canonical84(b,&can));
  boards[n]=b;plys[n]=stones(b);caps[n]=atoi(v[0]);CHECK(plys[n]%2&&plys[n]<caps[n]&&caps[n]<=33);n++;
 }done(f);CHECK(n==SIZE95);
}
static unsigned __stdcall leaf95(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[128];
 sprintf(name,FOLDER "leaf_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,FOLDER "leaf_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 for(;;){
  int i=InterlockedIncrement(&cursor);if(i>=last)break;
  Answer a=solve91(q,boards[i],plys[i],33,1);
  if(a.total){
   cert(pf,i,NONE,a,&q->tr,boards[i],plys[i]);
   fprintf(f,"%d,%d,%d,%d,%d,%d\n",i,caps[i],a.total,a.kind,a.us,a.tree);InterlockedIncrement(&solved);
  }
  if(!(InterlockedIncrement(&completed)%20000))printf("done=%ld strict=%ld\n",completed,solved);
 }
 done(f);done(pf);release(q);return 0;
}
#ifndef READ95
int main(void){
 setbuf(stdout,NULL);init();init_lines();start_cpu();LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=14000;read95();
 last=SIZE95;cursor=-1;HANDLE threads[20];CHECK(cpuN>=20);
 for(int k=0;k<20;k++){threads[k]=(HANDLE)_beginthreadex(NULL,0,leaf95,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(threads[k]&&SetThreadAffinityMask(threads[k],masks[k]));ResumeThread(threads[k]);}
 CHECK(WaitForMultipleObjects(20,threads,TRUE,INFINITE)==WAIT_OBJECT_0);printf("tested=%ld strict=%ld\n",completed,solved);return 0;
}
#endif
