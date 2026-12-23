#include "repair_graph.h"
#include <io.h>
#include <fcntl.h>
typedef struct {int ply,mate,move,depth,limit,ms; char ev[24];} Analysis;
typedef struct {Board b;int k,id,w,ply,cap;Analysis a;} Job73;
static Job73 tasks[200000];
static int budget,ntasks;
static HANDLE group;
static int hard;
typedef struct {FILE *in,*out;HANDLE process;int budget;volatile LONG waiting;HANDLE pipe;} Engine;
static Engine engines[21];

static void launch(Engine *e){
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE ri,wi,ro,wo;
 CHECK(CreatePipe(&ri,&wi,&sa,0)&&SetHandleInformation(wi,HANDLE_FLAG_INHERIT,0));
 CHECK(CreatePipe(&ro,&wo,&sa,0)&&SetHandleInformation(ro,HANDLE_FLAG_INHERIT,0));
 STARTUPINFOA si={0};si.cb=sizeof si;si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=ri;si.hStdOutput=wo;si.hStdError=wo;
 PROCESS_INFORMATION pi;char cmd[]="pbrain-rapfi-windows-avx2.exe";
 CHECK(CreateProcessA("AI\\Rapfi\\pbrain-rapfi-windows-avx2.exe",cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,"AI\\Rapfi",&si,&pi));
 CHECK(AssignProcessToJobObject(group,pi.hProcess));
 CloseHandle(ri);CloseHandle(wo);CloseHandle(pi.hThread);e->process=pi.hProcess;
 e->pipe=wi;
 e->in=_fdopen(_open_osfhandle((intptr_t)wi,_O_WRONLY|_O_BINARY),"wb");
 e->out=_fdopen(_open_osfhandle((intptr_t)ro,_O_RDONLY|_O_BINARY),"rb");CHECK(e->in&&e->out);
 fprintf(e->in,"START 15\nINFO rule 0\nINFO timeout_turn %d\nINFO thread_num %d\n",hard?600000:120000,hard?2:1);fflush(e->in);
 char line[8192];do{CHECK(fgets(line,sizeof line,e->out)&&strncmp(line,"ERROR",5));}while(strncmp(line,"OK",2));
}



