#include "../v104/extensions.h"
static int firstGap4[LIM4];
#define BUCKET (1u<<24)
#define LIMITGROUP 7200000
#define LIMITEDGE 9000000
typedef struct {Q key;int first,next,win,link;} Choice4;
typedef struct {int src,next;U tr,flag;} Ref4;
static Choice4 *choices4;static Ref4 *refs4;
static int ngroup4,nref4,*hashes4,first4[34],count4[34],groupWin4[JOB4],len4[LIM4],high4[LIM4],nold4,ntree4;
static U reach4[LIM4],keep4[LIM4],before4[LIM4];
static int *arena4, oldjob4[JOB4],basew4[LIM4];
static Vertex *proposal4;
static void mark4(int ix){
 if(keep4[ix])return;
 CHECK(ix>=1&&ix<=top4&&raw4[ix].active);keep4[ix]=1;
 for(int w=0;w<N;w++)if(raw4[ix].to[w])mark4(raw4[ix].to[w]);
}
#include "extra.h"
static void loadpool4(void){
 loadjobs4();FILE *f=openfile(D4 "scratch_choices.bin","rb");
 CHECK(fread(direct4,sizeof(Answer),nums4,f)==nums4&&fread(tailfile4,4,nums4,f)==nums4&&fread(one4,4,nums4,f)==nums4&&fread(&top4,4,1,f)==1&&top4<MAXB4&&NG+top4<LIM4&&fread(src4,sizeof(Source4),top4+1,f)==top4+1);
 raw4=calloc(MAXB4,sizeof(Vertex));int *to=calloc((top4+1)*N,4);arena4=calloc(MAXB4*N,4);CHECK(raw4&&to&&arena4);
 for(int j=1;j<=top4;j++){Vertex *q=raw4+j;CHECK(fread(q,sizeof *q,1,f)==1&&fread(to+j*N,4,N,f)==N);q->to=to+j*N;}
 CHECK(fgetc(f)==EOF);done(f);
 extra104();add5();for(int t=0;t<initial4;t++){
  Trial *a=jobs4+t;CHECK(g[a->i].active&&g[a->i].m[a->w]==a->old);Board b=g[a->i].b;put(&b,1,a->w);CHECK(same(&b,&a->b));
  if(!direct4[t].total&&one4[t])mark4(one4[t]);
 }
 for(int j=1;j<=top4;j++)if(keep4[j]){
  int i=NG+j;g[i]=raw4[j];g[i].to=arena4+j*N;
  for(int w=0;w<N;w++)if(raw4[j].to[w])g[i].to[w]=NG+raw4[j].to[w];ntree4++;
 }
 for(int i=0;i<NG;i++)if(g[i].active){before4[i]=g[i].mx;basew4[i]=g[i].cost;}
 printf("tree pool=%d\n",ntree4);
}
static Board origboard4(int x){
 if(x<0)return jobs4[-1-x].b;Board b=g[x/N].b;put(&b,1,x%N);return b;
}
static int match4(int a,int t,int b,int u){
 Board x=origboard4(a),y=origboard4(b);x=turn(&x,compose[inv[u]][t]);return same(&x,&y);
}
static Hash boardhash4(Board b){
 Hash h={0};for(int c=0;c<2;c++)for(int i=0;i<4;i++){
  Q x=b.a[c][i];while(x){h=add(h,c,i*64+__builtin_ctzll(x));x&=x-1;}
 }return h;
}
static void index4(Hash h,int src,int d,int allow,int proposal){
 int t=smallest(h);Q key=h.h[t];int hs=(key^(key>>32))&(BUCKET-1);int k=hashes4[hs];
 while(k){Choice4 *p=choices4+k;Ref4 e=refs4[p->first];if(p->key==key&&match4(src,t,e.src,e.tr))break;k=p->next;}
 if(!k){
  if(!allow)return;k=++ngroup4;CHECK(k<LIMITGROUP);choices4[k]=(Choice4){key,0,hashes4[hs],0,first4[d]};first4[d]=k;count4[d]++;hashes4[hs]=k;
 }
 Choice4 *p=choices4+k;int j=++nref4;CHECK(j<LIMITEDGE);
 refs4[j]=(Ref4){src,p->first,t,proposal};p->first=j;
 if(src>=0&&src/N<NG)nold4++;
}
static void group4(void){
 hashes4=calloc(BUCKET,4);choices4=calloc(LIMITGROUP,sizeof *choices4);refs4=calloc(LIMITEDGE,sizeof *refs4);CHECK(hashes4&&choices4&&refs4);
 for(int t=0;t<nums4;t++){
  if(t>=initial4&&!direct4[t].total&&!(t>=start5&&one4[t]))continue;Trial *a=jobs4+t;int fresh=!!direct4[t].total||one4[t];
  index4(boardhash4(a->b),-1-t,a->ply,1,fresh?1:2);
 }
 for(int i=NG+1;i<=NG+top4;i++)if(g[i].active){
  Hash h=boardhash4(g[i].b);for(int w=0;w<N;w++)if(g[i].d[w])index4(add(h,1,w),i*N+w,g[i].ply+2,1,0);
 }
 for(int i=0;i<NG;i++)if(g[i].active&&count4[g[i].ply+2]){
  Hash h=boardhash4(g[i].b);for(int w=0;w<N;w++)if(g[i].d[w])index4(add(h,1,w),i*N+w,g[i].ply+2,0,0);
 }
 free(hashes4);printf("moves=%d responses=%d existing=%d\n",ngroup4,nref4,nold4);
}
typedef struct {int move,k,d,j,cost,span,size;} Pick4;
static Pick4 select4(int x){
 int m,k,d,j=0;
 if(x<0){
  int t=-x-1;Answer a=direct4[t];if(a.total){m=a.move;k=a.kind;d=a.total;}
  else {CHECK(one4[t]);j=NG+one4[t];m=src4[one4[t]].move;d=g[j].mx;k=8;}
 }else{
  Vertex *p=g+x/N;int w=x%N;m=p->m[w];k=p->kind[w];d=p->d[w];j=p->to[w];if(j<0)j=0;
 }
 CHECK(m<N&&d>0&&k>0);
 if(j){CHECK(g[j].active&&g[j].mx);return (Pick4){m,8,g[j].mx,j,g[j].cost,high4[j],len4[j]};}
 return (Pick4){m,k,d,0,k==4,0,0};
}
static int lower4(Pick4 a,Pick4 b,int olda,int oldb){
 if(a.cost!=b.cost)return a.cost<b.cost;
 if(a.size!=b.size)return a.size<b.size;
 if(a.d!=b.d)return a.d<b.d;
 return olda>oldb;
}
typedef struct {int i,w,src,j,group;U om,od,ok,frame;int oj;} Patch4;
static Patch4 *patch4;static int nchange4;
static int *origin4;
static void decide4(void){
 patch4=calloc(nold4+1,sizeof(Patch4));origin4=calloc((top4+1)*N,4);CHECK(patch4&&origin4);
 int modified=0,skip=0;
 for(int d=33;d>=3;d-=2){
  for(int k=first4[d];k;k=choices4[k].link){
   Choice4 *c=choices4+k;int need=0,win=0,oldbest=0;Pick4 best={0};
   for(int h=c->first;h;h=refs4[h].next){
    int x=refs4[h].src;if(x>=0&&x/N<NG){
     Pick4 a=select4(x);if(a.cost&&a.j&&a.span>need)need=a.span;
    }
   }
   for(int h=c->first;h;h=refs4[h].next){
    Ref4 r=refs4[h];int x=r.src;if(r.flag==2)continue;
    Pick4 a=select4(x);int prior=x>=0&&x/N<NG;
    if(a.cost&&(a.span<need||(!prior&&a.j>=NG&&firstGap4[a.j]<13&&need))){skip++;continue;}
    if(!win||lower4(a,best,prior,oldbest)){win=h;best=a;oldbest=prior;}
   }
   CHECK(win);Ref4 r=refs4[win];c->win=win;
   if(r.src<0)groupWin4[-1-r.src]=1;
   for(int h=c->first;h;h=refs4[h].next){
    Ref4 u=refs4[h];int x=u.src;if(x<0)continue;
    int i=x/N,w=x%N;Vertex *p=g+i;int tr=compose[inv[r.tr]][u.tr],m=rot[inv[tr]][best.move];
    if(i>=NG)origin4[(i-NG)*N+w]=k;
    CHECK(m<N&&w!=m&&free_at(&p->b,m));int j=p->to[w];int change=p->m[w]!=m||p->d[w]!=best.d||(j>0?j:0)!=best.j||(!best.j&&p->kind[w]!=best.k);
    if(i<NG&&change){
     CHECK(nchange4<nold4);patch4[nchange4++]=(Patch4){i,w,r.src,best.j,k,p->m[w],p->d[w],p->kind[w],tr,j};
    }
    if(change)modified++;
    p->m[w]=m;p->d[w]=best.d;p->kind[w]=best.k;p->to[w]=best.j;
   }
  }
  for(int i=0;i<=NG+top4;i++)if(g[i].active&&g[i].ply==d-2){
   Vertex *p=g+i;int mx=0,cost=0,height=0,early=99;long long steps=1;
   for(int w=0;w<N;w++)if(p->d[w]){
    int j=p->to[w];if(j>0){CHECK(g[j].ply==d);p->d[w]=g[j].mx;cost+=g[j].cost;if(early>firstGap4[j])early=firstGap4[j];steps+=len4[j];if(g[j].cost&&height<high4[j])height=high4[j];}
    else {if(p->kind[w]==4){cost++;early=d;}CHECK(j==0);}
    if(mx<p->d[w])mx=p->d[w];
   }
   CHECK(mx>=d&&mx<=33);p->mx=mx;p->cost=cost;firstGap4[i]=early;high4[i]=cost?height+1:0;len4[i]=steps>INT_MAX?INT_MAX:(int)steps;
  }
 }
 printf("policy changes=%d old changes=%d blocked early AI=%d root=%d weighted=%d\n",modified,nchange4,skip,g[0].mx,g[0].cost);
}
static void validate4(void){
 reach4[0]=1;int active=0,newnodes=0,raised=0,lower=0;
 long long paths=0,leaf=0,ai=0;int full=0,conflicts=0;
 FILE *f=openfile(V5 "parents.csv","wb");fputs("id,ply,before,after,local_only,ai_direct,default,normal\n",f);
 FILE *rm=openfile(V5 "removed.csv","wb");fputs("id,ply,original_bound\n",rm);
 for(int ply=1;ply<=31;ply+=2)for(int i=0;i<=NG+top4;i++)if(g[i].active&&g[i].ply==ply){
  Vertex *p=g+i;if(!reach4[i]){if(i<NG)fprintf(rm,"%d,%d,%d\n",i,ply,before4[i]);continue;}
  active++;newnodes+=i>=NG;full+=!p->cost;raised+=i<NG&&p->mx>before4[i];lower+=i<NG&&p->mx<before4[i];
  int freq[N]={0},def=0,dir=0,mx=0;
  for(int w=0;w<N;w++){
   CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   int m=p->m[w],d=p->d[w],j=p->to[w];paths++;CHECK(m<N&&m!=w&&free_at(&p->b,m)&&d%2&&d>=ply+2&&d<=p->mx&&p->mx<=33);
   Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);CHECK(!!five(&b,0,m)==(d==ply+2));if(d>mx)mx=d;
   freq[m]++;if(freq[m]>freq[def])def=m;
   if(j){CHECK(j>0&&g[j].active&&g[j].ply==ply+2&&g[j].mx==d);Board x,y;canonical84(b,&x);canonical84(g[j].b,&y);CHECK(same(&x,&y));reach4[j]=1;}
   else {leaf++;if(p->kind[w]==4){dir++;ai++;}}
  }
  CHECK(p->mx==mx);if(i>=NG||p->mx!=before4[i]||p->cost||basew4[i])fprintf(f,"%d,%d,%d,%d,%d,%d,%s,%d\n",i,ply,i<NG?before4[i]:0,mx,!p->cost,dir,coord[def],freq[def]);
 }
 done(f);done(rm);
 for(int k=1;k<=ngroup4;k++){
  int m=NONE;for(int h=choices4[k].first;h;h=refs4[h].next){
   Ref4 u=refs4[h];int x=u.src;if(x<0||!reach4[x/N])continue;int v=rot[u.tr][g[x/N].m[x%N]];if(m==NONE)m=v;else conflicts+=m!=v;
  }
 }
 CHECK(conflicts==0);printf("reachable=%d new=%d strictParents=%d increased=%d reduced=%d white=%lld leaves=%lld ai=%lld conflicts=%d\n",active,newnodes,full,raised,lower,paths,leaf,ai,conflicts);
 f=openfile(V5 "graph.csv","wb");fprintf(f,"parents,new_parents,strict_parents,raised,lowered,white,leaves,ai,conflicts,H8\n%d,%d,%d,%d,%d,%lld,%lld,%lld,%d,%d\n",active,newnodes,full,raised,lower,paths,leaf,ai,conflicts,g[0].mx);done(f);
}
static void save4(void){
 FILE *f=openfile(V5 "change.csv","wb");fputs("parent,white,previous,before,prior_link,reply,total,kind,child,source,transform\n",f);
 int nedit=0,ntail=0,nbranch=0,trigger=0,residual=0;
 for(int h=0;h<nchange4;h++){
  Patch4 a=patch4[h];int i=a.i,w=a.w;if(!reach4[i])continue;Vertex *p=g+i;nedit++;
  fprintf(f,"%d,%s,%s,%d,%d,%s,%d,%d,%d,%d,%d\n",i,coord[w],coord[a.om],a.od,a.oj>0?a.oj:0,coord[p->m[w]],p->d[w],p->kind[w],p->to[w],a.src,a.frame);
  if(a.src<0){ntail+=!a.j;nbranch+=!!a.j;}
 }
 done(f);
 FILE *src=openfile(V5 "origin.csv","wb");fputs("id,plan,part,record,task,start,end\n",src);
 for(int j=1;j<=top4;j++)if(keep4[j]){Source4 s=src4[j];fprintf(src,"%d,%s,%d,%d,%d,%ld,%ld\n",j+NG,s.origin==4?"hunt":s.origin==3?"special":s.origin?"sub":"cover",s.tid,s.id,s.t,s.at,s.end);}done(src);
 f=openfile(V5 "new.csv","wb");fputs("id,ply,total,black,white,default,normal,exceptions\n",f);
 FILE *reuse=openfile(V5 "adopt.csv","wb");fputs("node,w,source,transform\n",reuse);
 for(int i=NG+1;i<=NG+top4;i++)if(reach4[i]){
  Vertex *p=g+i;int n[N]={0},dm=0;
  for(int w=0;w<N;w++)if(p->d[w]){int m=p->m[w];n[m]++;if(n[m]>n[dm])dm=m;}
  fprintf(f,"%d,%d,%d,",i,p->ply,p->mx);board96(f,p->b);fprintf(f,",%s",coord[dm]);
  for(int ex=0;ex<2;ex++){
   int cnt=0;fputc(',',f);for(int w=0;w<N;w++)if(p->d[w]&&((p->m[w]!=dm)==ex)){
    int k=origin4[(i-NG)*N+w];CHECK(k>0);
    Ref4 r=refs4[choices4[k].win];if(r.src!=i*N+w){
     int h=choices4[k].first;while(h&&refs4[h].src!=i*N+w)h=refs4[h].next;CHECK(h);
     fprintf(reuse,"%d,%s,%d,%d\n",i,coord[w],r.src,compose[inv[r.tr]][refs4[h].tr]);
    }
    if(cnt++)fputc(' ',f);fprintf(f,"%s:",coord[w]);if(ex)fprintf(f,"%s:",coord[p->m[w]]);
    fprintf(f,"%d:%d",p->d[w],p->kind[w]);if(p->to[w])fprintf(f,":%d",p->to[w]);
   }
  }fputc(10,f);
 }
 done(f);done(reuse);
 f=openfile(V5 "impact.csv","wb");fputs("task,source,white,old,old_child,old_weight,new,new_child,new_weight,total,old_reachable,chosen\n",f);
 for(int t=0;t<nums4;t++){
  Trial a=jobs4[t];Vertex *p=g+a.i;int j=p->to[a.w];
  if(!a.depth)continue;
  if(a.depth==1&&a.weight>=100){trigger++;residual+=reach4[a.i]&&j==a.j&&g[j].cost>=100;}
  fprintf(f,"%d,%d,%s,%s,%d,%d,%s,%d,%d,%d,%d,%d\n",t,a.i,coord[a.w],coord[a.old],a.j,a.weight,coord[p->m[a.w]],j,j?g[j].cost:p->kind[a.w]==4,p->d[a.w],reach4[a.i],groupWin4[t]);
 }
 done(f);printf("edits=%d direct=%d subtree=%d highTasks=%d same_high=%d\n",nedit,ntail,nbranch,trigger,residual);
}
#ifndef MERGELIB
int main(void){SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();group4();decide4();validate4();save4();return 0;}
#endif
