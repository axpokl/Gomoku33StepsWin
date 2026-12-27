#define FOCUSLIB
#include "survey.c"
static int ws4[]={67,109,95,39,51,25,36,66};
static Board base458(void){
 Trial a=jobs4[458];CHECK(a.i==317909&&a.ply==9);Board b=a.b;
 put(&b,0,160);put(&b,1,176);put(&b,0,111);return b;
}
static int analyze458(Search *q,Engine *e,FILE *log,int id,Board y,int strong,Answer *a){
 int budgets[]={5000,80000,600000,3200000};
 for(int k=0;k<strong;k++){
  int m=NONE;fprintf(e->in,"INFO max_node %d\n",budgets[k]);CHECK(!fflush(e->in));
  ask84(e,id,y,14,NONE,33,budgets[k],&m,log);
  CHECK(m<N&&free_at(&y,m));if(try4(q,y,15,m,k+1,33,a))return 1;
  int v=ask84(e,id,y,14,m,33,budgets[k],NULL,log);if(v){*a=(Answer){m,v,4,0,0,0,0};return 1;}
 }
 return 0;
}
static unsigned __stdcall explore458(void *arg){
 int k=(int)(intptr_t)arg;if(k>8)return 0;
 Search *q=workspace();char fn[128];sprintf(fn,D4 "deep_%02d.csv",k);FILE *out=openfile(fn,"wb");
 sprintf(fn,D4 "deep_%02d.proof",k);FILE *pf=openfile(fn,"wb");sprintf(fn,D4 "follow_%02d.csv",k);FILE *log=openfile(fn,"wb");
 Board b=base458();
 if(k==8){
  int hint=NONE,list[N];int n=order4(q,b,list),nmiss=0;
  for(int j=0;j<n;j++){
   int w=list[j];Board y=b;put(&y,1,w);Answer a={NONE};
   if(assess(q,y,13,hint,&a))hint=a.move;
   else {a=(Answer){NONE};int found=0;for(int v=0;v<8;v++)found+=ws4[v]==w;CHECK(found);nmiss++;}
   write4(pf,q,458,w,y,13,a);
  }
  CHECK(nmiss==8);fprintf(out,"458,111,8,214,0,%ld\n",ftell(pf));
 }else{
  int w0=ws4[k];put(&b,1,w0);CHECK(!five(&b,1,w0));Engine *e=activeEngines+k;launch(e);CHECK(SetProcessAffinityMask(e->process,masks[k]));fprintf(e->in,"INFO max_memory 16777216\nINFO time_left 50000000\n");
  int suggest[N]={0};const int budgets[]={9500,140000,990000};
  for(int u=0;u<3;u++){int m=NONE;fprintf(e->in,"INFO max_node %d\n",budgets[u]);CHECK(!fflush(e->in));ask84(e,10000000+k,b,12,NONE,33,budgets[u],&m,log);suggest[m]=1;}
  int loss[N],order[N],n=0;for(int m=0;m<N;m++)if(free_at(&b,m)){
   Board z=b;put(&z,0,m);if(five(&z,0,m))continue;
   int cells[N],l=order4(q,z,cells),num=0,hint=NONE;
   for(int v=0;v<l;v++){
    int w=cells[v];Board y=z;put(&y,1,w);Answer a={NONE};
    if(five(&y,1,w)){num=300;break;}
    if(assess(q,y,15,hint,&a))hint=a.move;else if(++num>34&&!suggest[m])break;
   }
   loss[m]=num;if(num<=34||(suggest[m]&&num<90))order[n++]=m;
  }
  int best=99,tried=0;
  for(int j=0;j<n;j++){
   int v=j;for(int z=j+1;z<n;z++)if(loss[order[z]]-10*suggest[order[z]]<loss[order[v]]-10*suggest[order[v]])v=z;
   int m=order[v];order[v]=order[j];order[j]=m;if(loss[m]>=best||(!suggest[m]&&tried>=10))continue;tried++;
   Board z=b;put(&z,0,m);int list[N],l=order4(q,z,list),hint=NONE,missing=0,mx=0,bad=0;long start=ftell(pf);
   for(int h=0;h<l;h++){
    int w=list[h];Board y=z;put(&y,1,w);Answer a={NONE};
    if(!assess(q,y,15,hint,&a)&&!analyze458(q,e,log,(k*N+m)*N+w,y,suggest[m]?4:2,&a)){bad=1;break;}
    CHECK(a.total&&a.total<=33);hint=a.move;missing+=a.kind==4;if(a.total>mx)mx=a.total;write4(pf,q,m,w,y,15,a);
   }
   if(bad)CHECK(!fseek(pf,start,SEEK_SET));else best=missing;
   fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%ld,%ld\n",w0,m,loss[m],suggest[m],bad,missing,mx,start,ftell(pf));CHECK(!fflush(out)&&!fflush(log)&&!fflush(pf));
  }
  if(best<99)InterlockedIncrement(&solved);printf("defense=%d best=%d tried=%d\n",w0,best,tried);
  fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(pf);done(log);done(out);release(q);return 0;
}
#ifndef LIB458
int main(void){
 prime4();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 workers96(explore458);CloseHandle(group);printf("covered=%ld of 8 queries=%ld\n",solved,queries90);return 0;
}
#endif
