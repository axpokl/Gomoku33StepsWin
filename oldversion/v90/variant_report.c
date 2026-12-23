#define main oldCheck90
#include "check.c"
#define OUT90 D90 "variant/"
#undef main
static U *eligible90,*worst90,*default90;
static long long readyEdges,passEdges,priorEdges,rapfiEdges,missingEdges,defaultEdges,nestedEdges;
static void targetPath(FILE *f,int p,int w,int m){
 Parent90 *a=pp90+p;int t=inv[a->pathFrame];
 fprintf(f,"%s %s",a->path,coord[rot[t][w]]);if(m<N)fprintf(f," %s",coord[rot[t][m]]);
}
static void markConflicts(void){
 FILE *f=fopen(D90 "white_conflicts.csv","r");if(!f)return;
 char line[240];CHECK(fgets(line,sizeof line,f));int n=0;
 while(fgets(line,sizeof line,f)){
  int k,m,cap,d,b;CHECK(sscanf(line,"%d,%d,%d,%d,%d",&k,&m,&cap,&d,&b)==5&&k>0&&k<=nt90);
  Result90 *r=rr90+k;CHECK(r->kind==4&&r->how==7&&r->move==m&&r->total==d&&r->budget==b&&tt90[k].cap==cap);
  r->total=0;r->kind=0;r->how=0;r->whiteLoss=1;n++;
 }
 done(f);printf("rejected %d contradictory AI results\n",n);
}
static void mergeTrial(void){
 FILE *f=openfile(OUT90 "accepted_trials.csv","r");char line[256];CHECK(fgets(line,sizeof line,f));
 int n=0;
 while(fgets(line,sizeof line,f)){
  int k,old,m,d,budget,kind,how,us,work,tree,protect,selected;
  CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&k,&old,&m,&d,&budget,&kind,&how,&us,&work,&tree,&protect,&selected)==12&&k>0&&k<=nt90);
  Task90 *t=tt90+k;Result90 *r=rr90+k;CHECK(!r->total&&old==t->lock&&m<N&&d<=t->cap&&(protect<2||m==old));t->lock=m;
  *r=(Result90){(unsigned)us,work,tree,budget,m,d,kind,how,0,0};n++;
 }
 done(f);printf("accepted trial tasks=%d\n",n);
}
static void report90(void){
 eligible90=calloc(np90+1,1);worst90=calloc(np90+1,1);default90=calloc(np90+1,1);CHECK(eligible90&&worst90&&default90);
 FILE *progress=openfile(OUT90 "parents.csv","wb"),*pending=openfile(OUT90 "pending.csv","wb"),*targets=openfile(OUT90 "targets_details.csv","wb"),*out=NULL;
 fputs("parent,node89,path,ply,limit,legal,local_100ms,prior,rapfi,pending,total,default_black,default_covered,admitted\n",progress);
 fputs("task,parent,node89,path_to_white,cap,locked_black,last_candidate,budget\n",pending);
 fputs("parent,node89,path,transform,ply,cap,prior_kind,prior_us,internal_tight\n",targets);
 int full=0,shard=0;long long allLocal=0,allPrior=0,allRapfi=0,allOpen=0;
 for(int i=1;i<=np90;i++){
  Parent90 *p=pp90+i;int freq[N]={0},local=0,prior=0,rapfi=0,missing=0,total=0,top=0,def=NONE;
  fprintf(targets,"%d,%d,%s,%d,%d,%d,%d,%u,%d\n",i,p->source,p->path,p->pathFrame,p->ply,p->cap,p->sourceKind,p->sourceUs,p->tight);
  for(int w=0;w<N;w++)if(p->task[w]){
   int entry=p->task[w],k=entry>>3,t=entry&7;Task90 *a=tt90+k;Result90 *r=rr90+k;
   if(!r->total){
    missing++;
    if(a->parent==i&&a->w==w){
     fprintf(pending,"%d,%d,%d,",k,i,p->source);targetPath(pending,i,w,NONE);
     int u=inv[p->pathFrame];fprintf(pending,",%d,%s,%s,%d\n",a->cap,a->lock<N?coord[rot[u][rot[inv[t]][a->lock]]]:"",r->move<N?coord[rot[u][rot[inv[t]][r->move]]]:"",r->budget);
    }
    continue;
   }
   CHECK(r->total<=a->cap&&r->total<=p->cap&&r->total>p->ply&&r->total%2&&r->move<N);
   int m=rot[inv[t]][r->move];CHECK(free_at(&p->b,m)&&m!=w);
   if(r->kind<=3)local++;else if(r->how==1)prior++;else rapfi++;
   if(r->total>total)total=r->total;if(++freq[m]>top){top=freq[m];def=m;}
  }
  int n=N-p->ply;CHECK(local+prior+rapfi+missing==n);
  allLocal+=local;allPrior+=prior;allRapfi+=rapfi;allOpen+=missing;
  eligible90[i]=!missing;worst90[i]=total;default90[i]=def;
  fprintf(progress,"%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d\n",i,p->source,p->path,p->ply,p->cap,n,local,prior,rapfi,missing,total,def<N?coord[def]:"",top,!missing);
  if(missing)continue;
  if(!(full%10000)){
   if(out)done(out);char fn[128];sprintf(fn,OUT90 "expansion_%02d.csv",++shard);out=openfile(fn,"wb");setvbuf(out,NULL,_IOFBF,1<<20);
   fputs("parent,node89,ply,limit,total,legal,default_black,default_white_total_kind,exception_white_black_total_kind\n",out);
  }
  CHECK(def<N&&top>0);
  fprintf(out,"%d,%d,%d,%d,%d,%d,%s,",i,p->source,p->ply,p->cap,total,n,coord[def]);int a=0,b=0;
  for(int w=0;w<N;w++)if(p->task[w]){
   int entry=p->task[w],t=entry&7,k=entry>>3;Result90 *r=rr90+k;int m=rot[inv[t]][r->move],kind=r->kind<=3?r->kind:r->how==1?5:4;
   if(m==def)fprintf(out,"%s%s:%d:%d",a++?" ":"",coord[w],r->total,kind);
  }
  fputc(',',out);
  for(int w=0;w<N;w++)if(p->task[w]){
   int entry=p->task[w],t=entry&7,k=entry>>3;Result90 *r=rr90+k;int m=rot[inv[t]][r->move],kind=r->kind<=3?r->kind:r->how==1?5:4;
   if(m!=def)fprintf(out,"%s%s:%s:%d:%d",b++?" ":"",coord[w],coord[m],r->total,kind);
  }
  CHECK(a==top&&a+b==n);fputc(10,out);full++;readyEdges+=n;defaultEdges+=top;passEdges+=local;priorEdges+=prior;rapfiEdges+=rapfi;
 }
 if(out)done(out);done(progress);done(pending);done(targets);CHECK(allLocal+allPrior+allRapfi+allOpen==white90);
 long long checks=0;int nrows=0;
 for(int f=1;f<=shard;f++){
  char fn[128],line[65536],*v[24];sprintf(fn,OUT90 "expansion_%02d.csv",f);FILE *in=openfile(fn,"r");CHECK(fgets(line,sizeof line,in));
  while(fgets(line,sizeof line,in)){
   CHECK(split89(line,v)==9);int i=atoi(v[0]);CHECK(i>0&&i<=np90&&eligible90[i]);Parent90 *p=pp90+i;
   CHECK(atoi(v[1])==p->source&&atoi(v[2])==p->ply&&atoi(v[3])==p->cap&&atoi(v[4])==worst90[i]&&atoi(v[5])==N-p->ply&&point(v[6])==default90[i]);
   int seen[N]={0},n=0,mx=0;
   for(int j=7;j<=8;j++){
    const char *s=v[j];while(*s){
     int w=token76(&s);CHECK(*s++==':'&&!seen[w]++);int m=default90[i];
     if(j==8){m=token76(&s);CHECK(*s++==':'&&m!=default90[i]);}
     char *end;int d=strtol(s,&end,10);CHECK(*end++==':');int kind=strtol(end,&end,10);s=end+(*end==' ');
     int entry=p->task[w],k=entry>>3,t=entry&7;Result90 *r=rr90+k;
     CHECK(k&&r->total==d&&rot[t][m]==r->move&&kind==(r->kind<=3?r->kind:r->how==1?5:4));
     n++;if(d>mx)mx=d;
    }
   }
   CHECK(n==N-p->ply&&mx==worst90[i]);for(int w=0;w<N;w++)CHECK(seen[w]==!!p->task[w]);checks+=n;nrows++;
  }
  done(in);
 }
 CHECK(checks==readyEdges&&nrows==full);
 int uniqueLocal=0,uniqueRapfi=0,uniquePrior=0,uniqueMiss=0,lockedMiss=0;
 for(int k=1;k<=nt90;k++){
  Result90 *r=rr90+k;if(!r->total){uniqueMiss++;lockedMiss+=tt90[k].lock!=NONE;}
  else if(r->kind<=3)uniqueLocal++;else if(r->how==1)uniquePrior++;else uniqueRapfi++;
 }
 FILE *f=openfile(OUT90 "expansion_summary.csv","wb");
 fputs("targets,admitted,total_white,local_white,prior_white,rapfi_white,pending_white,unique,unique_local,unique_prior,unique_rapfi,unique_pending,locked_pending,admitted_white,admitted_local,admitted_prior,admitted_rapfi,default_white,exception_white,shards\n",f);
 fprintf(f,"%d,%d,%lld,%lld,%lld,%lld,%lld,%d,%d,%d,%d,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%d\n",np90,full,white90,allLocal,allPrior,allRapfi,allOpen,nt90,uniqueLocal,uniquePrior,uniqueRapfi,uniqueMiss,lockedMiss,readyEdges,passEdges,priorEdges,rapfiEdges,defaultEdges,readyEdges-defaultEdges,shard);done(f);
 printf("admitted %d/%d actual verified=%lld missing=%lld unique missing=%d locked=%d local=%d prior=%d rapfi=%d readback=%lld\n",full,np90,white90-allOpen,allOpen,uniqueMiss,lockedMiss,uniqueLocal,uniquePrior,uniqueRapfi,checks);
}
int main(void){setbuf(stdout,NULL);build90();loadCurrent90();mergePrior90();markConflicts();mergeTrial();report90();return 0;}
