#include "base.h"
#define OLD81 "map/h8_v80_relaxed33_few"
#define OUT81 "map/h8_v81_rapfi33"
static int priority81[50000],plan81[50000],local81[MAXID];
static int base81[50000],depth81[50000],result81[50000],queue81[50000],next81[50000],cnt81,heads81[65536];
static Board pos81[50000];
static int record81(Board b,int ply){
 Board best=b;
 for(int t=1;t<8;t++){Board y=turn(&b,t);if(memcmp(&best,&y,sizeof b)<0)best=y;}
 Q h=17;for(int k=0;k<2;k++)for(int i=0;i<4;i++)h=(h^best.a[k][i])*1099511628211ULL;
 int slot=(h^(h>>32))&65535;
 for(int i=heads81[slot];i;i=next81[i])if(same(&pos81[i],&best)){CHECK(ply==depth81[i]);return i;}
 int i=++cnt81;CHECK(i<50000);pos81[i]=best;depth81[i]=ply;next81[i]=heads81[slot];heads81[slot]=i;return i;
}
static void prepare81(void){
 setbuf(stdout,NULL);init();init_lines();char s[512],path[220],w[8],b[8];int id,d,m=0;
 FILE *f0=openfile(OLD81 "_open_parents.csv","r");CHECK(fgets(s,sizeof s,f0));while(fgets(s,sizeof s,f0)){
  int nr;CHECK(sscanf(s,"%d,%*[^,],%*d,%*d,%d",&id,&nr)==2);local81[id]=nr;
 }done(f0);
 FILE *idx=openfile(OUT81 "_index.csv","wb");
 fputs("type,id,path,white,black,task,ply,previous_total\n",idx);
 FILE *f=openfile(OLD81 "_diagnosis.csv","r");CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  CHECK(sscanf(s,"%d,%*[^,],%*d,%*d,%*d,%*[^,],%*[^,],%d",&id,&d)==2);
  if(d>0&&d<=33)prior80[id]=d;
 }done(f);
 for(int j=0;j<=1;j++){
  f=openfile(j?OLD81 "_proof_pending.csv":OLD81 "_open_parents.csv","r");CHECK(fgets(s,sizeof s,f));
  while(fgets(s,sizeof s,f)){
   w[0]=b[0]=0;
   CHECK(sscanf(s,"%d,%219[^,],%7[^,],%7[^,]",&id,path,w,b)==4);
   char copy[224];strcpy(copy,path);Board z={0};int ply=0;
   for(char *u=strtok(copy," ");u;u=strtok(NULL," ")){put(&z,ply%2,pt77(u));ply++;}
   if(j){put(&z,1,pt77(w));put(&z,0,pt77(b));ply+=2;}
   CHECK(ply%2);int k=record81(z,ply);
   if(!j)priority81[k]=2;else if(local81[id]<=2&&!priority81[k])priority81[k]=1;
   if(!j&&prior80[id])result81[k]=prior80[id];
   fprintf(idx,"%s,%d,%s,%s,%s,%d,%d,%d\n",j?"LEAF":"PARENT",id,path,j?w:"",j?b:"",k,ply,result81[k]);m++;
  }done(f);
 }
 done(idx);CHECK(m==20903);
}
static FILE *audit81;
static CRITICAL_SECTION lock81;
static unsigned __stdcall play78(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=ntasks)break;
  Job73 *j=tasks+k;Sleep(2);int target=plan81[j->k];fprintf(e->in,"INFO MAX_MOVES 33\nINFO max_node %d\nINFO time_left 50000000\n",target);e->budget=budget;CHECK(!fflush(e->in));
  Analysis a=solve_engine(e,k);int d=a.mate>0?a.ply+a.mate:0;
  EnterCriticalSection(&lock81);
  fprintf(audit81,"%d,%d,%d,%s,%d,%d,%d\n",j->k,a.ply,target,a.ev,d,a.ms,a.depth);
  if(d&&d<=33)result81[j->k]=d;
  if(!(++finished%100))fflush(audit81);
  LeaveCriticalSection(&lock81);
 }return 0;
}
int main(int argc,char **argv){
 prepare81();InitializeCriticalSection(&lock81);
 int nt=12;budget=argc>1?atoi(argv[1]):12000;cur=-1;finished=0;
 FILE *f=fopen(OUT81 "_search.csv","r");int key,l;
 if(f){char buf[200];CHECK(fgets(buf,sizeof buf,f));while(fgets(buf,sizeof buf,f)){
  int p,d;CHECK(sscanf(buf,"%d,%d,%d,%*[^,],%d",&key,&p,&l,&d)==4&&key<=cnt81&&p==depth81[key]);
  if(d&&d<=33){result81[key]=d;}if(l>base81[key])base81[key]=l;
 }done(f);}
 audit81=openfile(OUT81 "_search.csv","ab");
 if(!f)fputs("task,ply,budget,score,black_total,ms,depth\n",audit81);
 for(int k=1;k<=cnt81;k++)plan81[k]=argc>2?(priority81[k]==2?(budget>96000?3000000:1200000):priority81[k]==1?(budget>96000?1000000:360000):budget):budget;
 for(int k=1;k<=cnt81;k++)if(!result81[k]&&base81[k]<plan81[k]){
  tasks[ntasks++]=(Job73){pos81[k],k,0,0,depth81[k],33,{0}};
 }
 DWORD start=GetTickCount();printf("unique %d budget %d jobs %d\n",cnt81,budget,ntasks);
 if(!ntasks){done(audit81);return 0;}
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 HANDLE th[16];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,play78,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int saved=0,next=200;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);
  CHECK(code==WAIT_TIMEOUT||code==WAIT_OBJECT_0);
  for(int j=0;j<nt;j++){
   Engine *e=engines+j;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
  if(finished>=next){printf("done %ld %.2fs\n",finished,(GetTickCount()-start)/1000.);next+=200;}
  if(code==WAIT_OBJECT_0)break;
 }
 CHECK(finished==ntasks);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);fputs("END\n",engines[j].in);fclose(engines[j].in);}
 for(int j=0;j<nt;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
 CloseHandle(group);
 done(audit81);
 for(int k=1;k<=cnt81;k++)saved+=!!result81[k];
 printf("reported %d missing %d seconds %.2f\n",saved,cnt81-saved,(GetTickCount()-start)/1000.);return 0;
}
