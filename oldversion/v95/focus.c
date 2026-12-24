#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define PATH "map/v95/"
typedef struct {int parent,w,m,d,refs,weight,cap,prev,def;Board before;} Job93;
static Job93 jobs[COUNT];
static int queue93[COUNT],length93;
static int cmp93(const void *x,const void *y){return jobs[*(int*)y].weight-jobs[*(int*)x].weight;}
static unsigned __stdcall test93(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[160];
 sprintf(name,PATH "wide_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,PATH "wide_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 for(;;){
  int pos=InterlockedIncrement(&cursor);if(pos>=last)break;int i=queue93[pos];Job93 *j=jobs+i;
  Option opts[N];int n=choices(&j->before,opts,N);U tried[N]={0};
  int stop=0;int depths[]={16,20,14,22,24};
  for(int di=0;di<5&&!stop;di++)for(int x=-2;x<n;x++){
   int m=x==-2?j->m:x==-1?j->def:opts[x].m;
   if(!free_at(&j->before,m)||tried[m]++)continue;
   Board b=j->before;put(&b,0,m);int ply=targets[i].ply;
   int cap=ply+depths[di];if(cap>33)continue;Answer a=solve91(q,b,ply,cap,1);if(!a.total)continue;
   cert(pf,i,j->w,a,&q->tr,b,ply);
   fprintf(f,"%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",i,j->parent,coord[j->w],coord[j->m],coord[m],j->d,j->cap,a.total,a.kind,a.us,a.tree,j->weight,j->prev);
   InterlockedIncrement(&solved);stop=1;break;
  }
  if(!(InterlockedIncrement(&completed)%200))printf("tested=%ld strict=%ld\n",completed,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();load_targets();start_cpu();LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=14000;
 FILE *in=openfile("map/v94/tasks.bin","rb");CHECK(fread(jobs,sizeof(Job93),COUNT,in)==COUNT);done(in);length93=0; FILE *f0=openfile("map/v94/replace.csv","r");char line[1024];CHECK(fgets(line,sizeof line,f0));while(fgets(line,sizeof line,f0))jobs[atoi(line)].weight=0;done(f0);
 for(int i=0;i<COUNT;i++)if(jobs[i].refs==1&&jobs[i].weight>=20){
 jobs[i].cap=33;queue93[length93++]=i;}
 qsort(queue93,length93,sizeof(int),cmp93);printf("wider=%d\n",length93);last=length93;cursor=-1;HANDLE threads[20];CHECK(cpuN>=20);
 for(int k=0;k<20;k++){threads[k]=(HANDLE)_beginthreadex(NULL,0,test93,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(threads[k]&&SetThreadAffinityMask(threads[k],masks[k]));ResumeThread(threads[k]);}
 CHECK(WaitForMultipleObjects(20,threads,TRUE,INFINITE)==WAIT_OBJECT_0);printf("tested=%ld strict=%ld\n",completed,solved);return 0;
}
