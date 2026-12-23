#define main old_search_main
#include "search.c"
#undef main
typedef struct {int id,w;} Gap91;
static Gap91 *gaps;static int gapN;static volatile LONG gapCursor=-1,gapDone,gapOK;static char retryPrefix[32];
static Answer retry_move(Search *q,Board b,int ply,int cap,int m){
 Answer a={0};a.move=m;if(m>=N||!free_at(&b,m))return a;put(&b,0,m);a=solve91(q,b,ply+1,cap,1);a.move=m;return a;
}
static unsigned __stdcall rescue(void *arg){
 int k=(int)(intptr_t)arg;Engine *e=activeEngines+k;launch(e);CHECK(SetProcessAffinityMask(e->process,masks[k]));Search *q=workspace();char name[128];
 snprintf(name,sizeof name,OUT "retry_%s%02d.csv",retryPrefix,k);FILE *out=openfile(name,"wb");snprintf(name,sizeof name,OUT "retry_%s%02d.proof",retryPrefix,k);FILE *pf=openfile(name,"wb");snprintf(name,sizeof name,OUT "retry_rapfi_%s%02d.csv",retryPrefix,k);FILE *log=openfile(name,"wb");
 for(;;){int i=InterlockedIncrement(&gapCursor);if(i>=gapN)break;Gap91 g=gaps[i];Target *t=targets+g.id;Board b=t->board;put(&b,1,g.w);Answer a={0};a.move=NONE;int frame=0;
  if(!five(&b,1,g.w)){
   Option list[10];int amount=choices(&b,list,10);for(int j=0;j<amount&&!a.total;j++)a=retry_move(q,b,t->ply+1,t->cap,list[j].m);
   const int budgets[]={660000,3200000,6600000,20000000,60000000};
   for(int r=0;r<5&&!a.total;r++)for(int u=0;u<4&&!a.total;u++){
    int budget=budgets[r],m;Board oriented=turn(&b,u);fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
    int task=(g.id*N+g.w)*8+u;ask84(e,task,oriented,t->ply+1,NONE,t->cap,budget,&m,log);
    int actual=rot[inv[u]][m];a=retry_move(q,b,t->ply+1,t->cap,actual);if(a.total)break;
    int d=ask84(e,task,oriented,t->ply+1,m,t->cap,budget,NULL,log);if(d){a.total=d;a.kind=4;frame=u;}
   }
  }
  if(a.total){Board c=b;put(&c,0,a.move);CHECK(a.total<=t->cap);cert(pf,g.id,g.w,a,&q->tr,c,t->ply+2);InterlockedIncrement(&gapOK);}
  fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",g.id,g.w,a.move,a.total,a.kind,frame,a.us,a.work,a.tree);CHECK(!fflush(out)&&!fflush(pf)&&!fflush(log));
  printf("retry %ld/%d success=%ld last=%d/%s total=%d/%d\n",InterlockedIncrement(&gapDone),gapN,gapOK,g.id,coord[g.w],a.total,t->cap);
 }
 fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(out);done(pf);done(log);release(q);return 0;
}
int main(int argc,char **argv){
 CHECK(argc==2);snprintf(retryPrefix,sizeof retryPrefix,"%d_",atoi(argv[1]));
 setbuf(stdout,NULL);timeBeginPeriod(1);LARGE_INTEGER f;CHECK(QueryPerformanceFrequency(&f));hz=f.QuadPart;init();init_lines();load_targets();start_cpu();
 FILE *file=openfile(OUT "fourth_missing.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,file));int room=1024;gaps=malloc(room*sizeof *gaps);CHECK(gaps);
 while(fgets(line,sizeof line,file)){CHECK(fields76(line,v)==11);int id=atoi(v[0]),w=point(v[7]);CHECK(id>=0&&id<COUNT&&w<N&&free_at(&targets[id].board,w)&&atoi(v[6])==targets[id].cap);if(gapN>=room){room*=2;gaps=realloc(gaps,room*sizeof *gaps);CHECK(gaps);}gaps[gapN++]=(Gap91){id,w};}done(file);
 if(!gapN)return 0;int workers=smaller(gapN,smaller(cpuN,20));group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));hard=0;vcf_limit=14000;
 HANDLE th[20];for(int k=0;k<workers;k++){th[k]=(HANDLE)_beginthreadex(NULL,0,rescue,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(th[k]);CHECK(SetThreadAffinityMask(th[k],masks[k]));CHECK(ResumeThread(th[k])!=(DWORD)-1);}
 for(;;){DWORD code=WaitForMultipleObjects(workers,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int j=0;j<workers;j++){Engine *e=activeEngines+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 for(int k=0;k<workers;k++)CloseHandle(th[k]);CloseHandle(group);printf("retry resolved=%ld/%d\n",gapOK,gapN);return 0;
}



