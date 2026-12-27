#define MERGELIB
#include "../v105/policy.c"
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
 FILE *f=openfile(V5 "new.csv","rb");CHECK(fgets(line,sizeof line,f));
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
 f=openfile(V5 "adopt.csv","rb");CHECK(fgets(line,sizeof line,f));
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
 f=openfile(V5 "change.csv","rb");CHECK(fgets(line,sizeof line,f));int edits=0;
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[5]),d=atoi(v[6]),k=atoi(v[7]),j=atoi(v[8]),x=atoi(v[9]),tr=atoi(v[10]);
  CHECK(i<NG&&i>=0&&g[i].active&&w<N&&m<N&&d>=3&&d<=33&&k>0&&k<=8&&j>=0&&j<=NG+top4);
  Vertex *p=g+i;CHECK(p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&(p->to[w]>0?p->to[w]:0)==atoi(v[4]));
  p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;source4(i,w,x,tr);edits++;
 }done(f);
 printf("new=%d rows=%d edits=%d\n",n,edges,edits);
 f=openfile(V5 "parents.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==8);int i=atoi(v[0]);CHECK(i>=0&&i<=NG+top4);if(i>=NG)CHECK(saved4[i]==atoi(v[3]));saved4[i]=atoi(v[3]);
 }done(f);
 f=openfile(V5 "removed.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f)){
  int i=atoi(line);CHECK(i>=0&&i<NG&&g[i].active&&!visited4[i]);visited4[i]=1;
 }done(f);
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
   int j=p->to[w];if(j>0){if(i>=NG)CHECK(p->d[w]==g[j].mx);p->d[w]=g[j].mx;}
   if(total<p->d[w])total=p->d[w];
  }
  if(i<NG&&total>before4[i])raised++;
  CHECK(total<=33&&total==(saved4[i]?saved4[i]:before4[i]));p->mx=total;
 }
 printf("checked parents=%d moves=%lld raised=%d H8=%d graph_ok=1\n",count,moves,raised,g[0].mx);
}
#include "join.h"
#include "reduce.h"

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
 char fn[128];for(int i=0;i<B5;i++){sprintf(fn,V7 "scratch_b%03d.bin",i);bk[i]=openfile(fn,"wb");setvbuf(bk[i],NULL,_IOFBF,65536);}
 long long rows=0;
 for(int i=0;i<LIM4;i++)if(reach4[i]){
  Vertex *p=g+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->b,t);
  for(int w=0;w<N;w++)if(p->d[w]&&!p->to[w]){
   Board best;for(int t=0;t<8;t++){
    Board b=views[t];int x=rot[t][p->m[w]],y=rot[t][w];b.a[0][x>>6]|=(Q)1<<(x&63);b.a[1][y>>6]|=(Q)1<<(y&63);
    if(!t||memcmp(&b,&best,sizeof b)<0)best=b;
   }
   Path5 r={best,i,w,p->d[w],p->kind[w],!!fresh6[i]};CHECK(fwrite(&r,sizeof r,1,bk[bin5(best)&255])==1);rows++;
  }
 }
 for(int i=0;i<B5;i++)done(bk[i]);printf("bucket rows=%lld\n",rows);
}
static unsigned __stdcall distinct5(void *arg){
 for(;;){
  int bid=InterlockedIncrement(&bucket5);if(bid>=B5)break;
  char fn[128],part[128];sprintf(fn,V7 "scratch_b%03d.bin",bid);FILE *f=openfile(fn,"rb");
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
  int *a=summary5[bid];sprintf(part,V7 "piece_%03d.csv",bid);f=openfile(part,"wb");
  for(int i=0;i<size;i++)if(z[i].rep){
   Group5 q=z[i];a[0]++;if(q.ncap<99){a[2]++;a[3]+=q.nlocal>q.ncap;}
   if(q.local>q.cap){a[1]++;a[4]+=q.ncap==99;fprintf(f,"%d,",q.cap);board96(f,p[q.rep-1].b);fputc(10,f);}
  }done(f);
  sprintf(part,V7 "piece_ref%03d.csv",bid);f=openfile(part,"wb");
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
 FILE *f=openfile(V7 "pending_unique.csv","wb"),*r=openfile(V7 "shared_proofs.csv","wb");
 fputs("limit,black,white\n",f);fputs("parent,white,source,source_white,proof_bound\n",r);int a[8]={0};
 for(int i=0;i<B5;i++){
  for(int k=0;k<8;k++)a[k]+=summary5[i][k];
  for(int k=0;k<2;k++){
   char fn[128],line[512];sprintf(fn,k?V7 "piece_ref%03d.csv":V7 "piece_%03d.csv",i);FILE *p=openfile(fn,"rb");
   while(fgets(line,sizeof line,p))fputs(line,k?r:f);
   done(p);CHECK(DeleteFileA(fn));
  }
 }
 done(f);done(r);
 printf("total=%d pending=%d replacement leaves=%d pending=%d old only pending=%d AI edges pending=%d shared strict=%d all AI=%d\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
 f=openfile(V7 "unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[0],a[0]-a[1],a[1]);done(f);
 f=openfile(V7 "new_unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[2],a[2]-a[3],a[3]);done(f);
}

#ifndef PATHLIB
int main(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();readchanges4();attach6();reduce6();start_cpu();count5();
 int n=0,ok=0,hard=0;FILE *f=openfile(V7 "priority.csv","wb");fputs("id,ply,total,paths,default,default_paths,black,white,defenses\n",f);
 for(int d=31;d>0;d-=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  Vertex *p=g+i;int freq[N]={0},def=0;
  for(int w=0;w<N;w++)if(p->d[w]){if(p->to[w])loose5[i]|=loose5[p->to[w]];int m=p->m[w];freq[m]++;if(freq[m]>freq[def])def=m;}
  n++;ok+=!loose5[i];int a=0,b=0;
  for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4){a++;b+=p->m[w]==def;}
  if(a){
   hard+=a>=100;fprintf(f,"%d,%d,%d,%d,%s,%d,",i,d,p->mx,a,coord[def],b);board96(f,p->b);fputc(',',f);
   for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4)fprintf(f,"%s:%s:%d ",coord[w],coord[p->m[w]],p->d[w]);fputc(10,f);
  }
 }done(f);f=openfile(V7 "graph.csv","wb");
 fprintf(f,"parents,new_parents,strict_parents,white,leaves,ai,conflicts,H8\n%d,%d,%d,%lld,%lld,%lld,0,%d\n",n,SIZE6,ok,white6,leaf6,ai6,g[0].mx);done(f);printf("total parents=%d local=%d high=%d\n",n,ok,hard);return 0;
}

#endif
