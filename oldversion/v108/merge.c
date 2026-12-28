#include "input.h"
static int initial4;
#undef MAXB4
#define MAXB4 102000
static Source4 origins8[MAXB4];
#define src4 origins8
#undef D4
#undef LIM4
#undef NG
#define D4 "map/v108/"
#define NG 1454726
#define LIM4 (NG+MAXB4+1)
#undef JOB4
#define JOB4 720000
static Answer hits7[JOB4];
#define direct4 hits7
static int firstGap4[LIM4];
#define BUCKET (1u<<24)
#define LIMITGROUP 24000000
#define LIMITEDGE 32000000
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
  if(!one4[t]&&!direct4[t].total)continue;Trial *a=jobs4+t;int fresh=!!direct4[t].total||one4[t];
  index4(boardhash4(a->b),-1-t,a->ply,1,fresh?1:2);
 }
 for(int i=NG+1;i<=NG+top4;i++)if(g[i].active){
  Hash h=boardhash4(g[i].b);for(int w=0;w<N;w++)if(g[i].d[w])index4(add(h,1,w),i*N+w,g[i].ply+2,1,0);
 }
 // Seed every legacy position whose white responses disagree under D4.
 FILE*seed8=openfile(D4 "legacy.csv","rb");char line8[256],*v8[10];CHECK(fgets(line8,sizeof line8,seed8));
 U*indexed8=calloc((size_t)NG*N,1);CHECK(indexed8);int loaded8=0;
 while(fgets(line8,sizeof line8,seed8)){
  CHECK(fields76(line8,v8)==6);int i=atoi(v8[3]),w=point(v8[4]);
  CHECK(i>=0&&i<NG&&g[i].active&&w<N&&g[i].d[w]);if(indexed8[i*N+w])continue;
  indexed8[i*N+w]=1;loaded8++;index4(add(boardhash4(g[i].b),1,w),i*N+w,g[i].ply+2,1,0);
 }done(seed8);CHECK(loaded8==88711);
 for(int i=0;i<NG;i++)if(g[i].active&&count4[g[i].ply+2]){
  Hash h=boardhash4(g[i].b);for(int w=0;w<N;w++)if(g[i].d[w]&&!indexed8[i*N+w])index4(add(h,1,w),i*N+w,g[i].ply+2,0,0);
 }
 free(indexed8);free(hashes4);printf("moves=%d responses=%d existing=%d\n",ngroup4,nref4,nold4);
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
    if(a.cost&&(!prior&&a.j>=NG&&firstGap4[a.j]<15)){skip++;continue;}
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
 FILE *f=openfile(D4 "parents.csv","wb");fputs("id,ply,before,after,local_only,ai_direct,default,normal\n",f);
 FILE *rm=openfile(D4 "removed.csv","wb");fputs("id,ply,original_bound\n",rm);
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
 f=openfile(D4 "graph.csv","wb");fprintf(f,"parents,new_parents,strict_parents,raised,lowered,white,leaves,ai,conflicts,H8\n%d,%d,%d,%d,%d,%lld,%lld,%lld,%d,%d\n",active,newnodes,full,raised,lower,paths,leaf,ai,conflicts,g[0].mx);done(f);
}
static void save4(void){
 FILE *f=openfile(D4 "change.csv","wb");fputs("parent,white,previous,before,prior_link,reply,total,kind,child,source,transform\n",f);
 int nedit=0,ntail=0,nbranch=0,trigger=0,residual=0;
 for(int h=0;h<nchange4;h++){
  Patch4 a=patch4[h];int i=a.i,w=a.w;if(!reach4[i])continue;Vertex *p=g+i;nedit++;
  fprintf(f,"%d,%s,%s,%d,%d,%s,%d,%d,%d,%d,%d\n",i,coord[w],coord[a.om],a.od,a.oj>0?a.oj:0,coord[p->m[w]],p->d[w],p->kind[w],p->to[w],a.src,a.frame);
  if(a.src<0){ntail+=!a.j;nbranch+=!!a.j;}
 }
 done(f);
 FILE *src=openfile(D4 "origin.csv","wb");fputs("id,plan,part,record,task,start,end\n",src);
 for(int j=1;j<=top4;j++)if(keep4[j]){Source4 s=src4[j];fprintf(src,"%d,%s,%d,%d,%d,%ld,%ld\n",j+NG,"plan",s.tid,s.id,s.t,s.at,s.end);}done(src);
 f=openfile(D4 "new.csv","wb");fputs("id,ply,total,black,white,default,normal,exceptions\n",f);
 FILE *reuse=openfile(D4 "adopt.csv","wb");fputs("node,w,source,transform\n",reuse);
 for(int i=NG+1;i<=NG+top4;i++)if(reach4[i]){
  Vertex *p=g+i;int n[N]={0},dm=0;
  for(int w=0;w<N;w++)if(p->d[w]){int m=p->m[w];n[m]++;if(n[m]>n[dm])dm=m;}
  fprintf(f,"%d,%d,%d,",i,p->ply,p->mx);board96(f,p->b);fprintf(f,",%s",coord[dm]);
  for(int ex=0;ex<2;ex++){
   char buf8[8192],*s8=buf8;int cnt=0;*s8++=',';for(int w=0;w<N;w++)if(p->d[w]&&((p->m[w]!=dm)==ex)){
    int k=origin4[(i-NG)*N+w];CHECK(k>0);
    Ref4 r=refs4[choices4[k].win];if(r.src!=i*N+w){
     int h=choices4[k].first;while(h&&refs4[h].src!=i*N+w)h=refs4[h].next;CHECK(h);
     fprintf(reuse,"%d,%s,%d,%d\n",i,coord[w],r.src,compose[inv[r.tr]][refs4[h].tr]);
    }
    if(cnt++)*s8++=' ';
    for(int a=0;a<=ex;a++){const char *token=coord[a?p->m[w]:w];while(*token)*s8++=*token++;*s8++=':';}
    if(p->d[w]>=10)*s8++='0'+p->d[w]/10;
    *s8++='0'+p->d[w]%10;*s8++=':';*s8++='0'+p->kind[w];
    if(p->to[w])s8+=sprintf(s8,":%d",p->to[w]);
   }
   CHECK(s8-buf8<sizeof(buf8));*s8=0;fputs(buf8,f);
  }fputc(10,f);
 }
 done(f);done(reuse);

 printf("edits=%d replacement=%d\n",nedit,nbranch);
}
static int read7(FILE *f,char *s,char **v,int n){if(!fgets(s,32768,f))return 0;s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==n);return 1;}
static FILE *header7(char *path){FILE *f=openfile(path,"rb");char s[1024];CHECK(fgets(s,sizeof s,f));return f;}
static void base8(void){int *mem=dest5;
 FILE *f=openfile("map/v108/scratch_graph.bin","rb");int i,n=0;char row[32768],*v[32];
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<1419726&&!g[i].active&&n<649845);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);p->to=mem+n++*N;CHECK(fread(p->to,4,N,f)==N);
 }CHECK(n==649845);done(f);
 f=header7(PRE "removed.csv");while(read7(f,row,v,3)){i=atoi(v[0]);CHECK(g[i].active);g[i].active=0;}done(f);
 f=header7(PRE "change.csv");while(read7(f,row,v,11)){
  i=atoi(v[0]);Vertex *p=g+i;int w=point(v[1]);CHECK(p->active&&w<N&&p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&p->to[w]==atoi(v[4]));
  p->m[w]=point(v[5]);p->d[w]=atoi(v[6]);p->kind[w]=atoi(v[7]);p->to[w]=atoi(v[8]);
 }done(f);
 f=header7(PRE "new.csv");while(read7(f,row,v,8)){
  i=atoi(v[0]);CHECK(i>=1419726&&i<NG&&!g[i].active&&n<685000);Vertex *p=g+i;p->active=1;p->b=parse_board(v+3);p->mx=atoi(v[2]);p->ply=atoi(v[1]);p->to=mem+n++*N;int dm=point(v[5]);
  for(int e=0;e<2;e++){const char *s=v[6+e];while(*s){int w=token76(&s),m=dm;CHECK(w<N&&!p->d[w]&&*s++==':');if(e){m=token76(&s);CHECK(m!=dm&&*s++==':');}
   int d=0,j=0;while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==':'){s++;while(isdigit(*s))j=j*10+*s++-'0';}if(*s)CHECK(*s++==' ');
   p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;
  }}
 }done(f);
 f=header7(PRE "bounds.csv");while(read7(f,row,v,5)){
  i=atoi(v[0]);int w=point(v[1]);Vertex *p=g+i;CHECK(p->active&&p->to[w]==atoi(v[2])&&p->d[w]==atoi(v[3]));p->d[w]=atoi(v[4]);
 }done(f);
 f=header7(PRE "parents.csv");while(read7(f,row,v,8)){i=atoi(v[0]);CHECK(g[i].active);g[i].mx=atoi(v[3]);}done(f);
}
static U live7[LIM4],ex7[LIM4];
static int parts7,rows7;
static FILE *play7(int h,const char *mode7){char s[100];sprintf(s,D4 "play_%02d.csv",h);return openfile(s,mode7);}
static void play8(void){int i;FILE*f;char row[32768],*v[32];
 int size=0,parents=0,links=0,ai=0,dft=0,c13=0,n13=0,z13=0;long long white=0;live7[0]=1;f=NULL;
 for(int ply=1;ply<=31;ply+=2)for(i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==ply){
  Vertex *p=g+i;CHECK(live7[i]&&stones(p->b)==ply);int freq[N]={0},dm=0,mx=0;
  int frames[N]={0};
  for(int w=0;w<N;w++){
   CHECK(free_at(&p->b,w)==!!p->d[w]);if(!p->d[w])continue;
   int m=p->m[w],d=p->d[w],j=p->to[w];CHECK(m<N&&m!=w&&free_at(&p->b,m)&&d%2&&d>=ply+2&&d<=33);Board b=after(i,w,m);
   CHECK(!five(&b,1,w)&&!!five(&b,0,m)==(d==ply+2));if(mx<d)mx=d;white++;
   if(++freq[m]>freq[dm])dm=m;
   if(j){CHECK(j>0&&j<LIM4&&g[j].active&&g[j].ply==ply+2&&g[j].mx==d);
    int t;for(t=0;t<8;t++){Board y=turn(&g[j].b,t);if(same(&b,&y))break;}CHECK(t<8);frames[w]=t;live7[j]=1;links++;}
   else if(p->kind[w]==4)ai++;
  }
  CHECK(mx==p->mx);dft+=freq[dm];parents++;if(ply==13){c13++;n13+=212;z13+=freq[dm];}
  if(!f||ftell(f)>49000000){if(f)done(f);f=play7(parts7++,"wb");fputs("parent,ply,limit,black,white,default,exceptions,links\n",f);}
  fprintf(f,"%d,%d,%d,",i,ply,mx);board96(f,p->b);fprintf(f,",%s,",coord[dm]);
  int a=0;for(int w=0;w<N;w++)if(p->d[w]&&p->m[w]!=dm){if(a++)fputc(' ',f);fprintf(f,"%s:%s",coord[w],coord[p->m[w]]);}
  a=0;fputc(',',f);for(int w=0;w<N;w++)if(p->to[w]){if(a++)fputc(' ',f);fprintf(f,"%s:%d:%d",coord[w],p->to[w],frames[w]);}fputc(10,f);
 }done(f);
 for(int h=0;h<parts7;h++){
  f=play7(h,"rb");CHECK(fgets(row,sizeof row,f));while(read7(f,row,v,8)){
   i=atoi(v[0]);Vertex *p=g+i;Board b=parse_board(v+3);CHECK(live7[i]&&!ex7[i]++&&p->ply==atoi(v[1])&&p->mx==atoi(v[2])&&same(&b,&p->b));rows7++;
   int dm=point(v[5]);CHECK(dm<N);U reps[N];memset(reps,dm,N);int child[N]={0};
   const char *s=v[6];while(*s){int w=token76(&s);CHECK(*s++==':'&&w<N&&p->d[w]&&reps[w]==dm);reps[w]=token76(&s);CHECK(reps[w]!=dm);if(*s)CHECK(*s++==' ');}
   s=v[7];while(*s){int w=token76(&s),j=0;CHECK(w<N&&!child[w]&&*s++==':');while(isdigit(*s))j=j*10+*s++-'0';CHECK(*s++==':'&&j==p->to[w]&&j>0);int t=*s++-'0';CHECK(t>=0&&t<8);Board x=turn(&g[j].b,t),y=after(i,w,reps[w]);CHECK(same(&x,&y));child[w]=j;if(*s)CHECK(*s++==' ');}
   for(int w=0;w<N;w++)if(p->d[w])CHECK(reps[w]==p->m[w]&&child[w]==p->to[w]);
  }done(f);
 }
 CHECK(rows7==parents);f=header7(D4 "graph.csv");CHECK(read7(f,row,v,10)&&atoi(v[0])==parents&&atoi(v[5])==white&&atoi(v[6])==white-links&&atoi(v[7])==ai&&atoi(v[9])==g[0].mx);done(f);
 printf("parents=%d white=%lld links=%d default=%d exceptions=%lld H8=%d parts=%d checked=1\n",parents,white,links,dft,white-dft,g[0].mx,parts7);
 printf("ply13 parents=%d white=%d default=%d exceptions=%d\n",c13,n13,z13,n13-z13);
}
static int *to8;
static Trace tr8;
static int readlocal8(FILE*f,int t,int w,Board y,int ply,int m,int k){
 int us,tree,d=get83(f);CHECK(fread(&us,4,1,f)==1&&fread(&tree,4,1,f)==1);
 replay4(f,&tr8,t,w,y,ply,m,d,k,us,tree);return d;
}
static int subtree8(FILE*f,int h,int t,Board b,int m,int ply){
 CHECK(ply<=31&&m<N&&free_at(&b,m));put(&b,0,m);CHECK(!five(&b,0,m));
 int j=++top4;CHECK(j<MAXB4);Vertex*p=raw4+j;p->b=b;p->active=1;p->ply=ply;p->to=to8+j*N;
 src4[j]=(Source4){t,t,0,m,h,0,1,ftell(f),0};
 for(int x=0;x<N-ply;x++){
 int w=get83(f),v=get83(f),k=get83(f);CHECK(w<N&&v<N&&!p->d[w]&&free_at(&b,w));
 Board y=b;put(&y,1,w);CHECK(!five(&y,1,w)&&free_at(&y,v));
 int d=0;if(k==8){int c=subtree8(f,h,t,y,v,ply+2);p->to[w]=c;d=raw4[c].mx;}
 else d=readlocal8(f,t,w,y,ply+2,v,k);
 p->d[w]=d;p->kind[w]=k;p->m[w]=v;if(d>p->mx)p->mx=d;
 }
 src4[j].end=ftell(f);return j;
}
static void copy8(void){
 for(int j=1;j<=top4;j++){
 int i=NG+j;g[i]=raw4[j];g[i].to=arena4+j*N;
 for(int w=0;w<N;w++)g[i].to[w]=raw4[j].to[w]?NG+raw4[j].to[w]:0;
 }
}
static void load8(int passes){
 start8();g=calloc(LIM4,sizeof(Vertex));dest5=calloc(685000*N,4);CHECK(g&&dest5);
 base8();
 int np=0;
 for(int i=0;i<NG;i++)if(g[i].active){before4[i]=g[i].mx;np++;}
 CHECK(np==252520);
 jobs4=calloc(JOB4,sizeof(Trial));nums4=n8;initial4=0;
 raw4=calloc(MAXB4,sizeof(Vertex));to8=calloc(MAXB4*N,4);arena4=calloc(MAXB4*N,4);CHECK(raw4&&to8&&arena4&&jobs4);
 tr8.active=1;int found=0,focus=0;U prev[18000]={0};
 FILE*out=openfile(D4 "trials.csv","wb");fputs("task,parent,white,focus,old,reply,total,kind,part,offset,end,subtree\n",out);
 for(int r=0;r<=passes;r++){
 for(int z=0;z<20;z++){
 char name[150],row[300];int h=20*r+z;
 if(!r)sprintf(name,D4 "result_%02d.csv",z);else sprintf(name,D4 "deep%d_%02d.csv",r,z);
 FILE*in=openfile(name,"rb");
 if(!r)sprintf(name,D4 "local_%02d.proof",z);else sprintf(name,D4 "deep%d_%02d.proof",r,z);
 FILE*pf=openfile(name,"rb");
 while(fgets(row,sizeof row,in)){
 int t,m,d,k;long off,end;CHECK(sscanf(row,"%d,%d,%d,%d,%ld,%ld",&t,&m,&d,&k,&off,&end)==6);
 CHECK(t>=0&&t<n8&&prev[t]++==r&&ftell(pf)==off&&!direct4[t].total&&!one4[t]);
 Work8 a=jobs8[t];Vertex*p=g+a.id;Board b=p->b;put(&b,1,a.w);
 CHECK(p->active&&p->m[a.w]==a.m&&p->kind[a.w]==4&&!p->to[a.w]&&p->d[a.w]==a.cap&&same(&b,&a.b));
 if(!k){CHECK(!d&&off==end);continue;}
 CHECK(m>=0&&m<N&&free_at(&b,m));jobs4[t]=(Trial){b,a.id,a.w,0,a.m,a.ply,1,0,1};
 if(k==8){int j=subtree8(pf,h,t,b,m,a.ply);one4[t]=j;CHECK(raw4[j].mx==d);mark4(j);}
 else{
 CHECK(get83(pf)==a.w&&get83(pf)==m&&get83(pf)==k);
 CHECK(readlocal8(pf,t,a.w,b,a.ply,m,k)==d);direct4[t]=(Answer){m,d,k};
 }
 CHECK(ftell(pf)==end);found++;focus+=a.focus;
 fprintf(out,"%d,%d,%s,%d,%s,%s,%d,%d,%d,%ld,%ld,%d\n",t,a.id,coord[a.w],a.focus,coord[a.m],coord[m],d,k,h,off,end,one4[t]?NG+one4[t]:0);
 }CHECK(fgetc(pf)==EOF);done(pf);done(in);
 }
 for(int t=0;t<n8;t++)CHECK(prev[t]==r+1||one4[t]||direct4[t].total);
 printf("pass=%d candidates=%d focus=%d nodes=%d checked=%ld peak=%ld\n",r,found,focus,top4,proof4,peak4);
 }
 done(out);copy8();
}

