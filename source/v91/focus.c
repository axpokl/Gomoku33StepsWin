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
 int target=k/8,frame=k%8,id=target?281093:206698,w=target?143:61;
 Target *t=targets+id;Board b=t->board;put(&b,1,w);Board view=turn(&b,frame);
 int task=(id*N+w)*8+frame;
 int options[2][8]={{96,126,129,142,113,98,130,143},{96,144,158,159,110,114,126,127}};
 int limits[]={660000,5000000,25000000};
 for(int r=0;r<3;r++){
  int budget=limits[r];fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
  int suggested=NONE;
  ask84(e,task,view,t->ply+1,NONE,t->cap,budget,&suggested,log);
  for(int a=0;a<4;a++){
   int m=a==0?96:a==1?rot[inv[frame]][suggested]:options[target][(frame+a-2)%8];
   if(!free_at(&b,m))continue;
   int d=ask84(e,task,view,t->ply+1,rot[frame][m],t->cap,budget,NULL,log);
   fflush(log);
   if(d){fprintf(out,"%d,%d,%d,%d,4,%d,0,0,0\n",id,w,m,d,frame);printf("found id=%d m=%d d=%d frame=%d\n",id,m,d,frame);goto finish;}
  }
 }
 finish:
 fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(out);done(pf);done(log);release(q);return 0;
}
int main(int argc,char **argv){
 CHECK(argc==2);snprintf(retryPrefix,sizeof retryPrefix,"%d_",atoi(argv[1]));
 setbuf(stdout,NULL);timeBeginPeriod(1);LARGE_INTEGER f;CHECK(QueryPerformanceFrequency(&f));hz=f.QuadPart;init();init_lines();load_targets();start_cpu();
 int workers=16;group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));hard=0;vcf_limit=14000;
 HANDLE th[20];for(int k=0;k<workers;k++){th[k]=(HANDLE)_beginthreadex(NULL,0,rescue,(void*)(intptr_t)k,CREATE_SUSPENDED,NULL);CHECK(th[k]);CHECK(SetThreadAffinityMask(th[k],masks[k]));CHECK(ResumeThread(th[k])!=(DWORD)-1);}
 for(;;){DWORD code=WaitForMultipleObjects(workers,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int j=0;j<workers;j++){Engine *e=activeEngines+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 for(int k=0;k<workers;k++)CloseHandle(th[k]);CloseHandle(group);printf("retry resolved=%ld/%d\n",gapOK,gapN);return 0;
}


