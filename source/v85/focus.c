#include "base.h"
#include "../v84/cores.h"
#undef CHECK
#define CHECK(x) do{if(!(x)){printf("error at %d %s\n",__LINE__,#x);exit(2);}}while(0)
typedef struct {int m,d,best,spent,score,query;} Result84;
static Result84 results[MAX84];
static Engine procs84[40];
static int initial84;
static int jobs84[MAX84],jobn84,limit84,mode84;
static volatile LONG ok84;
static int fixed85[MAX84],ban85[MAX84][4],reuse85[MAX84];
static int invalid85(int k,int m){
 if(fixed85[k]&&fixed85[k]!=m+1)return 1;
 for(int j=0;j<4;j++)if(ban85[k][j]==m+1)return 1;
 return 0;
}
static int seen85[COUNT83],again85[MAX84];
static void descend85(int i){
 if(seen85[i])return;seen85[i]=1;
 for(int w=0;w<N;w++){
  if(used84[i][w])again85[used84[i][w]]=1;
  if(old84[i][w]>=0)descend85(link84[i][w]);
 }
}
static void plan85(void){
 FILE *f=openfile(DIR84 "plan.csv","r");char s[300];CHECK(fgets(s,sizeof s,f));
 while(fgets(s,sizeof s,f)){
  int k,i,m,d,y,c,a[4];
  CHECK(sscanf(s,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&k,&i,&m,&d,&y,&c,a,a+1,a+2,a+3)==10);
  CHECK(k>0&&k<=count84);Slot84 *u=slots84+k;
  for(int j=0;j<4;j++)if(a[j]<N)ban85[k][j]=a[j]+1;
  if(y<N){CHECK(!i&&y==hint84[k]&&c==31&&c<=u->cap);fixed85[k]=y+1;u->cap=c;}
  CHECK(u->cap==c);
  if(i){
   CHECK(d>u->ply&&d<=33&&d%2&&m<N&&free_at(&u->b,m)&&!invalid85(k,m));
   if(!again85[k]){results[k].m=m;results[k].d=d;reuse85[k]=1;}else if(kind84[k]!=1){hint84[k]=m;kind84[k]=2;}
  }
 }
 done(f);
}
static void load84(void){
 FILE *f=openfile(DIR84 "candidates.csv","r");char line[256];CHECK(fgets(line,sizeof line,f));
 for(int k=1;k<=count84;k++){
  Slot84 *a=slots84+k;int u,i,w,t,c,y,z;
  CHECK(fgets(line,sizeof line,f)&&sscanf(line,"%d,%d,%d,%d,%d,%d,%d",&u,&i,&w,&t,&c,&y,&z)==7);
  CHECK(k==u&&i==a->id&&w==a->w&&t==a->t&&c==a->cap);
  CHECK(y==NONE||(y>=0&&y<N&&free_at(&a->b,y)));
  hint84[k]=y;kind84[k]=z;
 }
 CHECK(!fgets(line,sizeof line,f));done(f);
}
static void sync84(Engine *e){
 char buf[8192];fputs("ABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int ask84(Engine *e,int id,int m84,int cap,int budget,int *reply){
 Slot84 *a=slots84+id;Board b=a->b;int ply=a->ply;
 if(m84<N){put(&b,0,m84);ply++;CHECK(!five(&b,0,m84));}
 DWORD begin=GetTickCount();char ev[32]="NA",pv[2048]="";int depth=0,m=NONE;
 int attempt=0;
 again84: Sleep(1); sync84(e);depth=0;m=NONE;strcpy(ev,"NA");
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
    if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){if(++attempt<=3){fputs("STOP\n",e->in);CHECK(!fflush(e->in));Sleep(30);e->budget=0;goto again84;}printf("engine error id=%d %s\n",id,buf);exit(2);}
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
 EnterCriticalSection(&lock83);
 fprintf(log83,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%lu,%d\n",id,m84,ply,cap,budget,ev,total,m,first,GetTickCount()-begin,depth);
 if(!(++finished%256))CHECK(!fflush(log83));LeaveCriticalSection(&lock83);
 return total;
}
static void accept84(int id,int m,int d){
 Result84 *r=results+id;
 if(!invalid85(id,m)&&d&&(!r->d||d<r->d)){r->d=d;r->m=m;}
}
static unsigned __stdcall work84(void *arg){
 Engine *e=procs84+(intptr_t)arg;
 for(;;){
  int ix=InterlockedIncrement(&cur);if(ix>=jobn84)break;int k=jobs84[ix];Slot84 *a=slots84+k;
  int cap=mode84>=2?33:a->cap,m=mode84==3&&results[k].best?results[k].best-1:hint84[k],d=0;
  if(fixed85[k])m=fixed85[k]-1;
  if((fixed85[k]||mode84==3||(!mode84&&kind84[k]!=4&&(initial84||kind84[k]!=1)))&&m<N&&!five(&a->b,0,m)){
   d=ask84(e,k,m,cap,budget,NULL);accept84(k,m,d);
  }else{
   int before=ask84(e,k,NONE,cap,budget,&m);CHECK(m<N&&free_at(&a->b,m));
   if(five(&a->b,0,m)){
    if(before==a->ply+1)d=before;
   }else if(!invalid85(k,m))d=ask84(e,k,m,cap,budget,NULL);
   accept84(k,m,d);
   if(!d&&mode84==1&&results[k].d==0&&budget>=18000&&budget<=100000&&hint84[k]<N&&hint84[k]!=m&&!five(&a->b,0,hint84[k])){
    int y=hint84[k];d=ask84(e,k,y,cap,budget,NULL);accept84(k,y,d);
   }
  }
  if(d)InterlockedIncrement(&ok84);
 }
 return 0;
}
static int stage84(int nt,int maxjobs){
 int fresh=0;char s[512];
 for(int log=0;log<=!initial84;log++){
 FILE *f=fopen(log?DIR84 "focus_deep.csv":DIR84 "focus.csv","r");if(log||initial84)fresh=f==NULL;else CHECK(f);
 if(f){
  CHECK(fgets(s,sizeof s,f));
  while(fgets(s,sizeof s,f)){
   CHECK(strchr(s,10));
   int k,m,p,c,b,d,play,first;char ev[32];
   CHECK(sscanf(s,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&play,&first)==9);
   CHECK(k>0&&k<=count84);Slot84 *a=slots84+k;Result84 *r=results+k;
   CHECK((m==NONE||free_at(&a->b,m))&&p==a->ply+(m!=NONE)&&(c==33||c==a->cap));
   if(d){
    CHECK(first==play&&d<=c&&d>p&&d%2&&ev[0]==(m==NONE?'+':'-')&&ev[1]=='M'&&number76(ev+2,32)+p==d);
    if(m!=NONE)accept84(k,m,d);
    else if(d==p+1&&five(&a->b,0,play))accept84(k,play,d);
   }
   if(m!=NONE&&c==33&&b>=r->score){r->score=b;r->best=m+1;}
   if(m!=NONE||d==p+1)r->query++;if((m!=NONE||d==p+1)&&c==(mode84>=2?33:a->cap)&&b>r->spent)r->spent=b;
  }done(f);
 }}
 for(int k=1;k<=count84&&jobn84<maxjobs;k++){
  Result84 *r=results+k;int cap=mode84>=2?33:slots84[k].cap;
  if(again85[k]&&!reuse85[k]&&(initial84||r->query||r->spent==0)&&kind84[k]!=5&&(!r->d||r->d>cap)&&r->spent<budget)jobs84[jobn84++]=k;
 }
 printf("mode=%d nodes=%d jobs=%d\n",mode84,budget,jobn84);if(!jobn84)return 0;
 log83=openfile(initial84?DIR84 "focus.csv":DIR84 "focus_deep.csv","ab");if(fresh)fputs("task,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log83);
 InitializeCriticalSection(&lock83);cur=-1;finished=0;DWORD start=GetTickCount();if(nt>jobn84)nt=jobn84;
 hard=budget>=60000000;group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++){
  Engine *e=procs84+j;launch(e);prefer_rapfi84(e->process,j,nt);fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",budget);CHECK(!fflush(e->in));
 }
 HANDLE th[40];for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,work84,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 int next=25000;
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,20);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);
  if(cur>=next){printf("done %ld ok=%ld wall=%.2f\n",cur,ok84,(GetTickCount()-start)/1000.);next+=25000;}
  for(int j=0;j<nt;j++){
   Engine *e=procs84+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD z;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&z,NULL));}
  }
 }
 done(log83);CloseHandle(group);
 printf("success=%ld queries=%ld elapsed=%.2f\n",ok84,finished,(GetTickCount()-start)/1000.);return 0;
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);enumerate84();
 if(argc==2&&!strcmp(argv[1],"prepare")){prepare84();return 0;}
 if(argc!=4&&argc!=5){puts("fill85 prepare | fill85 initial|retry|cap|33|post33 nodes workers [count]");return 2;}
 load84();for(int w=0;w<N;w++)if(used84[1977][w])again85[used84[1977][w]]=1;
 CHECK(rows83[1977].ply==3&&rows83[1977].cap==31&&!strcmp(rows83[1977].stones,"g7h8/h7"));plan85();initial84=!strcmp(argv[1],"initial");
 mode84=initial84||!strcmp(argv[1],"retry")?0:!strcmp(argv[1],"cap")?1:!strcmp(argv[1],"33")?2:!strcmp(argv[1],"post33")?3:-1;
 CHECK(mode84>=0);budget=number76(argv[2],2000000000);int nt=number76(argv[3],40);CHECK(nt&&budget);
 return stage84(nt,argc==5?number76(argv[4],MAX84):MAX84);
}
