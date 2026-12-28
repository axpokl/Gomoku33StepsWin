#include <windows.h>
#include <process.h>
#include "graph.h"
#include "plan.h"
#include "threat.h"

typedef struct {int id,key;} Work;
typedef struct {Board b;int ply;Result result;} Cache;
static Work *jobs;
static Cache *cache;
static int *queue;
static int job_count,new_count;
static int focus_vct=20000;
static int auditing;
static FILE *examples;
#include <stdarg.h>
static void record(FILE *f,const char *fmt,...){
 char buf[512],got[512];va_list a;va_start(a,fmt);
 int len=vsnprintf(buf,sizeof buf,fmt,a);va_end(a);CHECK(len>0&&len<(int)sizeof buf);
 if(auditing){CHECK(fgets(got,sizeof got,f)&&!strcmp(buf,got));}
 else CHECK(fwrite(buf,1,len,f)==(size_t)len);
}
/* Geometric confirmation independent of the search window counters. */
static void counterexample(const char *stem,Work w){
 Node *s=db+w.key;Board b=s->b;char black_stones[800]="",white_stones[800]="",points[800]="";
 int wins=0,black_can_win=0,white_five=0;
 for(int m=0;m<N;m++){
  if(has(&b,0,m))strcat(black_stones,coord[m]);
  else if(has(&b,1,m)){strcat(white_stones,coord[m]);white_five|=five(&b,1,m);}
  else{
   if(five(&b,0,m))black_can_win++;
   if(five(&b,1,m)){wins++;strcat(points,coord[m]);}
  }
 }
 CHECK(white_five||((s->ply&1)?wins>0:(!black_can_win&&wins>=2)));
 fprintf(examples,"%s,%d,%d,%d,%s,%s,%s,%s\n",stem+4,w.id,s->raw,s->ply,black_stones,white_stones,white_five?"WHITE_FIVE":(s->ply&1)?"WHITE_TO_WIN":"TWO_WHITE_WINS",points);
}
static void read_previous(const char *stem){
 FILE *f=file(stem,"_vct.csv","rb");char buf[512],status[32];CHECK(fgets(buf,sizeof buf,f));
 for(int j=0;j<job_count;j++){
  int id,raw,ply,ok,d;unsigned int calls;
  CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%*c,%d,%31[^,],%d,%*d,%*d,%u",&id,&raw,&ply,&ok,status,&d,&calls)==7);
  Cache *c=cache+jobs[j].key;int k=1;while(k<=CAPPED&&strcmp(status,reason[k]))k++;
  CHECK(k<=CAPPED&&id==jobs[j].id&&raw==db[jobs[j].key].raw&&ply==c->ply&&d>=0&&d<=33);
  if(!c->result.status)c->result=(Result){k,d,calls};
 }
 CHECK(fgetc(f)==EOF);done(f);
}
static volatile LONG cursor;
static unsigned __stdcall run_thread(void *unused){
 (void)unused;Search *q=malloc(sizeof *q);CHECK(q);
 for(;;){
  int i=InterlockedIncrement(&cursor);if(i>=new_count)break;
  Cache *c=cache+queue[i];
  if(auditing&&!won(c->result)&&c->result.status!=REFUTED)continue;
  c->result=evaluate_leaf(q,&c->b,c->ply,vcf_limit,vct_limit);
  if((i+1)%50000==0)printf("  %d / %d new leaves dispatched\n",i+1,new_count);
 }
 free(q);return 0;
}
static void add_job(int id,int key){
 CHECK(key>0&&key<=n&&db[key].visited);
 Cache *c=cache+key;Node *s=db+key;
 if(!c->ply){
  c->b=s->b;c->ply=s->ply;queue[new_count++]=key;
 }else CHECK(c->ply==s->ply&&same(&c->b,&s->b));
 jobs[job_count++]=(Work){id,key};
}
static FILE *summary;
/* For wl.csv there is no root restriction. Mark parents by removing
   one stone of the last player and checking the full board in wl. */
