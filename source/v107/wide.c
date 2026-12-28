#include "focus.h"
typedef struct{Board b;int id;U w,m,d,ply,dm;} Cut7;
static Cut7 *cuts7;
static int nc7;static U *used7;
static volatile LONG eff7,tests7;
static unsigned __stdcall cut7(void *arg){
 int h=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,D7 "wide_%02d.csv",h);FILE *f=openfile(fn,"wb");sprintf(fn,D7 "wide_%02d.proof",h);FILE *pf=openfile(fn,"wb");
 for(;;){
  int j=InterlockedIncrement(&cursor);if(j>=nc7)break;Cut7 a=cuts7[j];Board b=a.b;
  Option o[N];int n=choices(&b,o,N),forced=n==1&&o[0].score>=900000;U seen[N]={0};
  int tries=0;
  for(int i=-2;i<n+(forced?0:N);i++){
   int m=i==-2?a.dm:i==-1?a.m:i<n?o[i].m:i-n;
   if(m>=N||!free_at(&b,m)||seen[m]++||(forced&&m!=o[0].m))continue;
   Answer x={0};tries++;
   if(i>=n){if(!fast4(q,b,a.ply,m,500,33,&x))continue;}
   else if(!try4(q,b,a.ply,m,(j+i+3)&7,33,&x))continue;
   Board z=b;put(&z,0,m);cert(pf,a.id,a.w,x,&q->tr,z,a.ply);
   fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",a.id,a.w,m,x.total,x.kind,x.us,x.tree);InterlockedIncrement(&solved);if(m==a.dm)InterlockedIncrement(&eff7);break;
  }
  InterlockedExchangeAdd(&tests7,tries);if(!(InterlockedIncrement(&completed)%10000))printf("%ld/%d wins=%ld\n",completed,nc7,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);timeBeginPeriod(1);init();init_lines();
 used7=calloc((size_t)1419726*225,1);CHECK(used7);
 for(int h=0;h<40;h++){char row[512],fn[128];sprintf(fn,D7 "%s_%02d.csv",h<20?"cut":"long",h%20);FILE *src=openfile(fn,"rb");while(fgets(row,sizeof row,src)){int i,w;CHECK(sscanf(row,"%d,%d",&i,&w)==2);used7[i*N+w]=1;}done(src);}
 char buf[512];FILE *rm=openfile("map/v107/final/removed.csv","rb");CHECK(fgets(buf,sizeof buf,rm));while(fgets(buf,sizeof buf,rm)){int x=atoi(buf);CHECK(x>0&&x<1419726);memset(used7+x*N,1,N);}done(rm);
 cuts7=calloc(1500000,sizeof(Cut7));CHECK(cuts7);
 FILE *f=openfile("map/v107/scratch_graph.bin","rb");int i;
 while(fread(&i,4,1,f)==1){
  Vertex p;int to[N];CHECK(fread(&p,sizeof p,1,f)==1&&fread(to,4,N,f)==N);
  int freq[N]={0},dm=0;for(int w=0;w<N;w++)if(p.d[w]){int m=p.m[w];if(++freq[m]>freq[dm])dm=m;}
  for(int w=0;w<N;w++)if(to[w]&&!used7[i*N+w]){
   Board b=p.b;put(&b,1,w);CHECK(nc7<1500000);cuts7[nc7++]=(Cut7){b,i,w,p.m[w],p.d[w],p.ply+2,dm};
  }
 }
 done(f);long long st=ticks();vcf_limit=25000;workers96(cut7);
 printf("branches=%d wins=%ld default=%ld trials=%ld wall=%.3f\n",nc7,solved,eff7,tests7,(ticks()-st)/(double)hz);
}
