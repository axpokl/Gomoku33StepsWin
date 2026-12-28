#include "hard.h"
static int *to7, ai7;
static int decode7(FILE *pf,FILE *lf,long logend,int h,int t,int ply,Board b,int m,Trace *tr){
 CHECK(ply<=27&&m<N&&free_at(&b,m));put(&b,0,m);CHECK(!five(&b,0,m));
 int j=++top4;CHECK(j<MAXB4);Vertex *p=raw4+j;p->active=1;p->b=b;p->ply=ply;p->to=to7+j*N;
 src4[j]=(Source4){t,t,0,m,h,0,jobs4[t].weight,ftell(pf),0};
 for(int i=0;i<N-ply;i++){
  int w=get83(pf),v=get83(pf),k=get83(pf),d=0;CHECK(w<N&&v<N&&free_at(&b,w)&&!p->d[w]);
  Board y=b;put(&y,1,w);CHECK(!five(&y,1,w)&&free_at(&y,v));
  if(k==8){
   int link=decode7(pf,lf,logend,h,t,ply+2,y,v,tr);p->to[w]=link;d=raw4[link].mx;p->cost+=raw4[link].cost;
  }else{
   d=get83(pf);CHECK(d%2&&d>=ply+2&&d<=33);
   if(k==4){
    put(&y,0,v);CHECK(!five(&y,0,v)&&d>ply+2&&ply>=13);
    int ok=0;char row[1024],*x[18];
    while(ftell(lf)<logend&&fgets(row,sizeof row,lf)){
     CHECK(fields76(row,x)==11);if(atoi(x[0])!=t*N+w||atoi(x[1])!=v||atoi(x[6])!=d)continue;
     char *end;int a=atoi(x[7]);CHECK(atoi(x[2])==ply+2&&atoi(x[3])==33&&x[5][0]=='-'&&x[5][1]=='M'&&strtol(x[5]+2,&end,10)==d-ply-2&&!*end);
     CHECK(a>=0&&a<N&&a==atoi(x[8])&&free_at(&y,a));ok=1;break;
    }CHECK(ok);p->cost++;ai7++;
   }else{
    int us,tree;CHECK(fread(&us,4,1,pf)==1&&fread(&tree,4,1,pf)==1);
    replay4(pf,tr,t,w,y,ply+2,v,d,k,us,tree);
   }
  }
  p->d[w]=d;p->m[w]=v;p->kind[w]=k;if(p->mx<d)p->mx=d;
 }
 src4[j].end=ftell(pf);return j;
}
#include "batch.h"
static void load7(void){
 tasks7();initial4=nums4;g=calloc(LIM4,sizeof(Vertex));dest5=calloc(649845*N,4);
 CHECK(g&&dest5);FILE *f=openfile("map/v107/scratch_graph.bin","rb");int i,n=0;
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<NG&&!g[i].active&&n<649845);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);
  p->to=dest5+n++*N;CHECK(fread(p->to,4,N,f)==N);before4[i]=p->mx;
 }
 CHECK(n==649845&&feof(f)&&g[0].mx==33);done(f);
 for(int d=31;d>0;d-=2)for(i=0;i<NG;i++)if(g[i].active&&g[i].ply==d){
  Vertex *p=g+i;int cost=0;
  for(int w=0;w<N;w++)if(p->d[w])cost+=p->to[w]?basew4[p->to[w]]:(p->kind[w]==4);
  p->cost=basew4[i]=cost;
 }
 raw4=calloc(MAXB4,sizeof(Vertex));to7=calloc(MAXB4*N,4);arena4=calloc(MAXB4*N,4);CHECK(raw4&&to7&&arena4);
 Trace tr={0};tr.active=1;int tested=0,pass=0;U *seen=calloc(nums4,1);
 for(int h=0;h<60;h++){
  char fn[128],row[512];sprintf(fn,"%srecords_%02d.csv",h<20?"map/v107/":h<40?"map/v107/refine/":D7,h%20);f=openfile(fn,"rb");
  sprintf(fn,"%splan_%02d.proof",h<20?"map/v107/":h<40?"map/v107/refine/":D7,h%20);FILE *pf=openfile(fn,"rb");sprintf(fn,"%sengine_%02d.csv",h<20?"map/v107/":h<40?"map/v107/refine/":D7,h%20);FILE *lf=openfile(fn,"rb");
  while(fgets(row,sizeof row,f)){
   int t,m,d,c,tries;long a,b,l,r;CHECK(sscanf(row,"%d,%d,%d,%d,%ld,%ld,%ld,%ld,%d",&t,&m,&d,&c,&a,&b,&l,&r,&tries)==9);
   CHECK(t>=0&&t<nums4&&!seen[t]++&&ftell(pf)==a);tested++;if(c<0){CHECK(a==b);continue;}
   Trial x=jobs4[t];CHECK(c<x.weight&&(m!=x.old||t>=28449)&&!fseek(lf,l,SEEK_SET));int j=decode7(pf,lf,r,h,t,x.ply,x.b,m,&tr);
   CHECK(ftell(pf)==b&&raw4[j].mx==d&&raw4[j].cost==c);one4[t]=j;mark4(j);pass++;
  }CHECK(fgetc(pf)==EOF);done(f);done(pf);done(lf);
 }
 CHECK(tested==nums4); parallel7(60);
free(tr.v);free(seen);
 for(int j=1;j<=top4;j++){
  int i=NG+j;g[i]=raw4[j];g[i].to=arena4+j*N;
  for(int w=0;w<N;w++)if(raw4[j].to[w])g[i].to[w]=NG+raw4[j].to[w];
 }
 printf("verified plans=%d pool=%d local=%ld max_us=%ld AI=%d\n",pass,top4,proof4,peak4,ai7);
}
