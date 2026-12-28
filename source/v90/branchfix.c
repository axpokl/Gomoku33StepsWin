#include "repair_graph.h"
typedef struct {int p,w,t,d;} RefUp;
typedef struct {Board b;int node,cap,ply,old,blocked,n;RefUp ref[512];int m,d,kind,us,tree,work;} Up;
static Up u[32];static int un;
static U *patched,*explicitEdge;
static void inputUp(void){
 char line[65536],*v[24];FILE *f=openfile(D90 "variant/pending.csv","r");CHECK(fgets(line,sizeof line,f));
 patched=calloc((size_t)p89*N,1);explicitEdge=calloc((size_t)p89*N,1);CHECK(patched&&explicitEdge);
 FILE *patch=openfile(D90 "variant/replacements.csv","r");CHECK(fgets(line,sizeof line,patch));
 while(fgets(line,sizeof line,patch)){CHECK(split89(line,v)==9);int i=atoi(v[0])?extMap[atoi(v[1])]-1:atoi(v[1]);int w=point(v[2]);patched[(size_t)i*N+w]=1;}done(patch);
 FILE *old=openfile(SRC89 "wl_v87_reselected.csv","r");CHECK(fgets(line,sizeof line,old));
 for(int i=0;i<BASE_COUNT;i++){CHECK(fgets(line,sizeof line,old)&&split89(line,v)==13);const char *s=v[12];while(*s){int w=token76(&s);explicitEdge[(size_t)i*N+w]=1;char *p=strchr(s,' ');if(!p)break;s=p+1;}}done(old);
 int target[32],num=0;
 while(fgets(line,sizeof line,f)){CHECK(split89(line,v)==8);int node=atoi(v[2]);CHECK(node>=1&&node<=n89&&num<32);target[num++]=node;}
 done(f);
 for(int z=0;z<num;z++){
  GraphNode *n=nodes89+target[z];GraphParent *p=parents89+n->sample;
  if(patched[(size_t)n->sample*N+n->w])continue;
  Board b=p->board;put(&b,1,n->w);int t;b=canonical(b,&t);int j;
  for(j=0;j<un;j++)if(same(&u[j].b,&b))break;
  if(j==un){CHECK(un<32);Up *a=u+un++;a->b=b;a->node=target[z];a->cap=n->required;a->ply=p->ply+1;a->old=rot[t][n->b];}
 }
 for(int i=0;i<un;i++){
  Up *a=u+i;
  for(int w=0;w<N;w++)if(has(&a->b,1,w)){
   Board pre=a->b;pre.a[1][w>>6]^=(Q)1<<(w&63);int t;Board can=canonical(pre,&t);int k=findNode(can,0);if(!k)continue;GraphNode *n=nodes89+k;
   if(n->need&&(!n->kind||n->us>100000)&&!n->terminal)a->blocked=1;
   if(!n->parent)continue;int pi=n->parent-1;GraphParent *p=parents89+pi;
   for(int s=0;s<8;s++){
    Board x=turn(&pre,s);if(!same(&x,&p->board))continue;
    int v=rot[s][w];CHECK(p->limit[v]);if(rot[inv[s]][p->move[v]]!=a->old)continue;
    int seen=0;for(int j=0;j<a->n;j++)if(a->ref[j].p==pi&&a->ref[j].w==v)seen=1;if(seen)continue;
    if(patched[(size_t)pi*N+v]||explicitEdge[(size_t)pi*N+v])a->blocked=1;
    CHECK(a->n<512);a->ref[a->n++]=(RefUp){pi,v,s,p->limit[v]};if(p->limit[v]<a->cap)a->cap=p->limit[v];
   }
  }
  printf("up node=%d refs=%d cap=%d blocked=%d ply=%d\n",a->node,a->n,a->cap,a->blocked,a->ply);
 }
}