static U saved4[LIM4],visited4[LIM4];
static int sameleg4(int x,int i,int w,int tr){
 Board a=g[i].b;put(&a,1,w);a=turn(&a,tr);Board b=origboard4(x);
 return same(&a,&b);
}
static void source4(int i,int w,int x,int tr){
 Vertex *p=g+i;CHECK(tr>=0&&tr<8&&sameleg4(x,i,w,tr));
 int m=rot[tr][p->m[w]],d=p->d[w],j=p->to[w],k=p->kind[w];
 if(x<0){
  int t=-x-1;CHECK(t<nums4);
  if(j){CHECK(k==8&&j==NG+one4[t]&&src4[one4[t]].move==m);}
  else{Answer a=direct4[t];CHECK(a.move==m&&a.total==d&&a.kind==k);}
 }else{
  int z=x/N,u=x%N;CHECK(z<=NG+top4);Vertex *src=z>=NG?raw4+(z-NG):g+z;
  CHECK(src->m[u]==m&&src->d[u]>0);
  int link=src->to[u]>0?src->to[u]+(z>=NG?NG:0):0;
  CHECK(link==j);
  if(!link)CHECK(src->d[u]==d&&src->kind[u]==k);
 }
}
static void readchanges4(void){
 char line[16384],*v[24];int n=0,edges=0;
 FILE *f=openfile(D4 "new.csv","rb");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==8);int i=atoi(v[0]),dm=point(v[5]);CHECK(i>NG&&i<=NG+top4&&keep4[i-NG]&&!saved4[i]&&dm<N);
  Vertex *p=g+i;Board bb=parse_board(v+3);CHECK(same(&p->b,&bb)&&atoi(v[1])==p->ply);
  saved4[i]=atoi(v[2]);int freq[N]={0};memset(p->d,0,N);memset(p->to,0,N*4);
  for(int ex=0;ex<=1;ex++){
   const char *s=v[6+ex];while(*s){
    int w=token76(&s),m=dm;CHECK(*s++==':');if(ex){m=token76(&s);CHECK(*s++==':'&&m!=dm);}
    int d=0;while(isdigit(*s))d=10*d+*s++-'0';CHECK(*s++==':');int k=*s++-'0',j=0;
    if(*s==':'){s++;while(isdigit(*s))j=j*10+*s++-'0';}if(*s)CHECK(*s++==' ');
    CHECK(!p->d[w]&&m<N&&d>0&&d<=33&&k>=1&&k<=8&&j>=0&&j<=NG+top4&&(k==8)==!!j);
    p->d[w]=d;p->m[w]=m;p->kind[w]=k;p->to[w]=j;freq[m]++;edges++;
   }
  }
  for(int z=0;z<N;z++)CHECK(freq[z]<=freq[dm]);n++;
 }done(f);
 int *adopt=calloc((top4+1)*N,4);U *angle=calloc((top4+1)*N,1);CHECK(adopt&&angle);
 f=openfile(D4 "adopt.csv","rb");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==4);int i=atoi(v[0]),w=point(v[1]),x=atoi(v[2]),a=atoi(v[3]);
  CHECK(i>NG&&i<=NG+top4&&w<N&&saved4[i]&&g[i].d[w]&&x&&a>=0&&a<8);
  int h=(i-NG)*N+w;CHECK(!adopt[h]);adopt[h]=x;angle[h]=a;
 }done(f);
 for(int i=NG+1;i<=NG+top4;i++)if(saved4[i]){
  for(int w=0;w<N;w++)if(g[i].d[w]){
   int h=(i-NG)*N+w,x=adopt[h];source4(i,w,x?x:i*N+w,angle[h]);
  }
 }
 free(adopt);free(angle);
 f=openfile(D4 "change.csv","rb");CHECK(fgets(line,sizeof line,f));int edits=0;
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[5]),d=atoi(v[6]),k=atoi(v[7]),j=atoi(v[8]),x=atoi(v[9]),tr=atoi(v[10]);
  CHECK(i<NG&&i>=0&&g[i].active&&w<N&&m<N&&d>=3&&d<=33&&k>0&&k<=8&&j>=0&&j<=NG+top4);
  Vertex *p=g+i;CHECK(p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&(p->to[w]>0?p->to[w]:0)==atoi(v[4]));
  p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;source4(i,w,x,tr);edits++;
 }done(f);
 printf("new=%d rows=%d edits=%d\n",n,edges,edits);
 f=openfile(D4 "parents.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==8);int i=atoi(v[0]);CHECK(i>=0&&i<=NG+top4);if(i>=NG)CHECK(saved4[i]==atoi(v[3]));saved4[i]=atoi(v[3]);
 }done(f);
 f=openfile(D4 "removed.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f)){
  int i=atoi(line);CHECK(i>=0&&i<NG&&g[i].active&&!visited4[i]);visited4[i]=1;
 }done(f);
 FILE *links=openfile(D4 "bounds.csv","wb");fputs("parent,white,child,before,after\n",links);
 reach4[0]=1;int count=0,raised=0;long long moves=0;
 for(int ply=1;ply<=31;ply+=2)for(int i=0;i<=NG+top4;i++)if(g[i].active&&g[i].ply==ply){
  if(i<NG)CHECK(!!reach4[i]!=!!visited4[i]);else CHECK(!!reach4[i]==!!saved4[i]);
  if(!reach4[i])continue;count++;
  Vertex *p=g+i;for(int w=0;w<N;w++){
   CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   moves++;int m=p->m[w],d=p->d[w],j=p->to[w];Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);
   CHECK(d%2&&d>=ply+2&&d<=33&&!!five(&b,0,m)==(d==ply+2));
   if(j>0){Board x,y;canonical84(b,&x);canonical84(g[j].b,&y);CHECK(g[j].active&&g[j].ply==ply+2&&same(&x,&y));reach4[j]=1;}
   else p->to[w]=0;
  }
 }
 for(int ply=31;ply>0;ply-=2)for(int i=0;i<=NG+top4;i++)if(reach4[i]&&g[i].ply==ply){
  Vertex *p=g+i;int total=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j>0){if(i>=NG)CHECK(p->d[w]==g[j].mx);if(p->d[w]!=g[j].mx)fprintf(links,"%d,%s,%d,%d,%d\n",i,coord[w],j,p->d[w],g[j].mx);p->d[w]=g[j].mx;}
   if(total<p->d[w])total=p->d[w];
  }
  if(i<NG&&total>before4[i])raised++;
  CHECK(total<=33&&total==(saved4[i]?saved4[i]:before4[i]));p->mx=total;
 }
 done(links);printf("checked parents=%d moves=%lld raised=%d H8=%d graph_ok=1\n",count,moves,raised,g[0].mx);
}
typedef struct {Board b;int i;U w,d,k,fresh;} Path5;
typedef struct {int rep,proof;U cap,local,ncap,nlocal;} Group5;
static FILE *bk[B5];
static volatile LONG bucket5=-1;
static int summary5[B5][8];