static Engine workers90[56];
static int *job90,jobN,budget90,mode90,threads90;
static volatile LONG batch90,processed90,rapOK,vctOK;
static void sync84(Engine *e){
 char buf[8192];fputs("ABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int ask84(Engine *e,int id,Board b,int ply,int m84,int cap,int budget,int *reply,FILE *log){
 if(m84<N){put(&b,0,m84);ply++;CHECK(!five(&b,0,m84));}
 
 DWORD begin=GetTickCount();char ev[32]="NA",pv[2048]="";int depth=0,m=NONE;
 int attempt=0;
 again84: sync84(e);depth=0;m=NONE;strcpy(ev,"NA");
   if(e->budget!=cap){fprintf(e->in,"INFO max_moves %d\n",cap);e->budget=cap;}
   fputs("BOARD\n",e->in);
   int ix[2]={0,0};
   for(int j=0;j<ply;j++){
    int c=j&1;while(ix[c]<N&&!has(&b,c,ix[c]))ix[c]++;
    int a=ix[c]++;CHECK(a<N);fprintf(e->in,"%d,%d,%d\n",a%15,a/15,c==(ply&1)?1:2);
   }
   fputs("DONE\n",e->in);CHECK(!fflush(e->in));
   char buf[8192];int first=NONE;
   for(;;){
    CHECK(fgets(buf,sizeof buf,e->out));buf[strcspn(buf,"\r\n")]=0;
    if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){if(++attempt<=8){fputs("STOP\n",e->in);CHECK(!fflush(e->in));Sleep(30);e->budget=0;goto again84;}printf("engine error id=%d %s\n",id,buf);exit(2);}
    int x,y,dep;
    if(sscanf(buf,"%d,%d",&x,&y)==2){CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(free_at(&b,m));break;}
    if(sscanf(buf,"MESSAGE depth %d",&dep)!=1)continue;
    char *v=strstr(buf," ev "),*path=strstr(buf," pv ");
    first=NONE;pv[0]=0;strcpy(ev,"NA");depth=dep;
    if(v)CHECK(sscanf(v+4,"%31s",ev)==1);
    if(path){
     CHECK(strlen(path+4)<sizeof pv&&!strchr(path+4,','));strcpy(pv,path+4);
     const char *s=pv;if(isalpha((unsigned char)s[0])&&isdigit((unsigned char)s[1]))first=token76(&s);
    }
   }

 int total=0,align=first==m;
 if(align&&ev[0]==(ply%2?'-':'+')&&ev[1]=='M'){
  char *end;long d=strtol(ev+2,&end,10);if(!*end&&d>=1&&((ply+d)&1)&&ply+d<=cap)total=ply+d;
 }
 if(total==ply+1&&!five(&b,0,m))total=0;

 if(reply)*reply=m;
 fprintf(log,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%lu,%d\n",id,m84,ply,cap,budget,ev,total,m,first,GetTickCount()-begin,depth);
 if(!(InterlockedIncrement(&queries90)%1024))CHECK(!fflush(log));
 return total;
}


static void defaults90(void){
 for(int i=1;i<=np90;i++){
  Parent90 *p=pp90+i;int freq[N]={0},best=0,def=NONE;
  for(int w=0;w<N;w++)if(p->task[w]){
   int entry=p->task[w],k=entry>>3,t=entry&7;Result90 *r=rr90+k;
   if(r->total){int m=rot[inv[t]][r->move];if(++freq[m]>best){best=freq[m];def=m;}}
  }
  p->def=def;
 }
}
static int localAfter90(Search *q,Board b,int k,int m,int ply,FILE *pf){
 Board c=b;put(&c,0,m);Task90 *r=tt90+k;long long start=ticks();
 if(five(&c,0,m)){
  rr90[k]=(Result90){(unsigned)micro90(start),0,1,budget90,m,ply+1,1,5,0,0};return 1;
 }
 q->deadline=start+hz/10-hz/1000;
 int d=prove(q,&c,ply+1,r->cap,9000,NULL);
 if(!d)return 0;
 int tree=1+tree90(&q->tr,q->tr.last);long long us=micro90(start);if(us>100000)return 0;
 rr90[k]=(Result90){(unsigned)us,q->used,tree,budget90,m,d,q->vct?3:2,6,0,0};
 CHECK(fwrite(&k,4,1,pf)==1);encode83(pf,&q->tr,q->tr.last);return 1;
}
static unsigned __stdcall search90(void *arg){
 int worker=(int)(intptr_t)arg;Engine *e=workers90+worker;
 Search *q=workspace();
 char file[160];sprintf(file,D90 "trial_%d_%02d.csv",budget90,worker);FILE *log=openfile(file,"wb");setvbuf(log,NULL,_IOFBF,1<<20);
 fputs("task,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log);
 sprintf(file,D90 "trial_%d_%02d.proof",budget90,worker);FILE *pf=openfile(file,"wb");setvbuf(pf,NULL,_IOFBF,1<<20);
 int chunk=budget90<20000?32:budget90<100000?8:1;
 for(;;){
  int first=InterlockedExchangeAdd(&batch90,chunk);if(first>=jobN)break;
  for(int z=first;z<first+chunk&&z<jobN;z++){
   int k=job90[z];Task90 *r=tt90+k;Result90 *o=rr90+k;Parent90 *p=pp90+r->parent;
   int ply=p->ply+1,m=NONE,previous=NONE,d=0;Board b=taskBoard(k);
   if(m==NONE&&mode90==0){
    m=previous;if(m>=N||!free_at(&b,m)){int def=p->def;if(def<N){m=rot[r->t][def];if(!free_at(&b,m))m=NONE;}}
   }
   if(m==NONE){
    ask84(e,k,b,ply,NONE,r->cap,budget90,&m,log);
    CHECK(m<N&&free_at(&b,m));
   }
   if(m!=previous||five(&b,0,m)){
    if(localAfter90(q,b,k,m,ply,pf)){InterlockedIncrement(&vctOK);InterlockedIncrement(&processed90);continue;}
   }
   CHECK(!five(&b,0,m));
   d=ask84(e,k,b,ply,m,r->cap,budget90,NULL,log);
   if(d){
    CHECK(d<=r->cap&&d>ply+1&&d%2);
    *o=(Result90){0,0,0,budget90,m,d,4,7,0,0};InterlockedIncrement(&rapOK);
   }else{o->move=m;o->budget=budget90;}
   InterlockedIncrement(&processed90);
  }
 }
 int zero=0;CHECK(fwrite(&zero,4,1,pf)==1);done(pf);done(log);release(q);return 0;
}
static void searchStage(int budget,int mode,int threads){
 budget90=budget;mode90=mode;threads90=threads;
 jobN=0;for(int k=1;k<=nt90;k++)if(!rr90[k].total&&tt90[k].lock<N&&rr90[k].budget<budget)job90[jobN++]=k;
 printf("budget=%d mode=%d jobs=%d\n",budget,mode,jobN);if(!jobN)return;
 defaults90();batch90=0;processed90=rapOK=vctOK=queries90=0;
 if(threads>jobN)threads=jobN;hard=budget>=60000000;group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 initCPU90();memset(workers90,0,sizeof(workers90));
 printf("CPU Rapfi workers: P=%d E=%d\n",threads-efficiencyWorkers90(threads),efficiencyWorkers90(threads));
 for(int t=0;t<threads;t++){
  Engine *e=workers90+t;launch(e);pinEngine90(e->process,t,threads);fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
 }
 HANDLE th[56];for(int t=0;t<threads;t++){th[t]=(HANDLE)_beginthreadex(NULL,0,search90,(void*)(intptr_t)t,CREATE_SUSPENDED,NULL);CHECK(th[t]);CHECK(SetThreadAffinityMask(th[t],workerMask90(t,threads))!=0);CHECK(ResumeThread(th[t])!=(DWORD)-1);}
 long long start=ticks();int next=10000;
 for(;;){
  DWORD code=WaitForMultipleObjects(threads,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);
  if(processed90>=next){printf("done=%ld/%d VCT=%ld Rapfi=%ld queries=%ld wall=%.2f\n",processed90,jobN,vctOK,rapOK,queries90,(ticks()-start)/(double)hz);next+=10000;}
  for(int t=0;t<threads;t++){
   Engine *e=workers90+t;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}
  }
 }
 for(int t=0;t<threads;t++){CloseHandle(th[t]);CloseHandle(workers90[t].process);}
 CloseHandle(group);CHECK(processed90==jobN);
 printf("stage done=%ld VCT=%ld Rapfi=%ld queries=%ld wall=%.3f\n",processed90,vctOK,rapOK,queries90,(ticks()-start)/(double)hz);
 
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);timeBeginPeriod(1);CHECK(argc>=3);int threads=atoi(argv[1]);CHECK(threads>0&&threads<=56);
 build90();FILE *marker=fopen(D90 "current.txt","r");int doneBudget=0;
 if(marker){CHECK(fscanf(marker,"%d",&doneBudget)==1);done(marker);load90("current");}else{FILE *f=fopen(D90 "deep_01.bin","rb");if(f){done(f);load90("deep");}else load90("local");}
 U *was=calloc(nt90+1,1);CHECK(was);
 for(int k=1;k<=nt90;k++)if(!rr90[k].total&&tt90[k].lock<N){was[k]=1;rr90[k].budget=0;}
 job90=calloc(nt90+1,4);CHECK(job90);vcf_limit=3000;
 for(int j=2;j<argc;j++){int budget=atoi(argv[j]);CHECK(budget>0);searchStage(budget,1,threads);}
 FILE *f=openfile(D90 "trial_results.csv","wb");fputs("task,old_move,move,total,budget,kind,how,us,work,tree,protected,old_selected\n",f);
 int won=0,protectedN=0,newN=0;for(int k=1;k<=nt90;k++)if(was[k]&&rr90[k].total){Task90 *t=tt90+k;Result90 *r=rr90+k;
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d\n",k,t->lock,r->move,r->total,r->budget,r->kind,r->how,r->us,r->work,r->tree,t->protectedMove,t->oldSelected);won++;if(r->move!=t->lock){newN++;protectedN+=t->protectedMove;}
 }
 done(f);printf("trial success=%d different=%d protected=%d\n",won,newN,protectedN);return 0;
}