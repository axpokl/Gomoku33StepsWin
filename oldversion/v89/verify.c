#include "graph.h"
static FILE *proof89;
static volatile LONG solved89;
static int begin89,end89;
static int treeNodes(Trace *t,int head){
 int amount=0;for(int k=head;k;k=t->v[k].next)amount+=1+treeNodes(t,t->v[k].child);return amount;
}
static unsigned __stdcall solve89(void *arg){
 (void)arg;
 Search *q=workspace();
 for(;;){
  int j=begin89+InterlockedIncrement(&cur);if(j>end89)break;
  int k=jobs89[j];GraphNode *n=nodes89+k;
  long long start=ticks();q->deadline=start+hz-hz/500;
  setup(q,&n->board);CHECK(!q->len[30]&&!!q->len[5]==n->terminal);
  int total=0,kind=0,proofSize=0;
  if(n->terminal){total=n->ply;kind=1;}
  int depth=n->required-n->ply;
  for(int t=0;t<2&&!total&&depth>0;t++){
   q->vct=t;q->left=t?100000000:14000;q->cut=q->used=0;
   int horizon=t&&depth>12?6:depth;
   for(;;){
    int d=white(q,horizon,NULL,1);
    if(d>=0){
     CHECK(d<=depth&&(n->ply+d)%2&&replay_win(&q->tr,&n->board,1,t,d));
     total=n->ply+d;kind=t+2;break;
    }
    if(q->cut||horizon==depth)break;
    horizon=smaller(horizon+6,depth);
   }
   n->work+=q->used;
   if(t&&q->cut)n->stopped=ticks()>=q->deadline?1:2;
   if(!total&&ticks()>=q->deadline){n->stopped=1;break;}
  }
  if(total)proofSize=1+treeNodes(&q->tr,q->tr.last);
  long long elapsed=ticks()-start;
  n->us=(unsigned)((elapsed*1000000+hz-1)/hz);
  if(elapsed>hz||(!total&&n->stopped)){if(elapsed>hz)n->stopped=1;total=kind=proofSize=0;}
  n->kind=kind;n->total=total;n->tree=proofSize;
  if(total){
   CHECK(total<=n->required&&n->us<=1000000);
   InterlockedIncrement(&solved89);
   if(kind>1){
    EnterCriticalSection(&lock83);CHECK(fwrite(&k,4,1,proof89)==1);encode83(proof89,&q->tr,q->tr.last);LeaveCriticalSection(&lock83);
   }
  }
  LONG f=InterlockedIncrement(&finished);
  if(!(f%100000))printf("job=%d/%d solved=%ld\n",begin89+f-1,njobs89,solved89);
 }
 release(q);return 0;
}
static void names(int j,char *csv,char *binary){
 sprintf(csv,DIR89 "leaves_%02d.csv",j);sprintf(binary,DIR89 "leaves_%02d.proof",j);
}
static void saveShard(int start,int end,const char *file){
 FILE *f=openfile(file,"wb");setvbuf(f,NULL,_IOFBF,1<<20);
 fputs("id,origin,parent,white,black,transform,ply,limit,base_uses,expansion_uses,internal_tight,kind,total,proof_nodes,us,search_nodes,stop\n",f);
 for(int j=start;j<=end;j++){
  int k=jobs89[j];GraphNode *n=nodes89+k;GraphParent *p=parents89+n->sample;
  fprintf(f,"%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d\n",k,n->sample>=BASE_COUNT,p->number,coord[n->w],coord[n->b],n->view,n->ply,n->required,n->oldUses,n->newUses,!!n->parent,n->kind,n->total,n->tree,n->us,n->work,n->stopped);
 }
 done(f);
}
static void checkShard(int start,int end,const char *file,const char *binary,int replay){
 FILE *f=openfile(file,"r");char line[512],*r[24];CHECK(fgets(line,sizeof line,f));
 for(int j=start;j<=end;j++){
  int k=jobs89[j];GraphNode *n=nodes89+k;GraphParent *p=parents89+n->sample;
  CHECK(fgets(line,sizeof line,f)&&split89(line,r)==17&&atoi(r[0])==k);
  CHECK(atoi(r[1])==(n->sample>=BASE_COUNT)&&atoi(r[2])==p->number&&point(r[3])==n->w&&point(r[4])==n->b&&atoi(r[5])==n->view&&atoi(r[6])==n->ply&&atoi(r[7])==n->required&&atoi(r[8])==n->oldUses&&atoi(r[9])==n->newUses&&atoi(r[10])==!!n->parent);
  n->kind=atoi(r[11]);n->total=atoi(r[12]);n->tree=atoi(r[13]);n->us=(unsigned)strtoul(r[14],NULL,10);n->work=atoi(r[15]);n->stopped=atoi(r[16]);
  CHECK(n->kind<=3&&n->stopped<=2);
  if(n->kind){
   CHECK(n->total<=n->required&&n->us<=1000000&&!n->stopped&&n->tree>0&&n->total%2&&n->total>=n->ply);
   if(n->kind==1)CHECK(n->terminal&&n->total==n->ply&&n->tree==1);
   else CHECK(!n->terminal&&n->total>n->ply);
  }else CHECK(!n->total&&!n->tree&&!n->terminal);
 }
 CHECK(!fgets(line,sizeof line,f));done(f);
 if(!replay)return;
 f=openfile(binary,"rb");Trace t={0};t.active=1;U *seen=calloc(n89+1,1);CHECK(seen);
 for(;;){
  int k;CHECK(fread(&k,4,1,f)==1);if(!k)break;
  CHECK(k>0&&k<=n89&&nodes89[k].need&&!seen[k]++);GraphNode *n=nodes89+k;
  CHECK(n->kind==2||n->kind==3);
  t.n=0;t.last=decode83(f,&t,n->total-n->ply,1);
  CHECK(n->tree==1+treeNodes(&t,t.last)&&replay_win(&t,&n->board,1,n->kind-2,n->total-n->ply));
 }
 CHECK(fgetc(f)==EOF&&!ferror(f));done(f);
 for(int j=start;j<=end;j++){int k=jobs89[j];CHECK(seen[k]==(nodes89[k].kind>=2));}
 free(seen);free(t.v);printf("replayed %d..%d\n",start,end);
}
typedef struct {long long jobs,old,new,us,work,tree,maxus,maxtree;} Stats;
static void accum(Stats *s,GraphNode *n){
 s->jobs++;s->old+=n->oldUses;s->new+=n->newUses;s->us+=n->us;s->work+=n->work;s->tree+=n->tree;
 if(s->maxus<n->us)s->maxus=n->us;if(s->maxtree<n->tree)s->maxtree=n->tree;
}
static void statline(FILE *f,const char *label,Stats a){
 fprintf(f,"%s,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",label,a.jobs,a.old,a.new,a.us,a.work,a.tree,a.maxus,a.maxtree);
}
static const char *header89="category,unique,base_edges,extension_edges,sum_us,search_nodes,proof_nodes,max_us,max_proof_nodes\n";
static void report89(void){
 Stats kind[6]={0},times[8][3]={0},all={0};int maxid=0,maxtreeid=0,maxgood=0;
 FILE *pending=openfile(DIR89 "pending.csv","wb");
 fputs("id,origin,parent,path,ply,limit,base_uses,extension_uses,time_us,search_nodes,status\n",pending);
 for(int j=1;j<=njobs89;j++){
  int k=jobs89[j];GraphNode *n=nodes89+k;GraphParent *p=parents89+n->sample;
  int status=n->kind?n->kind:n->stopped==1?4:n->stopped==2?5:0;
  accum(&all,n);accum(&kind[status],n);
  int b=n->us<=1000?0:n->us<=10000?1:n->us<=100000?2:n->us<=250000?3:n->us<=500000?4:n->us<=1000000?5:6;
  accum(&times[b][0],n);accum(&times[b][n->kind?1:2],n);
  if(!maxid||n->us>nodes89[maxid].us)maxid=k;
  if(n->kind&&(!maxgood||n->us>nodes89[maxgood].us))maxgood=k;
  if(!maxtreeid||n->tree>nodes89[maxtreeid].tree)maxtreeid=k;
  if(!n->kind)fprintf(pending,"%d,%d,%d,%s %s %s,%d,%d,%d,%d,%u,%d,%s\n",k,n->sample>=BASE_COUNT,p->number,p->path,coord[rot[inv[p->pathView]][n->w]],coord[rot[inv[p->pathView]][n->b]],n->ply,n->required,n->oldUses,n->newUses,n->us,n->work,status==4?"timeout":status==5?"node_limit":"not_found");
 }
 done(pending);
 FILE *tight=openfile(DIR89 "tight.csv","wb");
 fputs("task,origin,parent,actual_path,limit,existing_child_origin,existing_child,existing_child_worst,time_us,VCT_total\n",tight);
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;
  for(int w=0;w<N;w++)if(p->limit[w]){
   GraphNode *n=nodes89+p->edges[w];if(!n->parent)continue;
   GraphParent *child=parents89+n->parent-1;if(p->limit[w]>=child->worst)continue;
   int t=inv[p->pathView];fprintf(tight,"%d,%d,%d,%s %s %s,%d,%d,%d,%d,%u,%d\n",p->edges[w],i>=BASE_COUNT,p->number,p->path,coord[rot[t][w]],coord[rot[t][p->move[w]]],p->limit[w],n->parent>BASE_COUNT,child->number,child->worst,n->us,n->total);
  }
 }
 done(tight);
 FILE *f=openfile(DIR89 "summary.csv","wb");fputs(header89,f);
 const char *label[]={"not_found","five","VCF","VCT","timeout","node_limit"};
 for(int i=0;i<6;i++)statline(f,label[i],kind[i]);statline(f,"total",all);done(f);
 f=openfile(DIR89 "timing.csv","wb");fputs(header89,f);
 const char *buckets[]={"<=1ms","1-10ms","10-100ms","100-250ms","250-500ms","500-1000ms",">1000ms"};
 for(int b=0;b<7;b++)for(int i=0;i<3;i++){char s[80];sprintf(s,"%s_%s",buckets[b],i==0?"all":i==1?"won":"failed");statline(f,s,times[b][i]);}
 done(f);
 f=openfile(DIR89 "parents.csv","wb");fputs("origin,parent,path,ply,cap,legal_white,passed_white,failed_white,independent_total\n",f);
 int local[2]={0},root=0;
 for(int ply=33;ply>=1;ply-=2)for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;if(p->ply!=ply)continue;
  int max=0,failed=0;
  for(int w=0;w<N;w++)if(p->limit[w]){
   GraphNode *n=nodes89+p->edges[w];int d=0;
   if(n->parent){GraphParent *child=parents89+n->parent-1;CHECK(child->ply==ply+2);if(child->verified&&child->verified<=p->limit[w])d=child->verified;}
   if(n->total&&n->total<=p->limit[w]&&(!d||n->total<d))d=n->total;
   if(!d)failed++;else if(d>max)max=d;
  }
  if(!failed){CHECK(max&&max<=p->cap);p->verified=max;local[i>=BASE_COUNT]++;}
  if(i==0)root=p->verified;
  fprintf(f,"%d,%d,%s,%d,%d,%d,%d,%d,%d\n",i>=BASE_COUNT,p->number,p->path,p->ply,p->cap,p->count,p->count-failed,failed,p->verified);
 }
 done(f);
 f=openfile(DIR89 "graph.csv","wb");
 fputs("base_parents,expansion_parents,base_edges,expansion_edges,internal_edges,leaf_edges,tight_edges,unique_jobs,unique_tight,local_base_parents,local_expansion_parents,root,max_time_id,max_success_time_id,max_tree_id\n",f);
 fprintf(f,"%d,%d,%lld,%lld,%lld,%lld,%lld,%d,%d,%d,%d,%d,%d,%d,%d\n",BASE_COUNT,p89-BASE_COUNT,baseEdges,extraEdges,internalEdges,leafEdges,tightEdges,njobs89,tightParents,local[0],local[1],root,maxid,maxgood,maxtreeid);done(f);
 printf("jobs=%lld five=%lld VCF=%lld VCT=%lld not_found=%lld timeout=%lld node_limit=%lld\n",all.jobs,kind[1].jobs,kind[2].jobs,kind[3].jobs,kind[0].jobs,kind[4].jobs,kind[5].jobs);
 printf("local parents base=%d expansion=%d root=%d max_us=%lld search=%lld tree=%lld\n",local[0],local[1],root,all.maxus,all.work,all.tree);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);long long tm;graph89();InitializeCriticalSection(&lock83);
 if(argc==2&&!strcmp(argv[1],"graph"))return 0;
 int reportOnly=argc==2&&!strcmp(argv[1],"report");int check=reportOnly||(argc==2&&!strcmp(argv[1],"check"));tm=ticks();long long solverTicks=0,replayTicks=0;
 for(int first=1,shard=1;first<=njobs89;first+=SHARD,shard++){
  int end=smaller(first+SHARD-1,njobs89);char csv[150],binary[150];names(shard,csv,binary);
  if(!check){
   begin89=first;end89=end;solved89=0;proof89=openfile(binary,"wb");long long st=ticks();pool(16,solve89);
   CHECK(finished==end-first+1);int zero=0;CHECK(fwrite(&zero,4,1,proof89)==1);done(proof89);saveShard(first,end,csv);solverTicks+=ticks()-st;
   printf("shard=%d success=%ld/%d cumulative_search_wall=%.3f\n",shard,solved89,end-first+1,solverTicks/(double)hz);
  }
  long long st=ticks();checkShard(first,end,csv,binary,!reportOnly);replayTicks+=ticks()-st;
 }
 report89();printf("batch wall=%.3f solver+write=%.3f replay=%.3f\n",(ticks()-tm)/(double)hz,solverTicks/(double)hz,replayTicks/(double)hz);
 if(!check){FILE *f=openfile(DIR89 "wall.csv","wb");fprintf(f,"search_write_s,replay_s,batch_s\n%.6f,%.6f,%.6f\n",solverTicks/(double)hz,replayTicks/(double)hz,(ticks()-tm)/(double)hz);done(f);}
 return 0;
}