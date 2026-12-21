#include "upstream.h"
#define main previous78
#include "grow.c"
#undef main
static int oldval[2000],capold[2000],startid[2000],startslot[2000],hints78[2000];
static void late78(void){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V78 "_r5.proof");Board b={0};put(&b,0,112);layout78(0,b);
 FILE *f=openfile(V78 "_r5_legacy.csv","r");char buf[2048];CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  char *v[12]={buf};for(int k=1;k<12;k++){char *t=strchr(v[k-1],',');CHECK(t);*t=0;v[k]=t+1;}
  int i=atoi(v[0]),w=pt77(v[2]),oldcap=atoi(v[4]),d=atoi(v[7]);CHECK(i>=0&&i<orig75&&w<N);
  if(!state[i]||(d&&(oldcap<=0||d<=oldcap)))continue;
  State77 *s=state[i];int k=0;while(k<s->used&&s->edge[k].w!=w)k++;CHECK(k<s->used);
  int cap=s->edge[k].limit;if(oldcap>0&&oldcap<cap)cap=oldcap;
  Board z=s->board;put(&z,1,w);int j=ntasks++;CHECK(j<2000);
  oldval[j]=d;capold[j]=cap;startid[j]=i;startslot[j]=k;
  tasks[j]=(Job73){z,j,i,w,s->depth+1,cap,{0}};
 }
 done(f);printf("historical tasks %d\n",ntasks);
}
static unsigned __stdcall play78(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=ntasks)break;
  Job73 *j=tasks+k;
  Sleep(3);fprintf(e->in,"INFO MAX_MOVES %d\n",j->cap);CHECK(!fflush(e->in));
  j->a=solve_engine(e,k);InterlockedIncrement(&finished);
 }
 return 0;
}
static int engine78(void){
 DWORD start=GetTickCount();
 int nt=10;budget=100000;cur=-1;finished=0;
 printf("AI jobs %d\n",ntasks);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 FILE *out=openfile(V78 "_limits_ai.csv","wb");fputs("task,ply,cap,move,score,total,ms,previous_total\n",out);
 HANDLE th[16];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,play78,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int saved=0,next=1000;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);
  CHECK(code==WAIT_TIMEOUT||code==WAIT_OBJECT_0);
  for(int j=0;j<nt;j++){
   Engine *e=engines+j;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }
  if(finished>=next){printf("done %ld %.2fs\n",finished,(GetTickCount()-start)/1000.);next+=1000;}
  if(code==WAIT_OBJECT_0)break;
 }
 CHECK(finished==ntasks);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);fputs("END\n",engines[j].in);fclose(engines[j].in);}
 for(int j=0;j<nt;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
 CloseHandle(group);
 for(int j=0;j<ntasks;j++){
  Job73 t=tasks[j];Analysis a=t.a;int d=a.mate>0?a.ply+a.mate:0;saved+=d>0&&d<=t.cap;
  fprintf(out,"%d,%d,%d,%s,%s,%d,%d,%d\n",t.k,t.ply,t.cap,coord[a.move],a.ev,d,a.ms,oldval[t.k]);
 }
 done(out);printf("AI candidates within cap %d, seconds %.2f\n",saved,(GetTickCount()-start)/1000.);
 return 0;
}
static unsigned __stdcall reduce78(void *arg){
 (void)arg;Thread78 c={0};c.q=workspace();
 for(int k=1;k<=4;k++)c.nil[k]=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=ntasks)break;
  Job73 t=tasks[j];int p=startid[j];Answer a=state[p]->edge[startslot[j]];
  int ai=t.a.move;Option v[N];int n=choices(&t.b,v,16);U seen[N]={0};
  for(int z=-2;z<n;z++){
   int m=z==-2?ai:z==-1?a.b:v[z].m;
   if(m>=N||seen[m]++||!free_at(&t.b,m))continue;
   int cap=smaller(t.cap,binding(p,a.w,m));if(cap<t.ply+1)continue;
   Board pos=t.b;put(&pos,0,m);int d=prove(c.q,&pos,t.ply+1,cap,30000,NULL);
   if(d){
    Task77 *r=work+j;r->solved=d;chosen78[j]=m;
    if(d>t.ply+1){r->pack.mode=c.q->vct;r->pack.d=d;encode77(&r->pack,&c.q->tr,c.q->tr.last);}
    break;
   }
   c.left=z<0?170:20;
   Branch78 *best=attempt78(&c,pos,t.ply+1,cap,z<0?4:2);
   if(best){solution[j]=best;chosen78[j]=m;break;}
  }
 }
 for(int k=1;k<=4;k++)release(c.nil[k]);
 release(c.q);return 0;
}
static int reachable78[MAXID];
static void keep78(int i){
 if(reachable78[i])return;
 reachable78[i]=1;State77 *s=state[i];int used[N]={0},id[N],nt=0;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];if(a.type==CERT)used[a.ref]=1;
  if(a.type==CHILD)keep78(a.ref);
 }
 for(int j=0;j<s->nt;j++)if(used[j]){id[j]=nt;s->pkt[nt++]=s->pkt[j];}
 for(int j=0;j<s->used;j++)if(s->edge[j].type==CERT)s->edge[j].ref=id[s->edge[j].ref];
 s->nt=nt;
}
int main(int argc,char **argv){
 late78();if(argc==2&&!strcmp(argv[1],"engine"))return engine78();
 CHECK(argc==1);FILE *in=openfile(V78 "_limits_ai.csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,in));
 for(int j=0;j<ntasks;j++){
  int i,l,c,d;char m[6];CHECK(fgets(buf,sizeof buf,in)&&sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5);
  Job73 *t=tasks+j;CHECK(i==j&&l==t->ply&&c==t->cap);t->a.move=pt77(m);t->a.mate=d;
  CHECK(t->a.move<N&&free_at(&t->b,t->a.move));
 }
 done(in);vcf_limit=1024;nextid=last78+1;DWORD start=GetTickCount();pool(12,reduce78);
 int replaced=0,shorter=0;FILE *out=openfile(V78 "_r6_changes.csv","wb");
 fputs("parent,white_stored,old_black,new_black,previous_total,tighter_cap,old_type,new_type\n",out);
 for(int j=0;j<ntasks;j++){
  Task77 *p=work+j;Branch78 *b=solution[j];if(!b&&!p->solved)continue;
  int i=startid[j],m=chosen78[j];State77 *s=state[i];Answer *a=s->edge+startslot[j];int orig=a->b,type=a->type;
  a->tr=0;a->b=m;a->limit=smaller(tasks[j].cap,binding(i,a->w,m));
  if(b){a->type=CHILD;a->ref=assign78(b);}
  else if(p->solved==tasks[j].ply+1){a->type=DONE5;a->ref=0;}
  else{CHECK(s->nt<N);a->type=CERT;a->ref=s->nt++;s->pkt[a->ref]=p->pack;}
  fprintf(out,"%d,%s,%s,%s,%d,%d,%d,%d\n",i,coord[a->w],coord[orig],coord[m],oldval[j],a->limit,type,a->type);replaced++;shorter+=!!oldval[j];
 }
 done(out);keep78(0);int dropped=0;
 for(int i=0;i<nextid;i++)if(state[i]&&!reachable78[i]){state[i]=NULL;dropped++;}
 save77(V78 "_r6.proof");
 printf("replaced %d, shortened %d, unused %d, seconds %.3f\n",replaced,shorter,dropped,(GetTickCount()-start)/1000.);return 0;
}