static int loose5[LIM4];
static unsigned bin5(Board b){
 Q h=17;for(int a=0;a<2;a++)for(int i=0;i<4;i++)h=(h^b.a[a][i])*1099511628211ULL;
 h^=h>>33;h*=0xff51afd7ed558ccdULL;h^=h>>33;h*=0xc4ceb9fe1a85ec53ULL;h^=h>>33;return (unsigned)h;
}
static void split5(void){
 char fn[128];for(int i=0;i<B5;i++){sprintf(fn,D4 "scratch_b%03d.bin",i);bk[i]=openfile(fn,"wb");setvbuf(bk[i],NULL,_IOFBF,65536);}
 long long rows=0;
 for(int i=0;i<LIM4;i++)if(reach4[i]){
  Vertex *p=g+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->b,t);
  for(int w=0;w<N;w++)if(p->d[w]&&!p->to[w]){
   Board best;for(int t=0;t<8;t++){
    Board b=views[t];int x=rot[t][p->m[w]],y=rot[t][w];b.a[0][x>>6]|=(Q)1<<(x&63);b.a[1][y>>6]|=(Q)1<<(y&63);
    if(!t||memcmp(&b,&best,sizeof b)<0)best=b;
   }
   Path5 r={best,i,w,p->d[w],p->kind[w],i>=NG};CHECK(fwrite(&r,sizeof r,1,bk[bin5(best)&255])==1);rows++;
  }
 }
 for(int i=0;i<B5;i++)done(bk[i]);printf("bucket rows=%lld\n",rows);
}
static unsigned __stdcall distinct5(void *arg){
 for(;;){
  int bid=InterlockedIncrement(&bucket5);if(bid>=B5)break;
  char fn[128],part[128];sprintf(fn,D4 "scratch_b%03d.bin",bid);FILE *f=openfile(fn,"rb");
  CHECK(!fseek(f,0,SEEK_END));long n=ftell(f)/sizeof(Path5);rewind(f);
  Path5 *p=malloc(n*sizeof *p);CHECK(p&&fread(p,sizeof *p,n,f)==n&&fgetc(f)==EOF);done(f);
  int size=1;while(size<n*2)size*=2;
  Group5 *z=calloc(size,sizeof *z);int *ref=calloc(n,4);CHECK(z&&ref);
  for(int i=0;i<n;i++){
   Path5 *r=p+i;unsigned hash=bin5(r->b);CHECK((hash&255)==bid);int h=(hash>>8)&(size-1);
   while(z[h].rep&&!same(&p[z[h].rep-1].b,&r->b))h=(h+1)&(size-1);
   Group5 *q=z+h;ref[i]=h;
   if(!q->rep)*q=(Group5){i+1,0,99,99,99,99};
   if(r->d<q->cap)q->cap=r->d;
   if(r->k!=4&&r->d<q->local){q->local=r->d;q->proof=i+1;}
   if(r->fresh){
    if(r->d<q->ncap)q->ncap=r->d;
    if(r->k!=4&&r->d<q->nlocal)q->nlocal=r->d;
   }
  }
  int *a=summary5[bid];sprintf(part,D4 "piece_%03d.csv",bid);f=openfile(part,"wb");
  for(int i=0;i<size;i++)if(z[i].rep){
   Group5 q=z[i];a[0]++;if(q.ncap<99){a[2]++;a[3]+=q.nlocal>q.ncap;}
   if(q.local>q.cap){a[1]++;a[4]+=q.ncap==99;fprintf(f,"%d,",q.cap);board96(f,p[q.rep-1].b);fputc(10,f);}
  }done(f);
  sprintf(part,D4 "piece_ref%03d.csv",bid);f=openfile(part,"wb");
  for(int i=0;i<n;i++)if(p[i].k==4){
   Path5 r=p[i];Group5 q=z[ref[i]];
   if(q.local>r.d){InterlockedExchange((volatile LONG*)&loose5[r.i],1);a[5]++;}
   else{
    Path5 u=p[q.proof-1];CHECK(u.k!=4&&u.d<=r.d&&same(&r.b,&u.b));
    fprintf(f,"%d,%s,%d,%s,%d\n",r.i,coord[r.w],u.i,coord[u.w],u.d);a[6]++;
   }
   a[7]++;
  }
  done(f);free(p);free(z);free(ref);CHECK(DeleteFileA(fn));
 }
 return 0;
}
static void count5(void){
 split5();HANDLE th[8];for(int j=0;j<8;j++){
  th[j]=(HANDLE)_beginthreadex(NULL,0,distinct5,NULL,CREATE_SUSPENDED,NULL);CHECK(th[j]&&SetThreadAffinityMask(th[j],masks[j*2]));ResumeThread(th[j]);}
 CHECK(WaitForMultipleObjects(8,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE *f=openfile(D4 "pending_unique.csv","wb"),*r=openfile(D4 "shared_proofs.csv","wb");
 fputs("limit,black,white\n",f);fputs("parent,white,source,source_white,proof_bound\n",r);int a[8]={0};
 for(int i=0;i<B5;i++){
  for(int k=0;k<8;k++)a[k]+=summary5[i][k];
  for(int k=0;k<2;k++){
   char fn[128],line[512];sprintf(fn,k?D4 "piece_ref%03d.csv":D4 "piece_%03d.csv",i);FILE *p=openfile(fn,"rb");
   while(fgets(line,sizeof line,p))fputs(line,k?r:f);
   done(p);CHECK(DeleteFileA(fn));
  }
 }
 done(f);done(r);
 printf("total=%d pending=%d replacement leaves=%d pending=%d old only pending=%d AI edges pending=%d shared strict=%d all AI=%d\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
 f=openfile(D4 "unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[0],a[0]-a[1],a[1]);done(f);
 f=openfile(D4 "new_unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[2],a[2]-a[3],a[3]);done(f);
}

static int from4[LIM4],defense4[LIM4];
static U frame4[LIM4];
static int play4(int i,Board *p,FILE *f){
 if(!i){put(p,0,112);fputs("h8",f);return 1;}
 int j=from4[i],w=defense4[i],n=play4(j,p,f);
 int t=frame4[j],a=rot[t][w],b=rot[t][g[j].m[w]];put(p,1,a);CHECK(!five(p,1,a));put(p,0,b);CHECK(!five(p,0,b));
 fprintf(f," %s %s",coord[a],coord[b]);Board y=turn(&g[i].b,frame4[i]);CHECK(same(p,&y));return n+2;
}
static void paths7(void){
 
 for(int i=0;i<LIM4;i++)from4[i]=-1;from4[0]=0;
 for(int d=1;d<33;d+=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  CHECK(from4[i]>=0);for(int w=0;w<N;w++){
   int j=g[i].to[w];if(j<=0||from4[j]>=0)continue;
   Board b=after(i,w,g[i].m[w]);int t=0;while(t<8){Board x=turn(&g[j].b,t);if(same(&b,&x))break;t++;}
   CHECK(t<8);frame4[j]=compose[frame4[i]][t];from4[j]=i;defense4[j]=w;
  }
 }
 FILE *r=openfile(D4 "priority.csv","rb"),*out=openfile(D4 "paths.csv","wb");char line[16384],*v[24];
 CHECK(fgets(line,sizeof line,r));fputs("parent,ply,limit,pending,path,default,defenses\n",out);
 int rows=0;
 while(fgets(line,sizeof line,r)){
  CHECK(fields76(line,v)==9);int i=atoi(v[0]);CHECK(reach4[i]);Vertex *p=g+i;int t=frame4[i],normal=point(v[4]),n=0;
  fprintf(out,"%d,%d,%d,%d,",i,p->ply,p->mx,atoi(v[3]));Board b={0};CHECK(play4(i,&b,out)==p->ply);CHECK(normal<N);fprintf(out,",%s,",coord[rot[t][normal]]);
  for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4){
   int a=rot[t][w],m=rot[t][p->m[w]];Board z=b;put(&z,1,a);put(&z,0,m);Board x=after(i,w,p->m[w]);x=turn(&x,t);CHECK(same(&z,&x));
   if(n++)fputc(' ',out);fprintf(out,"%s:%s:%d",coord[a],coord[m],p->d[w]);
  }
  CHECK(n==atoi(v[3]));fputc(10,out);rows++;
 }
 done(r);done(out);printf("H8 paths=%d\n",rows);return;
}

int main(int argc,char**argv){
 CHECK(argc==2);load8(atoi(argv[1]));group4();decide4();validate4();save4();
 free(choices4);free(refs4);free(patch4);free(origin4);
 memset(reach4,0,sizeof reach4);memset(g,0,sizeof(Vertex)*LIM4);base8();copy8();
 readchanges4();play8();start_cpu();count5();
 int n=0,ok=0,hard=0;FILE *f=openfile(D4 "priority.csv","wb");fputs("id,ply,total,paths,default,default_paths,black,white,defenses\n",f);
 for(int d=31;d>0;d-=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  Vertex *p=g+i;int freq[N]={0},def=0;
  for(int w=0;w<N;w++)if(p->d[w]){if(p->to[w])loose5[i]|=loose5[p->to[w]];int m=p->m[w];freq[m]++;if(freq[m]>freq[def])def=m;}
  n++;ok+=!loose5[i];int a=0,b=0;
  for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4){a++;b+=p->m[w]==def;}
  if(a){
   hard+=a>=100;fprintf(f,"%d,%d,%d,%d,%s,%d,",i,d,p->mx,a,coord[def],b);board96(f,p->b);fputc(',',f);
   for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4)fprintf(f,"%s:%s:%d ",coord[w],coord[p->m[w]],p->d[w]);fputc(10,f);
  }
 }done(f);printf("total parents=%d local=%d high=%d\n",n,ok,hard);paths7();return 0;
}

