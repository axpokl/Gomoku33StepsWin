#define PATHLIB
#include "../v105/count.c"
#undef F5
#undef K5
#undef JOBS
#define K5 14178
#define F5 "map/v106/"
#define JOBS (K5*N)
static int *heads5;
static Board *keys;
static int *nxt5;
static int get5(Board b,int j){
 unsigned h=2166136261u;
 for(int a=0;a<2;a++)for(int i=0;i<4;i++){Q x=b.a[a][i];h=(h^(unsigned)x)*16777619u;h=(h^(unsigned)(x>>32))*16777619u;}
 h^=h>>16;int *s=&heads5[h&33554431];
 for(int i=*s;i;i=nxt5[i-1])if(same(&keys[i-1],&b))return i-1;
 if(j>=0){keys[j]=b;nxt5[j]=*s;*s=j+1;}
 return j;
}
static int white5(Board *views,int w,Board *key){
 int best=0;
 for(int t=0;t<8;t++){
  Board b=views[t];put(&b,1,rot[t][w]);if(!t||memcmp(&b,key,sizeof b)<0){*key=b;best=t;}
 }return best;
}
static int filter5[1<<20];
static int black5(Board b){Q h=0;for(int i=0;i<4;i++)h=(h*73)^b.a[0][i];h*=11400714819323198485ull;return h>>44;}
int main(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();readchanges4();
 heads5=calloc(33554432,4);keys=calloc(JOBS,sizeof(Board));nxt5=calloc(JOBS,4);route=calloc(JOBS,sizeof*route);CHECK(heads5&&keys&&nxt5&&route);
 FILE *f=openfile("map/v105/pending_unique.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 int ids=0,raw=0,unique=0,older=0,mixed=0,loose=0;
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3&&ids<K5);
  Target *t=&targets[ids++];t->cap=atoi(v[0]);t->board=parse_board(v+1);filter5[black5(t->board)]=1;
 }done(f);CHECK(ids==K5);
 for(int lim=3;lim<=33;lim+=2)for(int id=0;id<K5;id++)if(targets[id].cap==lim){
  Board b=targets[id].board,views[8];for(int t=0;t<8;t++)views[t]=turn(&b,t);
  for(int w=0;w<N;w++)if(free_at(&b,w)){
   Board key;int t=white5(views,w,&key),j=id*N+w,rep=get5(key,j);raw++;unique+=(rep==j);
   route[j]=(Route){rep,t,NONE,lim,0};if(rep!=j){CHECK(route[rep].limit<=lim);loose+=lim>route[rep].limit;}
  }
 }
 printf("white=%d unique=%d looser=%d\n",raw,unique,loose);CHECK(raw>0);
 for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply>=11){
  Board views[8],key;int t0=canonical84(g[i].b,&key);if(!filter5[black5(key)])continue;
  for(int t=0;t<8;t++)views[t]=turn(&g[i].b,t);
  for(int w=0;w<N;w++)if(g[i].d[w]){
   int t=white5(views,w,&key),rep=get5(key,-1);if(rep<0)continue;
   int m=rot[inv[route[rep].frame]][rot[t][g[i].m[w]]];
   Route *r=&route[rep];if(r->old==NONE){older++;r->old=m;}else if(r->old!=m&&!r->conflict){mixed++;r->conflict=1;}
  }
 }
 CHECK(!mixed);printf("previous replies=%d conflicts=%d\n",older,mixed);
 f=openfile(F5 "scratch_index.bin","wb");CHECK(fwrite(route,sizeof*route,JOBS,f)==JOBS);done(f);
 return 0;
}
