/* v86 fixed black positions only. No edge generation or candidate import. */
#define main old76
#include "../v73/layers.c"
#undef main
#include "../v84/cores.h"
static int number76(const char *s,int high){
 char *e;long v=strtol(s,&e,10);CHECK(*s&&!*e&&v>=0&&v<=high);return (int)v;
}
static int token76(const char **s){
 const char *p=*s;int x=tolower((unsigned char)*p++)-'a';CHECK(x>=0&&x<15&&isdigit((unsigned char)*p));
 int y=*p++-'0';if(isdigit((unsigned char)*p))y=y*10+*p++-'0';
 CHECK(y>0&&y<=15);*s=p;return x+15*(y-1);
}
static int fields76(char *s,char **r){
 int count=0;while(s&&count<24){r[count++]=s;char *p=strchr(s,',');if(!p)break;*p=0;s=p+1;}
 return count;
}
#define COUNT83 6554
#define INPUT83 "map/v86/source/wl_v74_fix2_h8_33_mono_fast_few_sym_same.csv"
#define OUT83 "map/v86/"
typedef struct { Board b;int ply,cap,best,spent; char stones[180]; } Row83;
static Row83 rows83[COUNT83];
static int ids[COUNT83],n83,mode83,long83,capmode,lo83,hi83;
static FILE *log83;
static CRITICAL_SECTION lock83;
static void load83(void){
 FILE *f=openfile(INPUT83,"r");char s[65536],*r[24];CHECK(fgets(s,sizeof s,f));
 for(int id=0;id<COUNT83;id++){
  CHECK(fgets(s,sizeof s,f)&&fields76(s,r)>=10&&atoi(r[0])==id);
  Row83 *u=rows83+id;u->ply=atoi(r[2]);u->cap=atoi(r[6]);
  CHECK(u->ply%2&&u->ply>0&&u->ply<u->cap&&u->cap<=33&&u->cap%2);
  CHECK(strlen(r[3])+strlen(r[4])<150);sprintf(u->stones,"%s/%s",r[3],r[4]);
  const char *p[2]={r[3],r[4]};
  for(int i=0;i<u->ply;i++){
   int c=i&1,m=token76(&p[c]);CHECK(free_at(&u->b,m));put(&u->b,c,m);CHECK(!five(&u->b,c,m));
  }
  CHECK(!*p[0]&&!*p[1]&&has(&u->b,0,112));
 }
 CHECK(!fgets(s,sizeof s,f));done(f);
}
static void sync83(Engine *e){
 Sleep(5);fputs("STOP\nABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);char buf[8192];
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int target86[COUNT83];
static unsigned __stdcall run83(void *arg){
 Engine *e=engines+(intptr_t)arg;
 Search *q=mode83?workspace():NULL;
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=n83)break;
  int id=ids[k];Row83 *u=rows83+id;int cap=target86[id];
  ULONGLONG start=GetTickCount();int total=0,depth=0,m=NONE,align=0;
  char ev[32]="NA",pv[2048]="";
  if(mode83){
   total=prove(q,&u->b,u->ply,cap,budget,NULL);
   strcpy(ev,total?(q->vct?"VCT":"VCF"):"UNKNOWN");align=!!total;
  }else{
   sync83(e);
   fprintf(e->in,"INFO max_moves %d\nINFO max_node %d\nINFO time_left 50000000\nBOARD\n",cap,budget);
   int ix[2]={0,0};
   for(int j=0;j<u->ply;j++){
    int c=j&1;while(ix[c]<N&&!has(&u->b,c,ix[c]))ix[c]++;
    int a=ix[c]++;CHECK(a<N);fprintf(e->in,"%d,%d,%d\n",a%15,a/15,c?1:2);
   }
   fputs("DONE\n",e->in);CHECK(!fflush(e->in));
   char buf[8192];int first=NONE;
   for(;;){
    CHECK(fgets(buf,sizeof buf,e->out));buf[strcspn(buf,"\r\n")]=0;
    if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){fprintf(stderr,"id=%d %s\n",id,buf);exit(2);}
    int x,y,dep;
    if(sscanf(buf,"%d,%d",&x,&y)==2){CHECK(x>=0&&x<15&&y>=0&&y<15);m=x+15*y;CHECK(free_at(&u->b,m));break;}
    if(sscanf(buf,"MESSAGE depth %d",&dep)!=1)continue;
    char *v=strstr(buf," ev "),*path=strstr(buf," pv ");
    first=NONE;pv[0]=0;strcpy(ev,"NA");depth=dep;
    if(v)CHECK(sscanf(v+4,"%31s",ev)==1);
    if(path){
     CHECK(strlen(path+4)<sizeof pv&&!strchr(path+4,','));strcpy(pv,path+4);
     const char *s=pv;if(isalpha((unsigned char)s[0])&&isdigit((unsigned char)s[1]))first=token76(&s);
    }
   }
   align=first==m;
   if(!strncmp(ev,"-M",2)&&align){
    char *end;long d=strtol(ev+2,&end,10);
    if(!*end&&d>=2&&!(d%2)&&d+u->ply<=cap)total=d+u->ply;
   }
  }
  EnterCriticalSection(&lock83);
  fprintf(log83,"%d,%d,%d,%s,%d,%d,%s,%d,%lu,%d,%s,%d,%s\n",id,u->ply,u->cap,u->stones,cap,budget,ev,total,(unsigned long)(GetTickCount()-start),depth,m<N?coord[m]:"",align,pv);
  CHECK(!fflush(log83));finished++;
  if(total&&(!u->best||total<u->best))u->best=total;
  LeaveCriticalSection(&lock83);
 }
 if(q)release(q);return 0;
}
#include "../v83/certificate.h"
int main(int argc,char **argv){
 if(argc==2&&(!strcmp(argv[1],"certify")||!strcmp(argv[1],"check"))){
  init();init_lines();load83();return cert83(!strcmp(argv[1],"check"));
 }
 if(argc<5||argc>7){puts("check86 rapfi|vct|deep budget threads 33|cap [first_id last_id]");return 2;}
 setbuf(stdout,NULL);init();init_lines();load83();InitializeCriticalSection(&lock83);
 mode83=!strcmp(argv[1],"vct");long83=!strcmp(argv[1],"deep");CHECK(long83||mode83||!strcmp(argv[1],"rapfi"));
 budget=number76(argv[2],2000000000);int nt=number76(argv[3],16);CHECK(nt&&budget);
 capmode=!strcmp(argv[4],"cap");CHECK(capmode||!strcmp(argv[4],"33"));
 lo83=argc>5?number76(argv[5],COUNT83-1):0;hi83=argc>6?number76(argv[6],COUNT83-1):COUNT83-1;
 const char *name=long83?OUT83 "deep.csv":mode83?OUT83 "vct.csv":OUT83 "rapfi.csv";
 CHECK(!mode83&&capmode);
 int wanted[COUNT83]={0};
 FILE *fp=openfile(OUT83 "jobs.csv","r");if(getenv("RECHECK86")){done(fp);fp=openfile(getenv("RELAX86")?OUT83 "closer.csv":OUT83 "again.csv","r");}int jid,limit;char ln[256];CHECK(fgets(ln,sizeof ln,fp));
 while(fgets(ln,sizeof ln,fp)){
  CHECK(sscanf(ln,"%d,%d",&jid,&limit)==2&&jid>0&&jid<COUNT83&&!wanted[jid]&&limit%2&&limit>rows83[jid].ply&&limit<=33);
  wanted[jid]=1;target86[jid]=limit;
 }
 CHECK(feof(fp));done(fp);
 int fresh=1;
 for(int file=!mode83;file>=0;file--){
 FILE *f=fopen(file?(long83?OUT83 "rapfi.csv":OUT83 "deep.csv"):name,"r");if(!file)fresh=f==NULL;
 if(f){
  char s[4096],*r[24];CHECK(fgets(s,sizeof s,f));
  while(fgets(s,sizeof s,f)){
   CHECK(fields76(s,r)==13);int id=number76(r[0],COUNT83-1);Row83 *u=rows83+id;
   CHECK(atoi(r[1])==u->ply&&atoi(r[2])==u->cap&&!strcmp(r[3],u->stones));
   int d=number76(r[7],33);
   if(d){
    CHECK(d>u->ply&&d%2&&d<=atoi(r[4])&&atoi(r[11])==1);
    if(!mode83){
     const char *pv=r[12];CHECK(!strncmp(r[6],"-M",2)&&number76(r[6]+2,32)+u->ply==d);
     int move=point(r[10]);CHECK(move<N&&free_at(&u->b,move)&&token76(&pv)==move);
    }else CHECK(!strcmp(r[6],"VCF")||!strcmp(r[6],"VCT"));
    if(!u->best||d<u->best)u->best=d;
   }
   if(atoi(r[4])==target86[id]&&atoi(r[5])>u->spent)u->spent=atoi(r[5]);
  }done(f);
 }}
 for(int i=lo83;i<=hi83;i++){
  Row83 *u=rows83+i;
  if(!mode83&&!wanted[i])continue;
  if((!u->best||u->best>target86[i])&&u->spent<budget)ids[n83++]=i;
 }
 printf("%s %s budget=%d jobs=%d\n",argv[1],argv[4],budget,n83);if(!n83)return 0;
 log83=openfile(name,"ab");
 if(fresh)fputs("id,ply,cap,stones,target,budget,score,total,ms,depth,white,aligned,pv\n",log83);
 cur=-1;finished=0;DWORD start=GetTickCount();if(nt>n83)nt=n83;
 if(!mode83){
  hard=long83;group=CreateJobObjectA(NULL,NULL);CHECK(group);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
  for(int j=0;j<nt;j++){
   launch(engines+j);prefer_rapfi84(engines[j].process,j,nt);
   if(long83&&budget>400000000){
    fputs("INFO max_memory 268435456\nINFO thread_num 4\nINFO timeout_turn 300000\n",engines[j].in);CHECK(!fflush(engines[j].in));
   }
  }
 }else vcf_limit=5000;
 HANDLE th[16];for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,run83,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);
  if(!mode83)for(int j=0;j<nt;j++){
   Engine *e=engines+j;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD z;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&z,NULL));}
  }
 }
 CHECK(finished==n83);done(log83);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);if(!mode83){fputs("END\n",engines[j].in);fclose(engines[j].in);}}
 if(!mode83)CloseHandle(group);
 int all=0,strict=0;for(int i=0;i<COUNT83;i++){all+=!!rows83[i].best;strict+=rows83[i].best&&rows83[i].best<=rows83[i].cap;}
 printf("33=%d cap=%d wall=%.3f\n",all,strict,(GetTickCount()-start)/1000.);return 0;
}
