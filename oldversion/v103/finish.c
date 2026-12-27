#define SNAP5
#include "old.c"
#undef main
#define NG (G+K5)
#define B5 256
static Hit *hits;
static int *dest5;
static U live5[NG],oldmx[NG],dft[K5],rep5[K5],needs5[NG];
static int next5[K5],lookup5[1<<18],prior_refs[K5];
static int find5(Board *b){
 for(int k=lookup5[hash84(*b)&262143];k;k=next5[k-1])if(same(b,&targets[k-1].board))return G+k-1;
 return 0;
}
/* v92 proved two old targets at the root, with no fourth-round child. */
static void proveold5(void){
 Board b[2];int id[2]={68365,300993},depth[2]={0},us[2]={0},trees[2]={0};
 FILE *f=openfile("map/v91/pending_unique.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 for(int i=0;i<=id[1];i++){CHECK(fgets(line,sizeof line,f));for(int x=0;x<2;x++)if(i==id[x]){
   line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3&&atoi(v[0])==21);b[x]=parse_board(v+1);CHECK(stones(b[x])==9);
 }}done(f);
 f=openfile("map/v92/root_0_17.csv","r");
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==12);for(int x=0;x<2;x++)if(atoi(v[0])==id[x]){
   CHECK(atoi(v[1])==4&&atoi(v[2])==id[x]&&atoi(v[6])==21&&atoi(v[7])==3&&atoi(v[8])==21);
   depth[x]=21;us[x]=atoi(v[9]);trees[x]=atoi(v[11]);CHECK(us[x]>0&&us[x]<=100000);
  }
 }done(f);
 Trace tr={0};tr.active=1;f=openfile("map/v92/root_0_17.proof","rb");
 for(int x=0;x<2;x++){
  int key;CHECK(depth[x]&&fread(&key,4,1,f)==1&&key==id[x]&&get83(f)==NONE&&get83(f)==3&&get83(f)==21);
  tr.n=0;tr.last=decode83(f,&tr,12,1);CHECK(tree_size(&tr,tr.last)+1==trees[x]&&replay_win(&tr,b+x,1,1,12));
 }CHECK(fgetc(f)==EOF);done(f);free(tr.v);
 int count=0;
 for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==7){
  for(int w=0;w<N;w++)if(g[i].kind[w]==4&&!g[i].to[w]&&g[i].d[w]>=21){
   Board raw=after(i,w,g[i].m[w]),key;int t=canonical84(raw,&key);
   for(int x=0;x<2;x++)if(same(&key,&b[x])){
    g[i].kind[w]=7;printf("v92 VCT id=%d reference=%d/%s frame=%d us=%d\n",id[x],i,coord[w],t,us[x]);count++;
   }
  }
 }
 CHECK(count>=1);
}

