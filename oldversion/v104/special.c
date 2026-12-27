#define FOCUSLIB
#include "survey.c"
static int list4[1000],nlist4;
static void filter4(void){
 for(int k=0;k<20;k++){
  char fn[160],line[8192],*r[24];sprintf(fn,D4 "focus_%02d.csv",k);FILE *f=openfile(fn,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,r)==8);if(atoi(r[3])<=9&&!atoi(r[5]))list4[nlist4++]=atoi(r[0]);
  }done(f);
 }
}
static unsigned __stdcall certify4(void *arg){
 int k=(int)(intptr_t)arg;char fn[128];sprintf(fn,D4 "special_%02d.csv",k);FILE *f=openfile(fn,"wb");sprintf(fn,D4 "special_%02d.proof",k);FILE *pf=openfile(fn,"wb");
 sprintf(fn,D4 "eval_%02d.csv",k);FILE *log=openfile(fn,"wb");Search *q=workspace();
 Engine *e=activeEngines+k;launch(e);CHECK(SetProcessAffinityMask(e->process,masks[k]));fprintf(e->in,"INFO max_memory 16777216\nINFO time_left 50000000\n");
 for(;;){
  int j=InterlockedIncrement(&cursor);if(j>=nlist4)break;int ix=list4[j];Focus u=tests4[ix];Board z=u.b;put(&z,0,u.m);int list[N],n=order4(q,z,list),miss=0,hint=NONE,mx=0,bad=0;
  CHECK(!five(&z,0,u.m));long at=ftell(pf);
  for(int h=0;h<n;h++){
   int w=list[h];Board b=z;put(&b,1,w);CHECK(!five(&b,1,w));Answer a={NONE};
   if(!assess(q,b,u.ply+2,hint,&a)){
    int budget[]={4000,60000,450000,2200000};
    int tries=(ix==154||ix==119||ix==80||ix==316||ix==318||ix==530)?4:3;
    for(int r=0;r<tries&&!a.total;r++){
     int m=NONE;fprintf(e->in,"INFO max_node %d\n",budget[r]);CHECK(!fflush(e->in));
     ask84(e,ix*N+w,b,u.ply+1,NONE,33,budget[r],&m,log);CHECK(m<N&&free_at(&b,m));
     if(try4(q,b,u.ply+2,m,r+1,33,&a))break;
     int d=ask84(e,ix*N+w,b,u.ply+1,m,33,budget[r],NULL,log);
     if(d)a=(Answer){m,d,4,0,0,0,0};
    }
   }
   if(!a.total){bad=1;break;}miss+=a.kind==4;hint=a.move;if(mx<a.total)mx=a.total;
   write4(pf,q,ix,w,b,u.ply+2,a);
  }
  if(bad)CHECK(!fseek(pf,at,SEEK_SET));else InterlockedIncrement(&solved);
  fprintf(f,"%d,%d,%d,%d,%d,%d,%ld,%ld\n",ix,u.t,u.m,bad,miss,mx,at,ftell(pf));CHECK(!fflush(f)&&!fflush(log)&&!fflush(pf));InterlockedIncrement(&completed);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(pf);done(f);done(log);release(q);fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);return 0;
}
int main(void){
 prime4();loadfixed();choicesfocus();filter4();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 long long st=ticks();workers96(certify4);CloseHandle(group);printf("tasks=%ld solved=%ld queries=%ld wall=%.3f\n",completed,solved,queries90,(ticks()-st)/(double)hz);return 0;
}
