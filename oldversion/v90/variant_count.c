#include "graph.h"
#define OUT90 D90 "variant/"
#define GROUPS90 128
typedef struct {
 int node;
 U ply,cap,max,def,move[N],total[N],kind[N],localD[N];
 int link[N];
} Book90;
typedef struct {
 Board board;
 int rep;
 U layer,w,b,cap,local,localKind,rapfi,prior;
} Leaf90;
static Book90 *books90;
static int *bookByNode;
static U *oldDef,*oldPatch,*activeBook,*activeOld;static int removedBook,supersededBook,supersededNode;
static FILE *bucket90[GROUPS90];
static long long leafRefs90,oldLinks90,newLinks90,internalReplaced90,defaultNext90,defaultTwice90;
static long long newNested90;
static long long leafUnique90,localUnique90,rapfiUnique90,priorUnique90,unknownUnique90;
static long long localKinds90[4],localRefs90,rapfiRefs90,priorRefs90,unknownRefs90;
static int active90,countShards90,freshMode90;
static void apply90(void){
 oldPatch=calloc((size_t)p89*N,1);CHECK(oldPatch);
 char line[512],*v[24];int n=0;
 for(int part=0;part<2;part++){
 FILE *f=fopen(part?OUT90 "upstream_replacements.csv":OUT90 "replacements.csv","r");if(!f){CHECK(part);continue;}CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(split89(line,v)==9);int layer=atoi(v[0]),id=atoi(v[1]),w=point(v[2]),old=point(v[3]),m=point(v[4]),before=atoi(v[5]),d=atoi(v[6]),kind=atoi(v[8]);
  int i=layer?(id>0&&id<=EXTRA_MAX?extMap[id]-1:-1):id;
  CHECK(i>=0&&i<p89&&w<N&&old<N&&m<N&&kind>=1&&kind<=4&&!oldPatch[(size_t)i*N+w]);
  GraphParent *p=parents89+i;CHECK(p->limit[w]==before&&p->move[w]==old&&d<=before&&d>=p->ply+2&&free_at(&p->board,m)&&m!=w&&(!nodes89[p->edges[w]].parent||nodes89[p->edges[w]].parent>BASE_COUNT));
  Board b=p->board;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);int won=five(&b,0,m),t;CHECK(won==(d==p->ply+2));b=canonical(b,&t);
  int k=findNode(b,1);GraphNode *a=nodes89+k;if(!a->ply){a->ply=p->ply+2;a->terminal=won;}else CHECK(a->ply==p->ply+2&&a->terminal==won);
  p->edges[w]=k;p->move[w]=m;p->limit[w]=d;oldPatch[(size_t)i*N+w]=kind;n++;
 }
 done(f);}
 for(int i=0;i<p89;i++){GraphParent *p=parents89+i;int max=0;for(int w=0;w<N;w++)if(p->limit[w]>max)max=p->limit[w];p->worst=max;}
 printf("old overrides=%d\n",n);
}
static void loadBook90(void){
 books90=calloc(TARGET_MAX,sizeof(Book90));bookByNode=calloc(n89+1,4);oldDef=calloc(p89,1);CHECK(books90&&bookByNode&&oldDef);
 memset(oldDef,NONE,p89);
 char line[65536],*v[24];FILE *f=openfile(SRC89 "wl_v87_reselected.csv","r");CHECK(fgets(line,sizeof line,f));
 for(int i=0;i<BASE_COUNT;i++){CHECK(fgets(line,sizeof line,f)&&split89(line,v)==13&&atoi(v[0])==i);oldDef[i]=point(v[9]);CHECK(oldDef[i]<N);}done(f);
 f=openfile(SRC89 "wl_v87_fill_vct1s_wb1.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(split89(line,v)==8);int j=atoi(v[0]);CHECK(j>0&&j<=EXTRA_MAX&&extMap[j]);oldDef[extMap[j]-1]=point(v[5]);CHECK(oldDef[extMap[j]-1]<N);}done(f);
 f=openfile(OUT90 "expansion_summary.csv","r");CHECK(fgets(line,sizeof line,f)&&fgets(line,sizeof line,f)&&split89(line,v)==20);
 int expected=atoi(v[1]);countShards90=atoi(v[19]);done(f);
 for(int shard=1;shard<=countShards90;shard++){
  char path[150];sprintf(path,OUT90 "expansion_%02d.csv",shard);f=openfile(path,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(split89(line,v)==9);int id=atoi(v[0]),k=atoi(v[1]);CHECK(id>0&&id<TARGET_MAX&&k>0&&k<=n89&&!bookByNode[k]&&!books90[id].node);
   Book90 *b=books90+id;GraphNode *n=nodes89+k;bookByNode[k]=id;b->node=k;b->ply=atoi(v[2]);b->cap=atoi(v[3]);b->max=atoi(v[4]);b->def=point(v[6]);
   CHECK(n->need&&!n->terminal&&b->ply==n->ply&&b->cap==n->required&&b->max<=b->cap&&b->def<N&&atoi(v[5])==N-b->ply);
   int count=0,max=0;
   for(int j=7;j<=8;j++){
    const char *s=v[j];while(*s){
     int w=token76(&s);CHECK(*s++==':'&&!b->total[w]);int m=b->def;
     if(j==8){m=token76(&s);CHECK(*s++==':'&&m!=b->def);}
     char *end;int d=strtol(s,&end,10);CHECK(*end++==':');int kind=strtol(end,&end,10);s=end+(*end==' ');
     CHECK(d>=b->ply+2&&d<=b->cap&&d%2&&kind>=1&&kind<=5&&free_at(&n->board,w)&&free_at(&n->board,m)&&w!=m);
     Board q=n->board;put(&q,1,w);CHECK(!five(&q,1,w));put(&q,0,m);CHECK(!!five(&q,0,m)==(d==b->ply+2));
     b->move[w]=m;b->total[w]=d;b->kind[w]=kind;count++;if(d>max)max=d;
    }
   }
   CHECK(count==N-b->ply&&max==b->max);for(int w=0;w<N;w++)CHECK(!!b->total[w]==!!free_at(&n->board,w));active90++;
  }
  done(f);
 }
 CHECK(active90==expected);
 f=fopen(OUT90 "branchfix.csv","r");
 if(f){
  CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(split89(line,v)==10);int id=atoi(v[0]);CHECK(id>0&&id<TARGET_MAX&&!books90[id].node);
   Book90 *b=books90+id;Board z={0};int count=0;for(int color=0;color<2;color++){const char *p=v[1+color];while(*p){int m=token76(&p);put(&z,color,m);count++;}}
   int t;Board can=canonical(z,&t);CHECK(same(&z,&can));int k=findNode(can,0);CHECK(k>0);
   if(bookByNode[k]){int old=bookByNode[k];supersededBook=old;supersededNode=k;books90[old].node=0;active90--;}
   bookByNode[k]=id;b->node=k;b->ply=atoi(v[3]);b->cap=atoi(v[4]);b->max=atoi(v[5]);b->def=point(v[7]);CHECK(count==b->ply&&b->max<=b->cap&&b->def<N&&atoi(v[6])==N-b->ply&&!nodes89[k].terminal);
   int legal=0,mx=0;
   for(int j=8;j<=9;j++){const char *s=v[j];while(*s){
    int w=token76(&s);CHECK(*s++==':'&&!b->total[w]);int m=b->def;if(j==9){m=token76(&s);CHECK(*s++==':'&&m!=b->def);}
    char *end;int d=strtol(s,&end,10);CHECK(*end++==':');int kind=strtol(end,&end,10);s=end+(*end==' ');
    CHECK(d>=b->ply+2&&d<=b->cap&&d%2&&kind>=1&&kind<=5&&free_at(&z,w)&&free_at(&z,m)&&w!=m);
    Board q=z;put(&q,1,w);CHECK(!five(&q,1,w));put(&q,0,m);CHECK(!!five(&q,0,m)==(d==b->ply+2));
    b->move[w]=m;b->total[w]=d;b->kind[w]=kind;legal++;if(d>mx)mx=d;
   }}
   CHECK(legal==N-b->ply&&mx==b->max);for(int w=0;w<N;w++)CHECK(!!b->total[w]==!!free_at(&z,w));active90++;
  }done(f);
 }
 for(int i=0;i<p89;i++){int freq[N]={0},top=0,def=NONE;GraphParent *p=parents89+i;for(int w=0;w<N;w++)if(p->limit[w]){int m=p->move[w];if(++freq[m]>top){top=freq[m];def=m;}}int change=0;for(int w=0;w<N;w++)change+=!!oldPatch[(size_t)i*N+w];if(change){if(freq[oldDef[i]]==top)def=oldDef[i];oldDef[i]=def;}}
}
static int linked90(int node,int limit){
 if(!node)return 0;
 int id=bookByNode[node];if(id&&books90[id].max<=limit)return 2;
 GraphNode *n=nodes89+node;if(n->parent&&parents89[n->parent-1].worst<=limit)return 1;
 return 0;
}
static void markReach90(int k,int cap){
 int link=linked90(k,cap);if(link==1)activeOld[nodes89[k].parent-1]=1;else if(link==2)activeBook[bookByNode[k]]=1;
}
static void reachable90(void){
 activeBook=calloc(TARGET_MAX,1);activeOld=calloc(p89,1);CHECK(activeBook&&activeOld);activeOld[0]=1;
 for(int ply=1;ply<=33;ply+=2){
  for(int i=0;i<p89;i++)if(activeOld[i]&&parents89[i].ply==ply){
   GraphParent *p=parents89+i;int id=bookByNode[p->node];if(id){CHECK(books90[id].max<=p->cap);activeBook[id]=1;continue;}
   for(int w=0;w<N;w++)if(p->limit[w])markReach90(p->edges[w],p->limit[w]);
  }
  for(int i=1;i<TARGET_MAX;i++)if(books90[i].node&&activeBook[i]&&books90[i].ply==ply){
   Book90 *p=books90+i;GraphNode *n=nodes89+p->node;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&n->board,t);
   for(int w=0;w<N;w++)if(p->total[w]){
    int m=p->move[w],d=p->total[w];Board best={0};
    for(int t=0;t<8;t++){Board z=views[t];int a=rot[t][w],b=rot[t][m];z.a[1][a>>6]|=(Q)1<<(a&63);z.a[0][b>>6]|=(Q)1<<(b&63);if(!t||memcmp(&z,&best,sizeof z)<0)best=z;}
    int k=findNode(best,0);if(k)markReach90(k,d);
   }
  }
 }
 FILE *f=openfile(OUT90 "inactive.csv","wb");fputs("parent,node89\n",f);if(supersededBook)fprintf(f,"%d,%d\n",supersededBook,supersededNode);
 int active=0;long long edges=0,defaults=0;
 for(int i=1;i<TARGET_MAX;i++)if(books90[i].node){
  if(activeBook[i]){active++;edges+=N-books90[i].ply;for(int w=0;w<N;w++)if(books90[i].total[w]&&books90[i].move[w]==books90[i].def)defaults++;}
  else{fprintf(f,"%d,%d\n",i,books90[i].node);bookByNode[books90[i].node]=0;books90[i].node=0;removedBook++;}
 }
 done(f);CHECK(active+removedBook==active90);
 f=openfile(OUT90 "inactive_old.csv","wb");fputs("layer,parent\n",f);int oldGone=0,oldRepresented=0;
 for(int i=0;i<p89;i++)if(!activeOld[i]){
  if(bookByNode[parents89[i].node]){oldRepresented++;continue;}
  CHECK(i>=BASE_COUNT);fprintf(f,"1,%d\n",parents89[i].number);oldGone++;
 }
 done(f);
 f=openfile(OUT90 "active_summary.csv","wb");fputs("admitted,reachable,removed,white_edges,default_edges,removed_old,represented_old\n",f);fprintf(f,"%d,%d,%d,%lld,%lld,%d,%d\n",active90,active,removedBook,edges,defaults,oldGone,oldRepresented);done(f);
 printf("reachable expansions=%d removed=%d old gone=%d old represented=%d\n",active,removedBook,oldGone,oldRepresented);
 f=openfile(OUT90 "branchfix_active.csv","wb");fputs("parent,node89,ply,limit,total,legal,default_black,default_white_total_kind,exception_white_black_total_kind\n",f);
 for(int i=119179;i<TARGET_MAX;i++)if(books90[i].node){
  Book90 *p=books90+i;fprintf(f,"%d,%d,%d,%d,%d,%d,%s,",i,p->node,p->ply,p->cap,p->max,N-p->ply,coord[p->def]);int n=0;
  for(int w=0;w<N;w++)if(p->total[w]&&p->move[w]==p->def)fprintf(f,"%s%s:%d:%d",n++?" ":"",coord[w],p->total[w],p->kind[w]);fputc(',',f);n=0;
  for(int w=0;w<N;w++)if(p->total[w]&&p->move[w]!=p->def)fprintf(f,"%s%s:%s:%d:%d",n++?" ":"",coord[w],coord[p->move[w]],p->total[w],p->kind[w]);fputc(10,f);
 }done(f);
}
static void leafWrite(Leaf90 *r){
 Q h=hash64(r->board);int part=(int)(h>>(64-7));CHECK(part>=0&&part<GROUPS90);
 CHECK(fwrite(r,sizeof *r,1,bucket90[part])==1);leafRefs90++;
}
static void collect90(void){
 for(int i=0;i<GROUPS90;i++){char path[150];sprintf(path,OUT90 "work_leaf_%03d.bin",i);bucket90[i]=openfile(path,"wb");setvbuf(bucket90[i],NULL,_IOFBF,1<<17);}
 U *oldViaDefault=calloc(p89,1);CHECK(oldViaDefault);
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;CHECK(oldDef[i]<N);if(!activeOld[i])continue;
  for(int w=0;w<N;w++)if(p->limit[w]&&p->move[w]==oldDef[i]){
   GraphNode *n=nodes89+p->edges[w];if(n->parent&&parents89[n->parent-1].worst<=p->limit[w])oldViaDefault[n->parent-1]=1;
  }
 }
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;if(!activeOld[i])continue;if(bookByNode[p->node]){internalReplaced90++;continue;}
  for(int w=0;w<N;w++)if(p->limit[w]){
   int k=p->edges[w],d=p->limit[w],link=linked90(k,d);GraphNode *n=nodes89+k;
   if(link){
    oldLinks90++;
    if(link==2&&p->move[w]==oldDef[i]){defaultNext90++;if(oldViaDefault[i])defaultTwice90++;}
    continue;
   }
   Leaf90 r={0};r.board=n->board;r.rep=k;r.layer=i>=BASE_COUNT?1:0;r.w=w;r.b=p->move[w];r.cap=d;
   if(n->terminal){
    long long start=ticks();int won=0;for(int m=0;m<N;m++)if(has(&n->board,0,m)&&five(&n->board,0,m)){won=1;break;}
    CHECK(won);if(micro90(start)<=100000){r.local=n->ply;r.localKind=1;}
   }else if(n->kind&&n->us<=100000&&n->total<=d){r.local=n->total;r.localKind=n->kind;}
   int patch=oldPatch[(size_t)i*N+w];if(patch&&patch<=3){if(!r.local||d<r.local){r.local=d;r.localKind=patch;}}else if(patch==4)r.rapfi=d;else r.prior=d;leafWrite(&r);
  }
 }
 free(oldViaDefault);
 for(int i=1;i<TARGET_MAX;i++)if(books90[i].node){
  Book90 *p=books90+i;GraphNode *n=nodes89+p->node;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&n->board,t);
  for(int w=0;w<N;w++)if(p->total[w]){
   int b=p->move[w],d=p->total[w],kind=p->kind[w];Board best={0};
   for(int t=0;t<8;t++){Board z=views[t];int tw=rot[t][w],tb=rot[t][b];z.a[1][tw>>6]|=(Q)1<<(tw&63);z.a[0][tb>>6]|=(Q)1<<(tb&63);if(!t||memcmp(&z,&best,sizeof z)<0)best=z;}
   int k=findNode(best,0),link=linked90(k,d);if(link){newLinks90++;if(link==2&&b==p->def)newNested90++;p->link[w]=link==2?-bookByNode[k]:nodes89[k].parent;continue;}
   Leaf90 r={0};r.board=best;r.rep=i;r.layer=2;r.w=w;r.b=b;r.cap=d;
   if(kind<=3){r.local=d;r.localKind=kind;}else if(kind==4)r.rapfi=d;else r.prior=d;
   if(k){GraphNode *a=nodes89+k;if(a->kind&&a->us<=100000&&a->total<=d&&(!r.local||a->total<r.local)){r.local=a->total;r.localKind=a->kind;}}
   p->localD[w]=r.local;leafWrite(&r);
  }
  if(!(i%10000))printf("collect parent=%d leaf refs=%lld\n",i,leafRefs90);
 }
 for(int i=0;i<GROUPS90;i++)done(bucket90[i]);
 printf("cutoff refs=%lld internal old=%lld new=%lld replaced=%lld consecutive default links=%lld triple=%lld\n",leafRefs90,oldLinks90,newLinks90,internalReplaced90,defaultNext90,defaultTwice90);
}
static void rollup90(void){
 U *old=calloc(p89,1),*oldLocal=calloc(p89,1),*fresh=calloc(TARGET_MAX,1),*freshLocal=calloc(TARGET_MAX,1);CHECK(old&&oldLocal&&fresh&&freshLocal);
 FILE *f=openfile(OUT90 "rollup.csv","wb");fputs("layer,parent,node89,ply,cap,hybrid_total,local_total\n",f);
 int fullOld=0,fullNew=0;
 for(int ply=33;ply>0;ply-=2){
  for(int i=1;i<TARGET_MAX;i++)if(books90[i].node&&books90[i].ply==ply){
   Book90 *p=books90+i;int mx=0,lx=0,fail=0;
   for(int w=0;w<N;w++)if(p->total[w]){
    int d=p->total[w],l=p->localD[w],link=p->link[w];
    if(link<0){d=fresh[-link];l=freshLocal[-link];}else if(link>0){d=old[link-1];l=oldLocal[link-1];}
    CHECK(d&&d<=p->total[w]);if(d>mx)mx=d;if(l&&l<=p->total[w]){if(l>lx)lx=l;}else fail++;
   }
   CHECK(mx<=p->cap&&mx>0);fresh[i]=mx;if(!fail){freshLocal[i]=lx;fullNew++;}
   fprintf(f,"2,%d,%d,%d,%d,%d,%d\n",i,p->node,ply,p->cap,mx,freshLocal[i]);
  }
  for(int i=0;i<p89;i++)if(activeOld[i]&&parents89[i].ply==ply){
   GraphParent *p=parents89+i;int mx=0,lx=0,fail=0,rep=bookByNode[p->node];
   if(rep){mx=fresh[rep];lx=freshLocal[rep];fail=!lx;CHECK(mx<=p->cap&&mx>0);}
   else for(int w=0;w<N;w++)if(p->limit[w]){
    int k=p->edges[w],d=p->limit[w],l=0,link=linked90(k,d);GraphNode *n=nodes89+k;
    if(link==2){d=fresh[bookByNode[k]];l=freshLocal[bookByNode[k]];}else if(link==1){d=old[n->parent-1];l=oldLocal[n->parent-1];}
    else if(n->terminal)l=n->ply;else if(oldPatch[(size_t)i*N+w]&&oldPatch[(size_t)i*N+w]<=3)l=d;else if(n->kind&&n->us<=100000&&n->total<=d)l=n->total;
    CHECK(d&&d<=p->limit[w]);if(d>mx)mx=d;if(l&&l<=p->limit[w]){if(l>lx)lx=l;}else fail++;
   }
   CHECK(mx<=p->cap&&mx>0);old[i]=mx;if(!fail){oldLocal[i]=lx;fullOld++;}
   fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",i>=BASE_COUNT,p->number,p->node,ply,p->cap,mx,oldLocal[i]);
  }
 }
 done(f);printf("root hybrid=%d root local=%d complete local old=%d new=%d\n",old[0],oldLocal[0],fullOld,fullNew);
 f=openfile(OUT90 "root_summary.csv","wb");fputs("hybrid_root,local_root,local_old_parents,local_new_parents\n",f);fprintf(f,"%d,%d,%d,%d\n",old[0],oldLocal[0],fullOld,fullNew);done(f);
 free(old);free(oldLocal);free(fresh);free(freshLocal);
}
static int cmpLeaf(const void *x,const void *y){return memcmp(&((const Leaf90*)x)->board,&((const Leaf90*)y)->board,sizeof(Board));}
static int minTotal(int a,int b){return !a?b:!b?a:smaller(a,b);}
typedef struct {
 long long unique,refs,local,rapfi,prior,unknown,localRefs,rapfiRefs,priorRefs,unknownRefs,kinds[4];
 long long newUnique,newLocal,newRapfi,newPrior,newUnknown,newRefs;
 long long fresh[6],freshUs,freshWork,freshTree,freshMaxUs,freshMaxTree,freshOver100;
} LeafStats90;
static LeafStats90 groupStats90[GROUPS90];
static int freshProof90(Search *q,const Board *b,int cap,unsigned *us,int *kind,unsigned *work,int *tree,int *stop){
 long long start=ticks();q->deadline=start+hz/10-hz/1000;
 setup(q,b);CHECK(!q->len[30]);
 int ply=0;for(int k=0;k<2;k++)for(int j=0;j<4;j++)ply+=__builtin_popcountll(b->a[k][j]);
 int total=0;*kind=*tree=*stop=0;*work=0;
 if(q->len[5]){total=ply;*kind=1;*tree=1;}
 for(int t=0;t<2&&!total&&cap>ply;t++){
  q->vct=t;q->left=t?100000000:14000;q->cut=q->used=0;
  int depth=cap-ply,horizon=t&&depth>12?6:depth;
  for(;;){
   int d=white(q,horizon,NULL,1);
   if(d>=0){CHECK(d<=depth&&replay_win(&q->tr,b,1,t,d));total=ply+d;*kind=t+2;break;}
   if(q->cut||horizon==depth)break;
   horizon=smaller(horizon+6,depth);
  }
  *work+=q->used;
  if(!total&&ticks()>=q->deadline){*stop=1;break;}
  if(!total&&t&&q->cut)*stop=2;
 }
 if(total&&*kind>1)*tree=1+tree90(&q->tr,q->tr.last);
 long long time=micro90(start);*us=(unsigned)time;
 if(time>100000){*stop=1;total=*kind=*tree=0;}
 if(total){CHECK(total<=cap&&total>=ply&&total%2&&*us<=100000&&*tree>0);*stop=0;}
 return total;
}
static unsigned __stdcall bucketWorker90(void *arg){
 (void)arg;
 for(;;){
  int group=InterlockedIncrement(&cur);if(group>=GROUPS90)break;
  char path[150],statusPath[150];sprintf(path,OUT90 "work_leaf_%03d.bin",group);
  FILE *f=openfile(path,"rb");CHECK(!fseek(f,0,SEEK_END));long long bytes=ftell(f);CHECK(bytes>=0&&bytes%sizeof(Leaf90)==0);CHECK(!fseek(f,0,SEEK_SET));
  size_t n=(size_t)(bytes/sizeof(Leaf90));Leaf90 *a=malloc((n?n:1)*sizeof(Leaf90));CHECK(a&&fread(a,sizeof(Leaf90),n,f)==n);done(f);
  qsort(a,n,sizeof(Leaf90),cmpLeaf);sprintf(statusPath,OUT90 "work_status_%03d.csv",group);FILE *out=openfile(statusPath,"wb");setvbuf(out,NULL,_IOFBF,1<<20);
  LeafStats90 *g=groupStats90+group;Search *q=freshMode90?workspace():NULL;FILE *proof=NULL;char proofName[150];if(freshMode90){sprintf(proofName,OUT90 "fresh_%03d.proof",group);proof=openfile(proofName,"wb");setvbuf(proof,NULL,_IOFBF,1<<20);}
  for(size_t i=0;i<n;){
   size_t j=i+1,representative=i;int cap=a[i].cap,local=a[i].local,localKind=a[i].localKind,rapfi=a[i].rapfi,prior=a[i].prior;
   long long newRefs=a[i].layer==2;
   while(j<n&&same(&a[i].board,&a[j].board)){
    newRefs+=a[j].layer==2;
    if(a[j].cap<cap){cap=a[j].cap;representative=j;}
    if(a[j].local&&(!local||a[j].local<local)){local=a[j].local;localKind=a[j].localKind;}
    rapfi=minTotal(rapfi,a[j].rapfi);prior=minTotal(prior,a[j].prior);j++;
   }
   int freshKind=0,ftotal=0,ftree=0,fstop=0;unsigned fus=0,fwork=0;
   if(freshMode90){
    ftotal=freshProof90(q,&a[i].board,cap,&fus,&freshKind,&fwork,&ftree,&fstop);
    int outcome=freshKind?freshKind:fstop==1?4:fstop==2?5:0;g->fresh[outcome]++;g->freshUs+=fus;g->freshWork+=fwork;g->freshTree+=ftree;
    if(fus>g->freshMaxUs)g->freshMaxUs=fus;if(ftree>g->freshMaxTree)g->freshMaxTree=ftree;if(fus>100000)g->freshOver100++;
    if(ftotal&&(!local||ftotal<local)){local=ftotal;localKind=freshKind;}
    if(freshKind>=2){unsigned pos=(unsigned)i;CHECK(fwrite(&pos,4,1,proof)==1);U d=ftotal,kind=freshKind,c=cap;CHECK(fwrite(&d,1,1,proof)==1&&fwrite(&kind,1,1,proof)==1&&fwrite(&c,1,1,proof)==1);encode83(proof,&q->tr,q->tr.last);}
   }
   int status=0;
   if(local&&local<=cap){status=localKind;g->local++;g->kinds[status]++;g->localRefs+=j-i;}
   else if(rapfi&&rapfi<=cap){status=4;g->rapfi++;g->rapfiRefs+=j-i;}
   else if(prior&&prior<=cap){status=5;g->prior++;g->priorRefs+=j-i;}
   else{g->unknown++;g->unknownRefs+=j-i;}
   if(newRefs){g->newUnique++;g->newRefs+=newRefs;if(status>=1&&status<=3)g->newLocal++;else if(status==4)g->newRapfi++;else if(status==5)g->newPrior++;else g->newUnknown++;}
   Leaf90 *r=&a[representative];fprintf(out,"%d,%d,%s,%s,%d,%d,%d,%d,%d,%llu,%d,%llu,%d,%d,%u,%u,%d,%d\n",r->layer,r->rep,coord[r->w],coord[r->b],cap,local,rapfi,prior,status,(unsigned long long)(j-i),group,(unsigned long long)i,freshKind,ftotal,fus,fwork,ftree,fstop);
   g->unique++;g->refs+=j-i;i=j;
  }
  done(out);
  if(freshMode90){
   unsigned end=UINT_MAX;CHECK(fwrite(&end,4,1,proof)==1);done(proof);proof=openfile(proofName,"rb");Trace tr={0};tr.active=1;
   long long replay=0;for(;;){
    unsigned pos;CHECK(fread(&pos,4,1,proof)==1);if(pos==UINT_MAX)break;CHECK(pos<n);
    int d=get83(proof),kind=get83(proof),cap=get83(proof),ply=0;CHECK(kind>=2&&kind<=3&&d<=cap);
    for(int k=0;k<2;k++)for(int j=0;j<4;j++)ply+=__builtin_popcountll(a[pos].board.a[k][j]);
    tr.n=0;tr.last=decode83(proof,&tr,d-ply,1);CHECK(replay_win(&tr,&a[pos].board,1,kind-2,d-ply));replay++;
   }
   CHECK(fgetc(proof)==EOF&&!ferror(proof)&&replay==g->fresh[2]+g->fresh[3]);done(proof);free(tr.v);release(q);
  }
  free(a);CHECK(DeleteFileA(path));
  int count=InterlockedIncrement(&finished);if(!(count%16))printf("leaf buckets=%d/%d\n",count,GROUPS90);
 }
 return 0;
}
static void counts90(void){
 long long start=ticks();pool90(freshMode90?20:16,bucketWorker90);CHECK(finished==GROUPS90);
 FILE *out=NULL;int shard=0;long long fresh[6]={0},freshUs=0,freshWork=0,freshTree=0,freshMaxUs=0,freshMaxTree=0,freshOver100=0;long long refs=0,newUnique=0,newLocal=0,newRapfi=0,newPrior=0,newUnknown=0,newRefs=0;
 for(int group=0;group<GROUPS90;group++){
  LeafStats90 *g=groupStats90+group;localUnique90+=g->local;rapfiUnique90+=g->rapfi;priorUnique90+=g->prior;unknownUnique90+=g->unknown;
  localRefs90+=g->localRefs;rapfiRefs90+=g->rapfiRefs;priorRefs90+=g->priorRefs;unknownRefs90+=g->unknownRefs;refs+=g->refs;
  for(int i=1;i<=3;i++)localKinds90[i]+=g->kinds[i];newUnique+=g->newUnique;newLocal+=g->newLocal;newRapfi+=g->newRapfi;newPrior+=g->newPrior;newUnknown+=g->newUnknown;newRefs+=g->newRefs;for(int f=0;f<6;f++)fresh[f]+=g->fresh[f];freshUs+=g->freshUs;freshWork+=g->freshWork;freshTree+=g->freshTree;freshOver100+=g->freshOver100;if(g->freshMaxUs>freshMaxUs)freshMaxUs=g->freshMaxUs;if(g->freshMaxTree>freshMaxTree)freshMaxTree=g->freshMaxTree;
  char path[150],line[256];sprintf(path,OUT90 "work_status_%03d.csv",group);FILE *f=openfile(path,"r");long long rows=0;
  while(fgets(line,sizeof line,f)){
   if(!(leafUnique90%1000000)){
    if(out)done(out);char name[150];sprintf(name,OUT90 "leaf_status_%02d.csv",++shard);out=openfile(name,"wb");setvbuf(out,NULL,_IOFBF,1<<20);
    fputs("representative_layer,id,white,black,limit,local_total,rapfi_total,prior_total,status,references,bucket,record,fresh_kind,fresh_total,fresh_us,fresh_work,fresh_tree,fresh_stop\n",out);
   }
   fputs(line,out);rows++;leafUnique90++;
  }
  done(f);CHECK(rows==g->unique&&DeleteFileA(path));
 }
 if(out)done(out);CHECK(refs==leafRefs90&&localUnique90+rapfiUnique90+priorUnique90+unknownUnique90==leafUnique90);
 FILE *f=openfile(OUT90 "leaf_summary.csv","wb");
 fputs("unique_leaves,actual_cutoff_paths,local_total,terminal,VCF,VCT,new_Rapfi,prior_hybrid,unverified,local_paths,rapfi_paths,prior_paths,unverified_paths,old_internal_links,new_internal_links,replaced_internal_parents,default_to_default,three_default_links\n",f);
 fprintf(f,"%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",leafUnique90,leafRefs90,localUnique90,localKinds90[1],localKinds90[2],localKinds90[3],rapfiUnique90,priorUnique90,unknownUnique90,localRefs90,rapfiRefs90,priorRefs90,unknownRefs90,oldLinks90,newLinks90,internalReplaced90,defaultNext90,defaultTwice90);done(f);
 if(freshMode90){
  CHECK(fresh[0]+fresh[1]+fresh[2]+fresh[3]+fresh[4]+fresh[5]==leafUnique90);
  FILE *ff=openfile(OUT90 "fresh_summary.csv","wb");fputs("not_found,five,VCF,VCT,timeout,node_limit,sum_us,search_nodes,proof_nodes,max_us,max_tree,over_100ms,wall_s\n",ff);fprintf(ff,"%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%.3f\n",fresh[0],fresh[1],fresh[2],fresh[3],fresh[4],fresh[5],freshUs,freshWork,freshTree,freshMaxUs,freshMaxTree,freshOver100,(ticks()-start)/(double)hz);done(ff);
  printf("fresh fast=%lld missing=%lld timeout=%lld wall=%.3f\n",fresh[1]+fresh[2]+fresh[3],fresh[0]+fresh[5],fresh[4],(ticks()-start)/(double)hz);
 }
 FILE *nf=openfile(OUT90 "new_leaf_summary.csv","wb");fputs("unique_with_new_reference,actual_new_cutoffs,local,rapfi,prior,unverified,new_default_to_default\n",nf);fprintf(nf,"%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",newUnique,newRefs,newLocal,newRapfi,newPrior,newUnknown,newNested90);done(nf);
 printf("leaves=%lld local=%lld new Rapfi=%lld prior=%lld missing=%lld paths=%lld\n",leafUnique90,localUnique90,rapfiUnique90,priorUnique90,unknownUnique90,leafRefs90);
}
int main(int argc,char **argv){setbuf(stdout,NULL);freshMode90=argc==2&&!strcmp(argv[1],"fresh");graph89();getPrevious();apply90();loadBook90();reachable90();collect90();rollup90();counts90();return 0;}