#include <io.h>
#include <fcntl.h>
typedef struct {int ply,mate,move,depth,limit,ms; char ev[24];} Analysis;
typedef struct {Board b;int k,id,w,ply,cap;Analysis a;} Job73;
static Job73 tasks[200000];
static int budget,ntasks;
static HANDLE group;
static int hard;
typedef struct {FILE *in,*out;HANDLE process;int budget;volatile LONG waiting;HANDLE pipe;} Engine;
static Engine engines[21];

static void launch(Engine *e){
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE ri,wi,ro,wo;
 CHECK(CreatePipe(&ri,&wi,&sa,0)&&SetHandleInformation(wi,HANDLE_FLAG_INHERIT,0));
 CHECK(CreatePipe(&ro,&wo,&sa,0)&&SetHandleInformation(ro,HANDLE_FLAG_INHERIT,0));
 STARTUPINFOA si={0};si.cb=sizeof si;si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=ri;si.hStdOutput=wo;si.hStdError=wo;
 PROCESS_INFORMATION pi;char cmd[]="pbrain-rapfi-windows-avx2.exe";
 CHECK(CreateProcessA("AI\\Rapfi\\pbrain-rapfi-windows-avx2.exe",cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,"AI\\Rapfi",&si,&pi));
 CHECK(AssignProcessToJobObject(group,pi.hProcess));
 CloseHandle(ri);CloseHandle(wo);CloseHandle(pi.hThread);e->process=pi.hProcess;
 e->pipe=wi;
 e->in=_fdopen(_open_osfhandle((intptr_t)wi,_O_WRONLY|_O_BINARY),"wb");
 e->out=_fdopen(_open_osfhandle((intptr_t)ro,_O_RDONLY|_O_BINARY),"rb");CHECK(e->in&&e->out);
 fprintf(e->in,"START 15\nINFO rule 0\nINFO timeout_turn %d\nINFO thread_num %d\n",hard?600000:120000,hard?2:1);fflush(e->in);
 char line[8192];do{CHECK(fgets(line,sizeof line,e->out)&&strncmp(line,"ERROR",5));}while(strncmp(line,"OK",2));
}


static void sync84(Engine *e){
 char buf[8192];fputs("ABOUT\n",e->in);CHECK(!fflush(e->in));
 InterlockedExchange(&e->waiting,1);
 do{CHECK(fgets(buf,sizeof buf,e->out));}while(!strstr(buf,"name="));
 InterlockedExchange(&e->waiting,0);
}
static int ask84(Engine *e,int id,Board b,int ply,int m84,int cap,int budget,int *reply,FILE *log,int orientation){
 if(m84<N){put(&b,0,m84);ply++;CHECK(!five(&b,0,m84));}
 
 b=turn(&b,orientation);
 DWORD begin=GetTickCount();char ev[32]="NA",pv[2048]="";int depth=0,m=NONE;
 int attempt=0;
 again84: sync84(e);depth=0;m=NONE;strcpy(ev,"NA");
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
    if(!strncmp(buf,"ERROR",5)||!strncmp(buf,"UNKNOWN",7)){if(++attempt<=8){fputs("STOP\n",e->in);CHECK(!fflush(e->in));Sleep(30);e->budget=0;goto again84;}printf("engine error id=%d %s\n",id,buf);exit(2);}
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

 m=rot[inv[orientation]][m];if(first<N)first=rot[inv[orientation]][first];
 if(reply)*reply=m;
 fprintf(log,"%d,%d,%d,%d,%d,%s,%d,%d,%d,%lu,%d\n",id,m84,ply,cap,budget,ev,total,m,first,GetTickCount()-begin,depth);
 if(!(InterlockedIncrement(&queries90)%1024))CHECK(!fflush(log));
 return total;
}



