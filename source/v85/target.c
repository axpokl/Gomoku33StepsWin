/* Windows / MinGW. Reuse the existing Rapfi process and board helpers. */
#define main layers73_unused
#include "../v73/layers.c"
#undef main
#include "../v84/cores.h"
#define MAP75 "map/v74/wl_v74_h8_33_mono_fast_few_sym_same_v75"
static Board pos76;
static int ply76,limit76,history76[N],id76=-1;
static int number76(const char *s,int high){
 char *e;long v=strtol(s,&e,10);
 if(e==s||*e||v<0||v>high){fprintf(stderr,"Invalid number: %s\n",s);exit(2);}
 return (int)v;
}
static void usage76(void){
 puts("rapfi76.exe --moves \"h8 e5 i9 f3 i8 c5\" --target 17 [--rounds 6] [--nodes 12000]");
 puts("rapfi76.exe --id 341 [--white c5] [--target 17] [--from 33]");
 puts("rapfi76.exe --id 3883 --before-black [--rounds 0]");
 puts("Total plies, black win. --from starts a wider exploratory search.");
 puts("Rounds=0: keep trying until the target or Ctrl+C. Exit 0=hit, 1=unknown, 2=error.");
}
static int token76(const char **s){
 const char *p=*s;int x=tolower((unsigned char)*p)-'a';CHECK(x>=0&&x<15);p++;
 CHECK(isdigit((unsigned char)*p));int y=*p++-'0';if(isdigit((unsigned char)*p))y=y*10+*p++-'0';
 CHECK(y>0&&y<=15);*s=p;return x+15*(y-1);
}
static void append76(int m){
 CHECK(ply76<N&&m>=0&&m<N&&free_at(&pos76,m));
 int c=ply76&1;put(&pos76,c,m);history76[ply76++]=m;
 if(five(&pos76,c,m)){fprintf(stderr,"Position already ended at ply %d.\n",ply76);exit(2);}
}
static void path76(const char *s){
 while(*s){
  if(isspace((unsigned char)*s)||*s==','){s++;continue;}
  append76(token76(&s));
 }
}
static int fields76(char *s,char **r){
 int count=0;while(s&&count<24){r[count++]=s;char *p=strchr(s,',');if(!p)break;*p=0;s=p+1;}
 return count;
}
static void load76(int id,int before,int level){
 CHECK(level<=2);
 const char *suffix=id<2747?".csv":id<2747+22950?"_fill.csv":"_fill_e1.csv";
 /* The first exception ID is stable. Check both files if a regenerated
    book has a different first-generation length. */
 char line[2048],*r[24];int found=0;
 for(int attempt=0;attempt<(id<2747?1:2)&&!found;attempt++){
  if(attempt)suffix=!strcmp(suffix,"_fill.csv")?"_fill_e1.csv":"_fill.csv";
  FILE *f=file(MAP75,suffix,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   if(atoi(line)==id){found=1;break;}if(atoi(line)>id)break;
  }
  done(f);
 }
 if(!found){fprintf(stderr,"No such v75 ID: %d\n",id);exit(2);}
 int cnt=fields76(line,r);CHECK(cnt>=8);
 if(id<2747){
  CHECK(!before);const char *b=r[3],*w=r[4];
  while(*b){append76(token76(&b));if(*w)append76(token76(&w));}
  CHECK(!*w&&ply76==atoi(r[2]));limit76=atoi(r[5]);
 }else{
  int parent=atoi(r[1]);CHECK(parent<id);load76(parent,0,level+1);
  CHECK(ply76%2&&atoi(r[5])==limit76);const char *w=r[2];append76(token76(&w));CHECK(!*w);
  if(!before){
   const char *b=r[3];append76(token76(&b));CHECK(!*b&&ply76==atoi(r[4]));
   if(cnt>=17&&atoi(r[6])>=0){
    FILE *f=openfile(MAP75 ".csv","r");char x[2048],*y[24];CHECK(fgets(x,sizeof x,f));
    int childid=atoi(r[6]);do{CHECK(fgets(x,sizeof x,f));}while(atoi(x)!=childid);
    CHECK(fields76(x,y)>=6&&atoi(y[5])<=limit76);limit76=atoi(y[5]);done(f);
   }
  }
 }
}
typedef struct {int bound,move,depth;char pv[1024];} Best76;
static int black76(const char *s){
 if(!s||s[0]!=(ply76%2?'-':'+')||s[1]!='M')return 0;
 char *end;long d=strtol(s+2,&end,10);
 if(*end||d<1||d>N-ply76||!((d+ply76)&1))return 0;
 return (int)d+ply76;
}
static void sync76(Engine *e){
 Sleep(10);fputs("STOP\nABOUT\n",e->in);CHECK(!fflush(e->in));
 char line[8192];do{CHECK(fgets(line,sizeof line,e->out));}while(!strstr(line,"name="));
}
static Best76 iterate76(Engine *e,int ceiling,int nodes,int round){
 sync76(e);
 fprintf(e->in,"INFO max_moves %d\nINFO max_node %d\nINFO time_left 50000000\nBOARD\n",ceiling,nodes);
 for(int i=0;i<ply76;i++){
  int m=history76[i];fprintf(e->in,"%d,%d,%d\n",m%15,m/15,(i&1)==(ply76&1)?1:2);
 }
 fputs("DONE\n",e->in);CHECK(!fflush(e->in));
 char buf[8192],score[32]="NA",pv[1024]="";int depth=0,best=INT_MAX,first=NONE,move=NONE;
 DWORD begin=GetTickCount();
 printf("ROUND %d max_moves=%d max_node=%d\n",round,ceiling,nodes);
 for(;;){
  CHECK(fgets(buf,sizeof buf,e->out));buf[strcspn(buf,"\r\n")]=0;
  if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){fprintf(stderr,"%s\n",buf);exit(2);}
  int x,y,dep;
  if(sscanf(buf,"%d,%d",&x,&y)==2){
   CHECK(x>=0&&x<15&&y>=0&&y<15);move=x+15*y;CHECK(free_at(&pos76,move));break;
  }
  if(sscanf(buf,"MESSAGE depth %d",&dep)!=1)continue;
  char *v=strstr(buf," ev "),*path=strstr(buf," pv ");
  if(!v||sscanf(v+4,"%31s",score)!=1)continue;
  depth=dep;first=NONE;pv[0]=0;
  if(path){
   snprintf(pv,sizeof pv,"%s",path+4);
   const char *s=pv;if(tolower((unsigned char)*s)>='a'&&tolower((unsigned char)*s)<='o'&&isdigit((unsigned char)s[1]))first=token76(&s);
  }
  int d=black76(score);
  if(d&&d<=ceiling&&d<best&&first<N&&free_at(&pos76,first)){
   best=d;printf("  CANDIDATE depth=%d ev=%s total=%d move=%s pv=%s\n",depth,score,d,coord[first],pv);
  }
 }
 int d=black76(score);
 if(d>ceiling||first!=move)d=0;
 if(d==ply76+1&&!five(&pos76,0,move))d=0;
 printf("  FINAL depth=%d ev=%s move=%s black_total=%d ms=%lu\n",depth,score,coord[move],d,GetTickCount()-begin);
 Best76 result={d,move,depth,{0}};strcpy(result.pv,pv);return result;
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();int target=0,from=0,rounds=6,nodes=12000,before=0;
 const char *path=NULL,*white=NULL;
 if(argc<2||!strcmp(argv[1],"--help")){usage76();return argc<2?2:0;}
 for(int i=1;i<argc;i++){
  const char *arg=argv[i];if(!strcmp(arg,"--before-black")){before=1;continue;}
  if(++i>=argc){usage76();return 2;}
  if(!strcmp(arg,"--id"))id76=number76(argv[i],10000000);
  else if(!strcmp(arg,"--moves"))path=argv[i];
  else if(!strcmp(arg,"--white"))white=argv[i];
  else if(!strcmp(arg,"--target"))target=number76(argv[i],33);
  else if(!strcmp(arg,"--from"))from=number76(argv[i],N);
  else if(!strcmp(arg,"--nodes"))nodes=number76(argv[i],2000000000);
  else if(!strcmp(arg,"--rounds"))rounds=number76(argv[i],1000000);
  else{usage76();return 2;}
 }
 CHECK((id76>=0)!=!!path&&nodes>0);
 if(path){CHECK(!before);path76(path);limit76=33;}else load76(id76,before,0);
 if(white){CHECK(ply76%2);const char *s=white;append76(token76(&s));CHECK(!*s);}
 if(!target)target=limit76;
 if(target>limit76||target<=ply76||!ply76||target<1||(from&&from<target)){
  fprintf(stderr,"Require ply < target <= original cap %d and from >= target.\n",limit76);return 2;
 }
 int ceiling=from?from:target;Best76 best={0};
 printf("POSITION ply=%d turn=%s target=%d remaining=%d\n",ply76,ply76%2?"white":"black",target,target-ply76);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 hard=1;Engine e={0};launch(&e);prefer_rapfi84(e.process,0,1);
 for(int r=1;!rounds||r<=rounds;r++){
  Best76 now=iterate76(&e,ceiling,nodes,r);
  if(now.bound&&(!best.bound||now.bound<best.bound)){
   best=now;printf("BEST total=%d %s_move=%s pv=%s\n",best.bound,ply76%2?"white":"black",coord[best.move],best.pv);
  }
  if(best.bound&&best.bound<=target)break;
  if(ceiling>target)ceiling=now.bound&&now.bound-2>target?now.bound-2:target;
  nodes=nodes<=500000000?nodes*4:2000000000;
 }
 fputs("END\n",e.in);fclose(e.in);WaitForSingleObject(e.process,3000);CloseHandle(group);CloseHandle(e.process);fclose(e.out);
 int hit=best.bound&&best.bound<=target;
 printf("%s target=%d best_total=%d (Rapfi only)\n",hit?"HIT":"UNKNOWN",target,best.bound);
 return hit?0:1;
}