static void input5(void){
 setbuf(stdout,NULL);init();init_lines();parent5();start_cpu();
 g=calloc(NG,sizeof(Vertex));dest5=calloc((592944+K5)*N,sizeof(int));hits=malloc(JOBS*sizeof(Hit));CHECK(g&&dest5&&hits);routes5();
 FILE *f=openfile(F5 "scratch_hits.bin","rb");CHECK(fread(hits,sizeof(Hit),JOBS,f)==JOBS&&fgetc(f)==EOF);done(f);
 f=openfile(F5 "scratch_base.bin","rb");int i,n=0;
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<G&&!g[i].active&&n<592944);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);
  p->to=dest5+n++*N;CHECK(fread(p->to,4,N,f)==N);oldmx[i]=p->mx;
 }
 CHECK(n==592944&&feof(f));done(f);
 for(int id=0;id<K5;id++){
  Target *t=&targets[id];int h=hash84(t->board)&262143;CHECK(!find5(&t->board));next5[id]=lookup5[h];lookup5[h]=id+1;
  Vertex *p=g+G+id;p->b=t->board;p->ply=t->ply;oldmx[G+id]=p->mx=t->cap;p->active=1;p->to=dest5+n++*N;
 }
 printf("snapshot=%d\n",n);proveold5();
}
typedef struct {int j,i,w,m,m5,d,upper,to,k,t,conf;} Old5;
static Old5 inter[50000];static int ni5;
static void merge5(void){
 FILE *f=openfile(F5 "intersections.csv","r");char line[512];CHECK(fgets(line,sizeof line,f));int cnt=0,chg=0;
 U *bound=malloc(JOBS);CHECK(bound);memset(bound,99,JOBS);
 while(fgets(line,sizeof line,f)){
  CHECK(ni5<50000);Old5 *a=&inter[ni5++];CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&a->j,&a->i,&a->w,&a->m,&a->m5,&a->d,&a->upper,&a->to,&a->k,&a->t,&a->conf)==11);
  int j=a->j;Vertex *p=g+a->i;CHECK(p->active&&p->m[a->w]==a->m&&p->d[a->w]==a->d&&p->to[a->w]==a->to&&p->mx==a->upper&&rot[a->t][a->m]==a->m5);
  Board b=p->b;put(&b,1,a->w);Board key=turn(&b,a->t),v=targets[j/N].board;put(&v,1,j%N);CHECK(same(&key,&v));
  if(bound[j]>p->mx)bound[j]=p->mx;
 }done(f);CHECK(ni5==41731);
 FILE *reuse=openfile(F5 "reused.csv","wb");fputs("job,source,white,transform,reply,total\n",reuse);
 int *source=calloc(JOBS,4);CHECK(source);
 for(int i=0;i<ni5;i++){
  Old5 a=inter[i];int j=a.j;Hit *x=hits+j;
  if(!a.to&&a.k!=4&&a.d<=bound[j]&&a.d<=route[j].limit&&(!x->d||x->k==4||x->d>a.d)){
   *x=(Hit){j,0,0,0,a.m5,a.d,6,0};source[j]=i+1;
  }
 }
 for(int i=0;i<ni5;i++){Old5 a=inter[i];if(source[a.j]==i+1){cnt++;fprintf(reuse,"%d,%d,%s,%d,%s,%d\n",a.j,a.i,coord[a.w],a.t,coord[a.m5],a.d);}}
 done(reuse);free(source);free(bound);
 FILE *out=openfile(F5 "align.csv","wb");fputs("parent,white,previous,old_total,old_to,reply,total,kind,job,transform\n",out);
 for(int i=0;i<ni5;i++){
  Old5 a=inter[i];Hit x=hits[a.j];Vertex *p=g+a.i;int w=a.w;CHECK(x.d);
  int m=rot[inv[a.t]][x.m];
  if(m!=a.m){
   CHECK(!p->to[w]||p->to[w]<0);CHECK(x.d<=a.upper);
   fprintf(out,"%d,%s,%s,%d,%d,%s,%d,%d,%d,%d\n",a.i,coord[w],coord[a.m],a.d,a.to,coord[m],x.d,x.k,a.j,a.t);
   p->m[w]=m;p->d[w]=x.d;p->kind[w]=x.k;p->to[w]=0;chg++;
  }
  CHECK(rot[a.t][p->m[w]]==x.m);
 }
 done(out);printf("reuse=%d changed old replies=%d overlap conflicts after=0\n",cnt,chg);
}
static void grow5(void){
 int rows=0,joined=0,refs=0,diff=0,oldextra=0;
 for(int i=G;i<NG;i++){
  int id=i-G;Vertex *p=g+i;
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   int j=id*N+w;Route z=route[j];Hit a=hits[z.rep];
   if(!a.d)printf("gap %d rep %d\n",j,z.rep);
   CHECK(a.id==z.rep&&a.d&&a.d<=p->mx&&a.k>0&&a.m<N);
   int m=rot[inv[z.frame]][rot[route[z.rep].frame][a.m]];
   p->m[w]=m;p->d[w]=a.d;p->kind[w]=a.k;rows++;
  }
 }
 CHECK(rows==21179726);
 FILE *link=openfile(F5 "links.csv","wb");fputs("parent,white,reply,source_id,transform,previous_bound\n",link);
 for(int i=0;i<NG;i++)if(g[i].active){
  Vertex *p=&g[i];
  for(int w=0;w<N;w++)if(p->d[w]&&p->to[w]<=0&&(p->to[w]<0||p->kind[w]==4)){
   Board b=after(i,w,p->m[w]),key;int t=canonical84(b,&key),j=find5(&key);
   if(p->to[w]<0){CHECK(j>=G&&g[j].mx<=p->d[w]);refs++;prior_refs[j-G]++;}
   if(j>=G&&g[j].mx<=p->d[w]){
    CHECK(g[j].ply==p->ply+2);
    fprintf(link,"%d,%s,%s,%d,%d,%d\n",i,coord[w],coord[p->m[w]],j-G,t,p->d[w]);p->to[w]=j;joined++;
   }else if(i<G&&p->kind[w]==4)oldextra++;
  }
 }
 for(int i=0;i<K5;i++)diff+=!prior_refs[i];
 done(link);printf("paths=%d references=%d joins=%d changed/reassigned=%d old loose AI=%d\n",rows,refs,joined,diff,oldextra);
 free(route);free(hits);
}
static void check5(void){
 live5[0]=1;int n=0,active5=0,shorter=0,ns=0;
 for(int ply=1;ply<=33;ply+=2)for(int i=0;i<NG;i++)if(g[i].active&&g[i].ply==ply&&live5[i]){
  Vertex *p=&g[i];n++;active5+=i>=G;
  for(int w=0;w<N;w++){
   CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   int m=p->m[w],j=p->to[w],d=p->d[w];CHECK(m<N&&w!=m&&free_at(&p->b,m)&&d%2&&d>=ply+2&&d<=oldmx[i]&&j>=0);
   Board b=after(i,w,m);CHECK(!five(&b,1,w)&&!!five(&b,0,m)==(d==ply+2));
   if(j){Board key,k2;canonical84(b,&key);canonical84(g[j].b,&k2);CHECK(g[j].active&&g[j].ply==ply+2&&same(&key,&k2)&&oldmx[j]<=d);live5[j]=1;}
  }
 }
 FILE *f=openfile(F5 "bounds.csv","wb");fputs("parent,white,child,before,after\n",f);
 for(int ply=33;ply>0;ply-=2)for(int i=0;i<NG;i++)if(live5[i]&&g[i].ply==ply){
  Vertex *p=g+i;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j){CHECK(g[j].mx<=p->d[w]&&live5[j]);if(p->d[w]>g[j].mx)fprintf(f,"%d,%s,%d,%d,%d\n",i,coord[w],j,p->d[w],g[j].mx);p->d[w]=g[j].mx;}
   if(p->d[w]>mx)mx=p->d[w];
  }
  CHECK(mx<=oldmx[i]&&mx>ply);shorter+=mx<oldmx[i];ns+=i>=G&&mx<oldmx[i];p->mx=mx;
 }done(f);printf("reachable=%d active fifth=%d shorter=%d of which fifth=%d H8=%d\n",n,active5,shorter,ns,g[0].mx);
 CHECK(g[0].mx<=33);
}
#ifndef ALL5
int main(void){input5();merge5();grow5();check5();return 0;}
#endif
