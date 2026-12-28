#define L5
#include "local.c"
typedef struct {char tag[32];int k;} Batch5;
static Batch5 parts[512];static int np5;
static volatile LONG signed5[JOBS],read5slot;
static Hit *results;
static volatile LONG tally[5],max5;
static volatile LONG64 elapsed5,work5,nodes5;
static unsigned __stdcall replay5(void *x){
 Trace tr={0};tr.active=1;long long usec=0,nw=0,nt=0;int n[5]={0},high=0;
 for(;;){
  int h=InterlockedIncrement(&read5slot);if(h>=np5)break;
  Batch5 p=parts[h];char file[128];
  logname5(file,p.tag,p.k,"dat");FILE *f=openfile(file,"rb");
  logname5(file,p.tag,p.k,"proof");FILE *pf=openfile(file,"rb");FILE *log=NULL;
  if(!strncmp(p.tag,"ai",2)){logname5(file,p.tag,p.k,"csv");log=openfile(file,"rb");}
  Hit a;int cnt=0;
  while(fread(&a,1,sizeof a,f)==sizeof a){
   int j=a.id;CHECK(j>=0&&j<JOBS&&route[j].rep==j&&!InterlockedExchange(signed5+j,1));
   int id=j/N,w=j%N;Target *t=targets+id;Board b=t->board;
   CHECK(a.m<N&&a.k>=1&&a.k<=4&&a.frame<8&&a.d>=t->ply+2&&a.d<=t->cap&&(a.d&1)&&route[j].limit==t->cap);
   CHECK(route[j].old==NONE||route[j].old==a.m||!strncmp(p.tag,"ai3",3)||!strncmp(p.tag,"ai4",3));put(&b,1,w);CHECK(!five(&b,1,w));CHECK(free_at(&b,a.m));put(&b,0,a.m);
   CHECK(!!five(&b,0,a.m)==(a.d==t->ply+2)&&!!five(&b,0,a.m)==(a.k==1));
   if(a.k==4){
    CHECK(log);int ok=0;char rec[1024],*v[24];
    while(fgets(rec,sizeof rec,log)){
     CHECK(fields76(rec,v)==11);if(atoi(v[0])!=j*8+a.frame||atoi(v[1])!=rot[a.frame][a.m]||atoi(v[6])!=a.d)continue;
     int m=atoi(v[7]);char *end;CHECK(v[5][0]=='-'&&v[5][1]=='M'&&strtol(v[5]+2,&end,10)==a.d-t->ply-2&&!*end);
     CHECK(atoi(v[2])==t->ply+2&&atoi(v[3])==t->cap&&m>=0&&m<N&&m==atoi(v[8])&&free_at(&b,rot[inv[a.frame]][m]));ok=1;break;
    }CHECK(ok);
   }else{
    CHECK(a.us>=0&&a.us<=100000&&a.work>=0&&a.tree>=1&&a.frame==0);
    if(a.k>1){int key;CHECK(fread(&key,4,1,pf)==1&&key==id&&get83(pf)==w&&get83(pf)==a.k&&get83(pf)==a.d);
     tr.n=0;tr.last=decode83(pf,&tr,a.d-t->ply-2,1);CHECK(a.tree==1+tree_size(&tr,tr.last)&&replay_win(&tr,&b,1,a.k-2,a.d-t->ply-2));}
    else CHECK(a.tree==1);
    if(a.us>high)high=a.us;usec+=a.us;nw+=a.work;nt+=a.tree;
   }
   results[j]=a;n[a.k]++;cnt++;
  }
  CHECK(feof(f)&&ftell(f)==(long)cnt*sizeof a&&fgetc(pf)==EOF);done(f);done(pf);if(log)done(log);
 }
 for(int k=1;k<=4;k++)InterlockedExchangeAdd(&tally[k],n[k]);__sync_fetch_and_add(&elapsed5,usec);__sync_fetch_and_add(&work5,nw);__sync_fetch_and_add(&nodes5,nt);
 for(;;){LONG prev=max5;if(prev>=high||InterlockedCompareExchange(&max5,high,prev)==prev)break;}
 free(tr.v);return 0;
}
int main(int argc,char **argv){
 CHECK(argc>=3&&argc%2==1);begin5();results=calloc(JOBS,sizeof(Hit));CHECK(results);
 for(int i=1;i<argc;i+=2)for(int j=0;j<atoi(argv[i+1]);j++){
  CHECK(np5<512&&strlen(argv[i])<32);strcpy(parts[np5].tag,argv[i]);parts[np5++].k=j;
 }
 read5slot=-1;HANDLE th[20];long long st=ticks();
 for(int i=0;i<20;i++){th[i]=(HANDLE)_beginthreadex(NULL,0,replay5,NULL,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],masks[i]));ResumeThread(th[i]);}
 CHECK(WaitForMultipleObjects(20,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 int gaps=0,moves=0,shared=0,nu=0;
 FILE *out=openfile(F5 "unresolved.csv","wb");fputs("job,parent,w,limit,prior,black,white\n",out);
 for(int id=0;id<K5;id++){
  Target *t=targets+id;for(int w=0;w<N;w++)if(free_at(&t->board,w)){
   moves++;int j=id*N+w;Route r=route[j];CHECK(r.rep>=0&&r.rep<JOBS&&r.frame<8&&r.limit==t->cap);
   Board b=t->board;put(&b,1,w);CHECK(!five(&b,1,w));
   if(r.rep!=j){
    Route z=route[r.rep];CHECK(z.rep==r.rep&&z.limit<=t->cap);Board c=targets[r.rep/N].board;put(&c,1,r.rep%N);
    Board key=turn(&b,r.frame),src=turn(&c,z.frame);CHECK(same(&key,&src));shared++;
   }else nu++;
   Hit a=results[r.rep];if(!a.d){
    if(r.rep==j){
     fprintf(out,"%d,%d,%s,%d,%d,",j,id,coord[w],t->cap,r.old);
     for(int c=0;c<2;c++){for(int i=0;i<N;i++)if(has(&t->board,c,i))fputs(coord[i],out);fputc(c?10:44,out);}gaps++;
    }continue;
   }
   int m=rot[inv[r.frame]][rot[route[r.rep].frame][a.m]];put(&b,0,m);CHECK(a.d<=t->cap&&!!five(&b,0,m)==(a.k==1));
  }
 }
 done(out);CHECK(moves>0&&nu==gaps+tally[1]+tally[2]+tally[3]+tally[4]);
 printf("local five=%ld VCF=%ld VCT=%ld Rapfi=%ld missing=%d\n",tally[1],tally[2],tally[3],tally[4],gaps);
 printf("paths=%d unique=%d merged=%d max_us=%ld us=%lld work=%lld tree=%lld wall=%.3f\n",moves,nu,shared,max5,elapsed5,work5,nodes5,(ticks()-st)/(double)hz);
 out=openfile(F5 "scratch_hits.bin","wb");CHECK(fwrite(results,sizeof(Hit),JOBS,out)==JOBS);done(out);return 0;
}
