#include "core.h"
static unsigned __stdcall hint4(void *arg){
 int tid=(int)(intptr_t)arg;Engine *e=activeEngines+tid;char fn[128];sprintf(fn,D4 "rapfi_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 launch(e);CHECK(SetProcessAffinityMask(e->process,masks[tid]));
 fprintf(e->in,"INFO max_memory 12582912\nINFO time_left 50000000\n");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=nums4||jobs4[t].weight<30)break;
  Trial a=jobs4[t];if(!a.depth||a.ply<5)continue;
  Option opts[5];int n=choices(&a.b,opts,5);if(n==1&&opts[0].score>=900000)continue;
  int move;
  for(int j=0;j<2;j++){
   int b=j==0?8000:a.weight>=1000?750000:a.weight>=100?210000:50000;
   fprintf(e->in,"INFO max_node %d\n",b);CHECK(!fflush(e->in));
   ask84(e,t,a.b,a.ply-1,NONE,33,b,&move,f);CHECK(move<N&&free_at(&a.b,move));
  }
  CHECK(!fflush(f));InterlockedIncrement(&completed);
 }
 fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(f);return 0;
}
int main(void){prime4();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 workers96(hint4);CloseHandle(group);printf("positions=%ld queries=%ld\n",completed,queries90);return 0;}
