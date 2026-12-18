#include "board.h"
#define ROOT "map/wl"
#define INF 9999
#define MAXDB 1350000
#define HSIZE (1<<22)
typedef struct{int to;U m,t;} Edge;
typedef struct{Board b; Q hash; int next,raw,ply,v,first,n,visited,win;} Node;
typedef struct{Q leaves;int depth,choice,unknown,late;} Score;
static Node *db;static Edge *edges;
static int heads[HSIZE],n,ne,cap,root,rows,reverse,seenCount;
static int add_node(Board b,Hash h,int ply,int v,int raw){
 int t=smallest(h);Q k=h.h[t];int slot=k&(HSIZE-1);Board c=turn(&b,t);
 for(int i=heads[slot];i;i=db[i].next)if(db[i].hash==k&&same(&c,&db[i].b)){CHECK(db[i].v==v);return i;}
 CHECK(++n<MAXDB);db[n]=(Node){c,k,heads[slot],raw,ply,v,0,0,0,0};heads[slot]=n;return n;
}
static int child(Board b,Hash h,int *t){
 *t=smallest(h);Q k=h.h[*t];
 for(int i=heads[k&(HSIZE-1)];i;i=db[i].next)if(db[i].hash==k){Board c=turn(&b,*t);if(same(&db[i].b,&c))return i;}
 return 0;
}
static void load(void){
 db=calloc(MAXDB,sizeof(Node));CHECK(db);
 FILE *f=openfile(ROOT ".csv","rb");char buf[4096];CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  rows++;int raw=atoi(buf);char *p=strstr(buf,"f-15-15-");CHECK(p);p+=8;
  Board b={0};Hash h={0};int ply=0,ct[2]={0};
  for(int k=0;k<2;k++){
   while(*p!='-'){
    int x=*p++-'a',y=0;while(isdigit((unsigned char)*p))y=y*10+*p++-'0';
    CHECK(x>=0&&x<15&&y&&y<=15);int m=x+15*(y-1);
    put(&b,k,m);h=add(h,k,m);ply++;ct[k]++;
   }p++;
  }
  CHECK(has(&b,0,112)&&ct[0]-ct[1]==(p[0]=='w'));
  int v=atoi(strchr(strchr(p,',')+1,',')+1);
  CHECK(abs(v)>=10000);
  if((ply%2==1)!=(v<0)){reverse++;}
  int i=add_node(b,h,ply,v,raw);if(ply==1)root=i;
 }
 done(f);CHECK(root);printf("WL %d black direction %d reverse %d\n",rows,n,reverse);
}
static void expand(int id){
 Node *s=db+id;if(s->visited)return;s->visited=1;seenCount++;
 if(s->win)return;
 Hash h={0};
 for(int k=0;k<2;k++)for(int j=0;j<N;j++)if(has(&s->b,k,j))h=add(h,k,j);
 int k=s->ply&1;s->first=ne;
 for(int j=0;j<N;j++)if(free_at(&s->b,j)){
  Board b=s->b;put(&b,k,j);int t,i=child(b,add(h,k,j),&t);if(!i)continue;
  CHECK(db[i].ply==s->ply+1);
  if(five(&b,k,j))db[i].win=k+1;
  if(ne>=cap){cap+=65536;edges=realloc(edges,sizeof(Edge)*cap);CHECK(edges);}
  edges[ne++]=(Edge){i,j,t};s->n++;
 }
 for(int j=0;j<s->n;j++)expand(edges[s->first+j].to);
}
static int total(int id){Node *s=db+id;return abs(s->v)==10000?INF:s->ply+30000-abs(s->v);}
static int mode,white_removed,black_leaves,white_leaves,ties;
static Score *memo;
static int keep(int i){return !mode||db[i].n||(db[i].ply&1)||db[i].win;}
static Score score(int id){
 if(memo[id].leaves)return memo[id];
 Node *s=db+id;Score a={0,0,-1,0,0};int white=s->ply&1;
 for(int j=0;j<s->n;j++){
  int e=s->first+j,i=edges[e].to;
  if(!keep(i)){white_removed++;continue;}
  Score b=score(i);
  if(white){
   if(b.depth>a.depth)a.depth=b.depth;
   CHECK(UINT64_MAX-a.leaves>=b.leaves);a.leaves+=b.leaves;a.unknown+=b.unknown;a.late+=b.late;
  }else{
   int d=mode==2?total(i):b.depth;
   int old=a.choice<0?INT_MAX:mode==2?total(edges[a.choice].to):a.depth;
   if(d==old)ties++;
   if(d<old||(d==old&&b.leaves<a.leaves)){a=b;a.choice=e;}
  }
 }
 if(!a.leaves){
  if(white)black_leaves++;else white_leaves++;
  a.depth=s->win==1?s->ply:total(id);a.leaves=1;
  if(!white||s->v>0||s->win==2||a.depth<s->ply)a.depth=INF;
  a.unknown=a.depth==INF;a.late=!a.unknown&&a.depth>33;
 }
 return memo[id]=a;
}
static void evaluate(int m){
 mode=m;free(memo);memo=calloc(n+1,sizeof(Score));CHECK(memo);
 white_removed=black_leaves=white_leaves=ties=0;
 Score a=score(root);
 printf("mode %d whiteRemoved %d leafB %d leafW %d depth %d leaves %llu unknown %d late %d ties %d\n",m,white_removed,black_leaves,white_leaves,a.depth,(unsigned long long)a.leaves,a.unknown,a.late,ties);
}
int main(void){init();setbuf(stdout,NULL);load();expand(root);printf("reachable %d edges %d\n",seenCount,ne);int revw=0,revb=0;for(int i=1;i<=n;i++)if(db[i].visited&&((db[i].ply%2==1)!=(db[i].v<0))){if(db[i].ply&1)revb++;else revw++;}printf("reverseW %d reverseB %d\n",revw,revb);evaluate(0);evaluate(1);evaluate(2);return 0;}
