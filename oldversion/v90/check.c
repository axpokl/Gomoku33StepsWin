#include "graph.h"
static U *seen90,*bad90;
static char file90[512][180];
static int files90,localOnly;
static volatile LONG checked90,proofCount90,passCount90,priorCount90,aiCount90;
static void addFiles(const char *pattern){
 WIN32_FIND_DATAA data;HANDLE h=FindFirstFileA(pattern,&data);if(h==INVALID_HANDLE_VALUE)return;
 do{if(!(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)){CHECK(files90<512);snprintf(file90[files90++],180,D90 "%s",data.cFileName);}}while(FindNextFileA(h,&data));
 FindClose(h);
}
static void verifyProofFile(const char *path){
 FILE *f=openfile(path,"rb");setvbuf(f,NULL,_IOFBF,1<<20);Trace tr={0};tr.active=1;int id;
 for(;;){
  CHECK(fread(&id,4,1,f)==1);if(!id)break;
  tr.n=0;tr.last=decode83(f,&tr,34,1);
  if(id>0){
   CHECK(id<=nt90);Result90 *r=rr90+id;Task90 *t=tt90+id;
   CHECK((r->how==4||r->how==6)&&r->kind>=2&&r->kind<=3&&r->total&&r->us<=100000&&!seen90[id]++);
   Board b=taskBoard(id);put(&b,0,r->move);
   CHECK(r->tree==1+tree90(&tr,tr.last)&&replay_win(&tr,&b,1,r->kind-2,r->total-pp90[t->parent].ply-2));
   InterlockedIncrement(&proofCount90);
  }else{
   CHECK(-id<=np90);Parent90 *p=pp90-id;int checked=0;
   for(int w=0;w<N;w++){
    int k=p->task[w]>>3;if(!k||tt90[k].parent!=-id||tt90[k].w!=w||rr90[k].how!=3)continue;
    Result90 *r=rr90+k;Task90 *t=tt90+k;
    CHECK(r->kind>=2&&r->kind<=3&&r->total&&r->us<=100000&&!seen90[k]++);
    Board b=taskBoard(k);put(&b,0,r->move);b=turn(&b,inv[t->t]);
    CHECK(r->tree==1+tree90(&tr,tr.last)&&replay_win(&tr,&b,1,r->kind-2,r->total-p->ply-2));
    checked++;InterlockedIncrement(&proofCount90);
   }
   CHECK(checked>0);InterlockedIncrement(&passCount90);
  }
 }
 CHECK(fgetc(f)==EOF&&!ferror(f));done(f);free(tr.v);
}
static unsigned __stdcall proofWorker(void *arg){
 (void)arg;for(;;){int i=InterlockedIncrement(&cur);if(i>=files90)break;verifyProofFile(file90[i]);printf("proof file %s checked\n",file90[i]);}
 return 0;
}
static void verifyLogs(void){
 files90=0;addFiles(D90 "rapfi_*.csv");addFiles(D90 "prior_*_*.csv");
 for(int f=0;f<files90;f++){
  FILE *file=openfile(file90[f],"r");char line[512];CHECK(fgets(line,sizeof line,file));
  while(fgets(line,sizeof line,file)){
   int k,m,p,c,b,d,play,first,ms,depth;char ev[32];
   CHECK(sscanf(line,"%d,%d,%d,%d,%d,%31[^,],%d,%d,%d,%d,%d",&k,&m,&p,&c,&b,ev,&d,&play,&first,&ms,&depth)==11&&k>0&&k<=nt90);
   Result90 *r=rr90+k;
   if(r->kind!=4||r->how!=7||m!=r->move)continue;
   Task90 *a=tt90+k;CHECK(p==pp90[a->parent].ply+2&&c==a->cap);
   if(first==play&&!strncmp(ev,"+M",2))bad90[k]=1;
   if(d){
    CHECK(d==p+number76(ev+2,33)&&!strncmp(ev,"-M",2)&&first==play&&d<=c&&d%2&&d>p&&play<N);
    if(d==r->total&&b==r->budget){
     Board z=taskBoard(k);put(&z,0,m);CHECK(free_at(&z,play));seen90[k]=1;
    }
   }
  }
  done(file);
 }
}
static void loadCurrent90(void){
 FILE *m=fopen(D90 "current.txt","r");if(m){done(m);load90("current");}
 else{m=fopen(D90 "deep_01.bin","rb");if(m){done(m);load90("deep");}else load90("local");}
}
static void mergePrior90(void){
 FILE *f=fopen(D90 "prior_results.csv","r");if(!f)return;char line[200];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  int k,m,d,b;CHECK(sscanf(line,"%d,%d,%d,%d",&k,&m,&d,&b)==4&&k>0&&k<=nt90);
  Task90 *a=tt90+k;Result90 *r=rr90+k;
  CHECK(a->lock==m&&a->oldTotal&&r->kind==4&&r->how==1&&d<=a->cap&&d>pp90[a->parent].ply+1&&d%2);
  r->total=d;r->budget=b;r->how=7;
 }
 done(f);
}
static void check90(void){
 seen90=calloc(nt90+1,1);bad90=calloc(nt90+1,1);CHECK(seen90&&bad90);
 files90=0;addFiles(D90 "local_*.proof");addFiles(D90 "deep_*.proof");if(!localOnly)addFiles(D90 "rapfi_*.proof");
 printf("proof files=%d\n",files90);pool90(20,proofWorker);
 if(!localOnly)verifyLogs();long long notFound=0,terminal=0,prior=0,ai=0,proof=0,bad=0;
 FILE *conflict=openfile(localOnly?D90 "local_white_conflicts.csv":D90 "white_conflicts.csv","wb");fputs("task,move,cap,reported_total,budget\n",conflict);
 for(int k=1;k<=nt90;k++){
  Task90 *t=tt90+k;Result90 *r=rr90+k;
  if(!r->total){CHECK(!r->kind&&!seen90[k]);notFound++;continue;}
  Board b=taskBoard(k);CHECK(r->move<N&&free_at(&b,r->move));put(&b,0,r->move);
  int ply=pp90[t->parent].ply+2;CHECK(r->total>=ply&&r->total<=t->cap&&r->total%2&&!!five(&b,0,r->move)==(r->total==ply));
  if(r->kind==1){CHECK(r->how==5&&r->total==ply&&r->tree==1&&r->us<=100000);terminal++;}
  else if(r->kind<=3){CHECK(seen90[k]&&r->us<=100000);proof++;}
  else if(r->how==1){CHECK(t->oldTotal==r->total&&t->lock==r->move);prior++;}
  else{CHECK(r->kind==4&&r->how==7&&seen90[k]);ai++;if(bad90[k]){
    fprintf(conflict,"%d,%d,%d,%d,%d\n",k,r->move,t->cap,r->total,r->budget);bad++;
   }}
 }
 done(conflict);CHECK(terminal+proof+prior+ai+notFound==nt90);
 printf("independent evidence checked terminal=%lld VCF/VCT=%lld previous=%lld Rapfi=%lld open=%lld conflicting_AI=%lld\n",terminal,proof,prior,ai,notFound,bad);
 FILE *f=openfile(localOnly?D90 "local_evidence_summary.csv":D90 "evidence_summary.csv","wb");fputs("terminal,VCF_VCT,prior,Rapfi,unresolved,conflicting_Rapfi\n",f);fprintf(f,"%lld,%lld,%lld,%lld,%lld,%lld\n",terminal,proof,prior,ai,notFound,bad);done(f);
}
int main(int argc,char **argv){setbuf(stdout,NULL);localOnly=argc==2&&!strcmp(argv[1],"local");build90();if(localOnly)load90("deep");else{loadCurrent90();mergePrior90();}check90();return 0;}