typedef struct {Board b;int branch,w,t,lock,m,d,kind,how,source,us,tree,work;} SmallTask;
typedef struct {Board b;int move,task[N];U view[N];int cap,ply,missing,total,def,defCount;} Branch;
static SmallTask branchTasks90[1600];static Branch branch[8];static int nb,ns,upId,smallJobs[1600],jobN,budgetSmall;
static Engine smallEngine[20];static FILE *currentFiles[32];static Result90 alternatives[2000];static int altKeys[2000],altN;
static U *oldM,*oldD,*oldK;
static FILE *smallProof;
static int knownTask(int k,Result90 *r){
 for(int i=0;i<altN;i++)if(altKeys[i]==k){*r=alternatives[i];return !!r->total;}
 int file=(k-1)/TASK_SHARD,offset=(k-1)%TASK_SHARD;
 CHECK(file<32);if(!currentFiles[file]){char fn[128];sprintf(fn,D90 "current_%02d.bin",file+1);currentFiles[file]=openfile(fn,"rb");}
 CHECK(!fseek(currentFiles[file],(long)offset*sizeof(Result90),SEEK_SET)&&fread(r,sizeof(Result90),1,currentFiles[file])==1);return !!r->total;
}
static void lookupData(void){
 oldM=calloc((size_t)p89*N,1);oldD=calloc((size_t)p89*N,1);oldK=calloc((size_t)p89*N,1);CHECK(oldM&&oldD&&oldK);
 FILE *f=openfile(D90 "variant/replacements.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(split89(line,v)==9);int i=atoi(v[0])?extMap[atoi(v[1])]-1:atoi(v[1]),w=point(v[2]);oldM[(size_t)i*N+w]=point(v[4])+1;oldD[(size_t)i*N+w]=atoi(v[6]);oldK[(size_t)i*N+w]=atoi(v[8]);}done(f);
 f=openfile(D90 "variant/accepted_trials.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  int k,old,m,d,b,kind,how,us,work,tree,a,c;CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&k,&old,&m,&d,&b,&kind,&how,&us,&work,&tree,&a,&c)==12&&altN<2000);
  altKeys[altN]=k;alternatives[altN++]=(Result90){us,work,tree,b,m,d,kind,how,0,0};
 }
 done(f);
}
static void lookupSmall(SmallTask *a,int cap){
 int k=find90(&a->b,0,0,0,0);
 if(k){
  Result90 r;
  if(knownTask(k,&r)){
   a->lock=r.move;
   if(r.total<=cap){a->m=r.move;a->d=r.total;a->kind=r.kind<=3?r.kind:4;a->how=1;a->source=k;a->us=r.us;a->tree=r.tree;a->work=r.work;return;}
  }else if(tt90[k].lock<N)a->lock=tt90[k].lock;
 }
 for(int w=0;w<N;w++)if(has(&a->b,1,w)){
  Board pre=a->b;pre.a[1][w>>6]^=(Q)1<<(w&63);int t;Board can=canonical(pre,&t);int id=findNode(can,0);
  if(!id||!nodes89[id].parent)continue;int i=nodes89[id].parent-1;GraphParent *p=parents89+i;
  for(int s=0;s<8;s++){
   Board z=turn(&pre,s);if(!same(&z,&p->board))continue;int v=rot[s][w];size_t ix=(size_t)i*N+v;
   int m=rot[inv[s]][oldM[ix]?oldM[ix]-1:p->move[v]],d=oldD[ix]?oldD[ix]:p->limit[v];
   if(a->lock!=NONE&&a->lock!=m){Board q=a->b;CHECK(equalMove(q,a->b,m,a->lock)>=0);m=a->lock;}
   a->lock=m;
   if(d<=cap&&(!a->d||d<a->d)){a->m=m;a->d=d;a->kind=5;a->how=2;a->source=i*N+v;}
  }
 }
}
static void saveSmallProof(int k,int d,int kind,Trace *tr){
 EnterCriticalSection(&lock83);CHECK(fwrite(&k,4,1,smallProof)==1);U x=d,y=kind;CHECK(fwrite(&x,1,1,smallProof)==1&&fwrite(&y,1,1,smallProof)==1);encode83(smallProof,tr,tr->last);LeaveCriticalSection(&lock83);
}
static int localSmall(Search *q,int k,int m,int cap,int ply,int limit){
 SmallTask *a=branchTasks90+k;Board b=a->b;long long start=ticks();q->deadline=start+hz/10-hz/1000;int d=0;
 if(m<N){
  put(&b,0,m);d=prove(q,&b,ply+1,cap,limit,NULL);
 }else{
  d=prove(q,&b,ply,cap,limit,&m);
 }
 if(!d||m>=N)return 0;Board c=a->b;put(&c,0,m);int kind=five(&c,0,m)?1:q->vct?3:2,tree=kind==1?1:1+tree90(&q->tr,q->tr.last);int us=(int)micro90(start);
 if(us>100000)return 0;CHECK(a->lock==NONE||a->lock==m);
 a->m=m;a->d=d;a->kind=kind;a->how=3;a->us=us;a->tree=tree;a->work=q->used;if(kind>1)saveSmallProof(k,d,kind,&q->tr);return 1;
}
static void buildSmall(void){
 FILE *f=openfile(D90 "upstream_rapfi_candidates.csv","r");char line[200];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  int j,node,m,d,cap;CHECK(sscanf(line,"%d,%d,%d,%d,%d",&j,&node,&m,&d,&cap)==5);if(node!=2083351)continue;
  int z=0;while(z<un&&u[z].node!=node)z++;CHECK(z<un);Up *a=u+z;CHECK(a->cap==cap);upId=z;
  Branch *p=branch+(++nb);CHECK(nb<8);p->b=a->b;put(&p->b,0,m);int t;p->b=canonical(p->b,&t);p->move=m;p->cap=cap;p->ply=a->ply+1;
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));Board c=canonical(b,&t);int k;
   for(k=1;k<=ns;k++)if(branchTasks90[k].branch==nb&&same(&branchTasks90[k].b,&c))break;
   if(k>ns){CHECK(++ns<1600);SmallTask *a=branchTasks90+k;a->b=c;a->branch=nb;a->w=w;a->t=t;a->lock=a->m=NONE;lookupSmall(a,cap);}
   p->task[w]=k;p->view[w]=t;
  }
 }
 done(f);CHECK(nb&&ns);printf("branch candidates=%d unique white=%d\n",nb,ns);
}
static void localSmallAll(void){
 Search *q=workspace(),*z=workspace();vcf_limit=4000;
 for(int i=1;i<=nb;i++){
  Branch *p=branch+i;int def=NONE;q->deadline=ticks()+hz/10-hz/1000;int ds=prove(q,&p->b,p->ply+1,p->cap,50000,&def);
  for(int k=1;k<=ns;k++)if(branchTasks90[k].branch==i&&!branchTasks90[k].d){
   SmallTask *a=branchTasks90+k;int m=a->lock;
   if(m==NONE&&ds&&a->w!=def)m=rot[a->t][def];
   if(m<N&&free_at(&a->b,m)&&localSmall(z,k,m,p->cap,p->ply+1,32000))continue;
   if(a->lock==NONE&&localSmall(z,k,NONE,p->cap,p->ply+1,32000))continue;
   if(m<N&&free_at(&a->b,m))a->m=m;
  }
 }
 release(q);release(z);
}
static unsigned __stdcall searchSmall(void *arg){
 int id=(int)(intptr_t)arg;Engine *e=smallEngine+id;char path[128];sprintf(path,D90 "branchfix_%d_%02d.csv",budgetSmall,id);FILE *log=openfile(path,"wb");
 fputs("task,black,ply,limit,budget,score,total,play,pv_first,ms,depth\n",log);Search *q=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=jobN)break;int k=smallJobs[j];SmallTask *a=branchTasks90+k;Branch *p=branch+a->branch;
  int m=a->lock;
  if(m==NONE){ask84(e,k,a->b,p->ply+1,NONE,p->cap,budgetSmall,&m,log,0);}
  if(localSmall(q,k,m,p->cap,p->ply+1,32000))continue;
  int d=ask84(e,k,a->b,p->ply+1,m,p->cap,budgetSmall,NULL,log,0);
  if(d){a->m=m;a->d=d;a->kind=4;a->how=4;a->source=budgetSmall;}
 }
 release(q);done(log);return 0;
}
static void stageSmall(int b){
 jobN=0;for(int k=1;k<=ns;k++)if(!branchTasks90[k].d)smallJobs[jobN++]=k;
 printf("branch budget=%d missing=%d\n",b,jobN);if(!jobN)return;budgetSmall=b;
 initCPU90();int nt=smaller(jobN,16);memset(smallEngine,0,sizeof smallEngine);group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int t=0;t<nt;t++){launch(smallEngine+t);pinEngine90(smallEngine[t].process,t,nt);fprintf(smallEngine[t].in,"INFO max_node %d\nINFO time_left 50000000\n",b);CHECK(!fflush(smallEngine[t].in));}
 cur=-1;HANDLE th[20];for(int t=0;t<nt;t++){th[t]=(HANDLE)_beginthreadex(NULL,0,searchSmall,(void*)(intptr_t)t,CREATE_SUSPENDED,NULL);CHECK(th[t]&&SetThreadAffinityMask(th[t],workerMask90(t,nt)));CHECK(ResumeThread(th[t])!=(DWORD)-1);}
 for(;;){DWORD code=WaitForMultipleObjects(nt,th,TRUE,2);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int t=0;t<nt;t++){Engine *e=smallEngine+t;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 for(int t=0;t<nt;t++)CloseHandle(th[t]);CloseHandle(group);
}
static void verifySmall(void){
 U seen[1600]={0};Trace tr={0};tr.active=1;FILE *f=openfile(D90 "branchfix.proof","rb");int k;
 for(;;){
  CHECK(fread(&k,4,1,f)==1);if(!k)break;CHECK(k>0&&k<=ns&&!seen[k]++);SmallTask *a=branchTasks90+k;int d=get83(f),kind=get83(f),ply=branch[a->branch].ply+2;
  CHECK(a->how==3&&d==a->d&&kind==a->kind&&kind>=2&&kind<=3&&d<=branch[a->branch].cap);
  Board b=a->b;put(&b,0,a->m);tr.n=0;tr.last=decode83(f,&tr,d-ply,1);CHECK(a->tree==1+tree90(&tr,tr.last)&&replay_win(&tr,&b,1,kind-2,d-ply));
 }
 CHECK(fgetc(f)==EOF&&!ferror(f));done(f);free(tr.v);
 WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA(D90 "branchfix_*_*.csv",&fd);
 if(h!=INVALID_HANDLE_VALUE){do{
  char path[180],line[256];snprintf(path,sizeof path,D90 "%s",fd.cFileName);f=openfile(path,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   int id,m,p,c,b,d,x,y,ms,dep;char ev[32];CHECK(sscanf(line,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d,%d,%d",&id,&m,&p,&c,&b,ev,&d,&x,&y,&ms,&dep)==11&&id>0&&id<=ns);
   SmallTask *a=branchTasks90+id;if(a->how!=4||m!=a->m)continue;
   CHECK(!(x==y&&!strncmp(ev,"+M",2)));
   if(d==a->d&&b==a->source){CHECK(x==y&&!strncmp(ev,"-M",2)&&d==p+number76(ev+2,33)&&d<=c);seen[id]=1;}
  }done(f);
 }while(FindNextFileA(h,&fd));FindClose(h);}
 for(int k=1;k<=ns;k++)if(branchTasks90[k].d){
  SmallTask *a=branchTasks90+k;Board b=a->b;put(&b,0,a->m);
  CHECK(a->d<=branch[a->branch].cap);
  if(a->how==3&&a->kind==1)CHECK(five(&b,0,a->m));else if(a->how==3||a->how==4)CHECK(seen[k]);
 }
 puts("branch fix certificates and accepted Rapfi logs verified");
}
static void finishSmall(void){
 int winner=0;FILE *f=openfile(D90 "branchfix_candidates.csv","wb");fputs("candidate,up_move,white,local,missing,total,default,default_count\n",f);
 for(int i=1;i<=nb;i++){
  Branch *p=branch+i;int freq[N]={0},local=0,legal=0;
  p->def=NONE;
  for(int w=0;w<N;w++)if(p->task[w]){
   SmallTask *a=branchTasks90+p->task[w];legal++;if(!a->d){p->missing++;continue;}
   int m=rot[inv[p->view[w]]][a->m];CHECK(m<N&&m!=w&&a->d<=p->cap&&free_at(&p->b,m));if(a->d>p->total)p->total=a->d;
   if(a->kind<=3)local++;
   if(++freq[m]>p->defCount){p->defCount=freq[m];p->def=m;}
  }
  fprintf(f,"%d,%s,%d,%d,%d,%d,%s,%d\n",i,coord[p->move],legal,local,p->missing,p->total,p->def<N?coord[p->def]:"",p->defCount);
  printf("branch %d m=%s local=%d missing=%d total=%d default=%d\n",i,coord[p->move],local,p->missing,p->total,p->defCount);
  if(!p->missing&&(!winner||p->defCount>branch[winner].defCount))winner=i;
 }
 done(f);
 f=openfile(D90 "branchfix_tasks.csv","wb");fputs("task,candidate,white,move,total,kind,how,source,us,tree,work\n",f);
 for(int k=1;k<=ns;k++){SmallTask *a=branchTasks90+k;fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",k,a->branch,a->w,a->m,a->d,a->kind,a->how,a->source,a->us,a->tree,a->work);}done(f);
 CHECK(winner);Branch *p=branch+winner;Up *a=u+upId;
 FILE *patch=openfile(D90 "variant/upstream_replacements.csv","wb");fputs("layer,parent,white,old_black,new_black,old_limit,total,task,kind\n",patch);
 for(int i=0;i<a->n;i++){RefUp *r=a->ref+i;GraphParent *o=parents89+r->p;int m=rot[r->t][p->move];CHECK(p->total<=r->d);fprintf(patch,"%d,%d,%s,%s,%s,%d,%d,-1,4\n",r->p>=BASE_COUNT,o->number,coord[r->w],coord[o->move[r->w]],coord[m],r->d,p->total);}done(patch);
 f=openfile(D90 "variant/branchfix.csv","wb");fputs("parent,black,white,ply,limit,total,legal,default_black,default_white_total_kind,exception_white_black_total_kind\n",f);
 fprintf(f,"119179,");for(int c=0;c<2;c++){for(int m=0;m<N;m++)if(has(&p->b,c,m))fputs(coord[m],f);fputc(',',f);}
 fprintf(f,"%d,%d,%d,%d,%s,",p->ply,p->cap,p->total,N-p->ply,coord[p->def]);int n=0;
 for(int w=0;w<N;w++)if(p->task[w]){SmallTask *r=branchTasks90+p->task[w];int m=rot[inv[p->view[w]]][r->m];if(m==p->def)fprintf(f,"%s%s:%d:%d",n++?" ":"",coord[w],r->d,r->kind);}
 fputc(',',f);n=0;
 for(int w=0;w<N;w++)if(p->task[w]){SmallTask *r=branchTasks90+p->task[w];int m=rot[inv[p->view[w]]][r->m];if(m!=p->def)fprintf(f,"%s%s:%s:%d:%d",n++?" ":"",coord[w],coord[m],r->d,r->kind);}
 fputc(10,f);done(f);printf("selected branch %d up=%s total=%d\n",winner,coord[p->move],p->total);
}
int main(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);graph89();getPrevious();inputUp();select90();enumerate90();lockOld();lookupData();
 InitializeCriticalSection(&lock83);smallProof=openfile(D90 "branchfix.proof","wb");buildSmall();localSmallAll();
 stageSmall(350000);stageSmall(3200000);stageSmall(14500000);
 int zero=0;CHECK(fwrite(&zero,4,1,smallProof)==1);done(smallProof);verifySmall();finishSmall();return 0;
}