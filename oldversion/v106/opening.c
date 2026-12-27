#define LIBPROBE
#include "../v104/probe.c"
#undef D4
#define D4 "map/v106/"
static unsigned __stdcall hint4(void *arg){
 int tid=(int)(intptr_t)arg;Engine *e=activeEngines+tid;char fn[128];sprintf(fn,D4 "rapfi_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 Search *q=workspace();sprintf(fn,D4 "screen_%02d.csv",tid);FILE *check=openfile(fn,"wb");launch(e);CHECK(SetProcessAffinityMask(e->process,masks[tid]));
 fprintf(e->in,"INFO max_memory 12582912\nINFO time_left 50000000\n");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=nums4)break;
  Trial a=jobs4[t];
  Search *unused=NULL;Option opts[5];int n=choices(&a.b,opts,5);if(n==1&&opts[0].score>=900000)continue;
  int move;
  for(int j=0;j<2;j++){
   int b=j==0?20000:a.ply==3?1800000:a.ply==5?320000:90000;
   fprintf(e->in,"INFO max_node %d\n",b);CHECK(!fflush(e->in));
   ask84(e,t,a.b,a.ply-1,NONE,33,b,&move,f);CHECK(move<N&&free_at(&a.b,move));
   Board z=a.b;put(&z,0,move);int seq[N],num=order4(q,z,seq),good=0,def=NONE,used=0;
   for(int h=0;h<num;h++){
    Board y=z;put(&y,1,seq[h]);Answer ans={0};
    if(five(&y,1,seq[h]))continue;
    if(reply4(q,y,a.ply+2,def,8,500,&ans)){
     good++;if(def==NONE)def=ans.move;if(ans.move==def)used++;
    }
   }
   fprintf(check,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",t,b,a.old,move,a.ply,num,good,def,used);

  }
  CHECK(!fflush(f));InterlockedIncrement(&completed);
 }
 fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(f);done(check);release(q);return 0;
}
int main(void){setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);
 FILE *f=openfile(D4 "early.csv","rb");char buf[512],*v[16];jobs4=calloc(JOB4,sizeof(Trial));CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){buf[strcspn(buf,"\r\n")]=0;CHECK(fields76(buf,v)==5);Trial *a=jobs4+nums4++;a->b=parse_board(v+3);a->old=point(v[2]);a->ply=atoi(v[1]);a->weight=atoi(v[0]);}
 done(f);group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 workers96(hint4);CloseHandle(group);printf("positions=%ld queries=%ld\n",completed,queries90);return 0;}