static void raw_leaves(void){
 free(db);free(edges);db=NULL;edges=NULL;n=ne=rows=reverse=cap=0;
 memset(heads,0,sizeof heads);load();CHECK(n==rows);
 for(int i=1;i<=n;i++){
  Node *s=db+i;Hash h={0};s->visited=1;
  for(int k=0;k<2;k++)for(int a=0;a<4;a++){
   Q bits=s->b.a[k][a];while(bits){
    int m=64*a+__builtin_ctzll(bits);h=add(h,k,m);
    if(five(&s->b,k,m))s->win=1;
    bits&=bits-1;
   }
  }
  int k=(s->ply+1)&1;
  for(int a=0;a<4;a++){
   Q bits=s->b.a[k][a];while(bits){
    int m=64*a+__builtin_ctzll(bits);bits&=bits-1;
    if(m==112)continue;
    Board p=s->b;p.a[k][a]^=(Q)1<<(m%64);
    int t,iParent=child(p,add(h,k,m),&t);
    if(iParent)db[iParent].n=1;
   }
  }
 }
 for(int i=1;i<=n;i++)if(db[i].win)db[i].n=0;
}
static void stage(const char *stem,int which){
 job_count=new_count=0;cursor=-1;int nodes=0;
 if(which>=0){
  Plan p=read_plan(which);nodes=p.count;
  for(int j=0;j<nodes;j++)if(!p.p[j].count)add_job(j,p.p[j].source);
  discard(p);
 }else{
  if(which==-2)raw_leaves();else restore(stem);
  for(int j=1;j<=n;j++)if(db[j].visited){nodes++;if(!db[j].n)add_job(j,j);}
 }
 printf("START %s nodes=%d leaves=%d new=%d\n",stem,nodes,job_count,new_count);
 if(auditing)read_previous(stem);
 HANDLE th[32];
 for(int j=0;j<threads;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,run_thread,NULL,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(threads,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<threads;j++)CloseHandle(th[j]);
 int totals[7]={0},within=0,black_last=0;Q calls=0;
 FILE *out=file(stem,"_vct.csv",auditing?"rb":"wb");
 record(out,"id,source_index,ply,last_color,passed,status,proof_plies,total_bound,within_33,black_calls\n");
 for(int j=0;j<job_count;j++){
  Work w=jobs[j];Cache *c=cache+w.key;Result r=c->result;int k=c->ply;
  CHECK(r.status>0&&r.status<=CAPPED);
  int ok=won(r),upper=ok?k+r.depth:0;
  if(r.status==REFUTED)counterexample(stem,w);
  black_last+=k&1;totals[r.status]++;within+=ok&&upper<=33;calls+=r.work;
  record(out,"%d,%d,%d,%c,%d,%s,%d,%d,%d,%u\n",w.id,db[w.key].raw,k,(k&1)?'B':'W',ok,reason[r.status],r.depth,upper,ok&&upper<=33,r.work);
 }
 if(auditing)CHECK(fgetc(out)==EOF);
 done(out);int yes=totals[FIVE]+totals[FORCE]+totals[THREAT];
 record(summary,"%s,%d,%d,%d,%d,%d,%d,%.4f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",stem+4,nodes,job_count,black_last,job_count-black_last,yes,job_count-yes,100.0*yes/job_count,totals[FIVE],totals[FORCE],totals[THREAT],totals[REFUTED],totals[UNKNOWN],totals[CAPPED],within,new_count,vcf_limit,vct_limit);
 if(!auditing)fflush(summary);
 printf("DONE %s pass=%d/%d %.3f%% unknown=%d limit=%d refuted=%d <=33=%d calls=%llu\n",stem,yes,job_count,100.0*yes/job_count,totals[UNKNOWN],totals[CAPPED],totals[REFUTED],within,(unsigned long long)calls);
}
static void tests(void){
 Search *q=malloc(sizeof *q);CHECK(q);Board b={0};
 for(int i=0;i<4;i++)put(&b,0,111+i);
 Result x=evaluate_leaf(q,&b,7,512,4096);CHECK(x.status==FORCE&&x.depth==2);
 for(int i=0;i<4;i++)put(&b,1,i);
 CHECK(evaluate_leaf(q,&b,9,512,4096).status==REFUTED);
 Board c={0};put(&c,0,111);put(&c,0,113);put(&c,0,97);put(&c,0,127);
 x=evaluate_leaf(q,&c,8,512,4096);CHECK(x.status==THREAT&&x.depth==5);
 Board e={0};put(&e,0,112);CHECK(!won(evaluate_leaf(q,&e,1,512,4096)));
 for(int i=0;i<5;i++)put(&e,0,i);
 CHECK(evaluate_leaf(q,&e,11,512,4096).status==FIVE);
 free(q);puts("Threat tests passed");
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();tests();
 if(argc>1&&!strcmp(argv[1],"test"))return 0;
 if(argc>1&&!strcmp(argv[1],"audit")){auditing=1;argc--;argv++;}
 if(argc>1)vcf_limit=atoi(argv[1]);
 if(argc>2)vct_limit=atoi(argv[2]);
 if(argc>3)threads=atoi(argv[3]);
 if(argc>4)focus_vct=atoi(argv[4]);
 CHECK(focus_vct>0&&focus_vct<=10000000);
 CHECK(vcf_limit>=1&&vcf_limit<=10000000&&vct_limit>=1&&vct_limit<=10000000&&threads>0&&threads<=32);
 cache=calloc(MAXDB,sizeof *cache);jobs=calloc(LIMIT,sizeof *jobs);queue=calloc(MAXDB,sizeof *queue);CHECK(cache&&jobs&&queue);
 restore(FAST);
 examples=file(ROOT,"_vct_refuted.csv","wb");
 fprintf(examples,"book,id,source_index,ply,canonical_black,canonical_white,reason,white_winning_points\n");
 summary=file(ROOT,"_vct_summary.csv",auditing?"rb":"wb");
 record(summary,"book,nodes,leaves,black_last,white_last,passed,not_proven,pass_pct,five,vcf,vct,refuted,unknown,limit,within_33,new_positions,vcf_limit,vct_limit\n");
 int original=vct_limit;vct_limit=focus_vct;
 stage(SAME,2);stage(SYM,1);stage(BEST,0);
 vct_limit=original;
 stage(FAST,-1);stage(CLEAN,-1);stage(SRC,-1);stage(ROOT,-2);
 if(auditing){CHECK(fgetc(summary)==EOF);puts("PASS: all positive results reproduced, counterexamples checked, leaf IDs and summaries matched.");}
 done(examples);done(summary);return 0;
}

