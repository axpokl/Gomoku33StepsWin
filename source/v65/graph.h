#include "board.h"
#define ROOT "map/original/wl"
#define INF 9999
#define MAXDB 1350000
#define HSIZE (1<<22)
typedef struct{int to;U m,t;} Edge;
typedef struct{Board b; Q hash; int next,raw,ply,v,first,n,visited,win;} Node;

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
/* Confirm the projection against the original export. Ignore free text,
   which may contain NUL or newline bytes. Keys can have different ordering. */
static int source_rows;
static void audit_source(void){
 FILE *f=openfile("map/history/00_rapfi_raw.csv","rb");static char buf[1<<20];
 int i=0;CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){
  char *p;long id=strtol(buf,&p,10);
  if(p==buf||strncmp(p,",f-15-15-",9))continue;
  CHECK(id==source_rows++);p+=9;char *end=strchr(p,',');CHECK(end);
  char *v=strchr(end+1,',');CHECK(v);int value=atoi(v+1);
  if(abs(value)<10000)continue;
  Board b={0};Hash h={0};int ply=0;
  for(int k=0;k<2;k++){
   while(*p!='-'){
    int x=*p++-'a',y=0;while(isdigit((unsigned char)*p))y=y*10+*p++-'0';
    CHECK(x>=0&&x<15&&y>=1&&y<=15);int m=x+15*(y-1);
    put(&b,k,m);h=add(h,k,m);ply++;
   }p++;
  }
  if(!has(&b,0,112))continue;
  int t,j=child(b,h,&t);
  CHECK(j&&db[j].raw==id&&db[j].ply==ply&&db[j].v==value);i++;
 }
 done(f);CHECK(i==rows&&rows==n);
 printf("Raw projection PASS: %d -> %d\n",source_rows,i);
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
 done(f);CHECK(root);printf("WL %d indexed %d reverse %d\n",rows,n,reverse);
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

#define SRC ROOT "_h8"
#define CLEAN "map/v65-v68/wl_h8_blackleaf"
#define FAST CLEAN "_fast"
#define BEST FAST "_few"
#define SYM BEST "_sym"
#define SAME SYM "_same"
#define DEF SAME "_default"
static FILE *file(const char *stem,const char *suffix,const char *mode){
 char name[200];snprintf(name,sizeof name,"%s%s",stem,suffix);return openfile(name,mode);
}
static void save_index(const char *stem){
 FILE *f=file(stem,".tree","wb");int hd[]={0x6400,n,ne,root,rows};
 CHECK(fwrite(hd,sizeof hd,1,f)==1);
 for(int i=1;i<=n;i++)if(db[i].visited){CHECK(fwrite(&i,4,1,f)==1&&fwrite(db+i,sizeof(Node),1,f)==1);}
 int end=0;CHECK(fwrite(&end,4,1,f)==1);
 CHECK(fwrite(edges,sizeof(Edge),ne,f)==(size_t)ne);done(f);
}
static void restore(const char *stem){
 free(db);free(edges);FILE *f=file(stem,".tree","rb");int hd[5];
 CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6400);
 n=hd[1];ne=hd[2];root=hd[3];rows=hd[4];
 CHECK(n>0&&n<MAXDB&&ne>0&&ne<10000000&&root>=1&&root<=n);
 db=calloc(n+1,sizeof(Node));edges=calloc(ne,sizeof(Edge));CHECK(db&&edges);
 for(;;){int i;CHECK(fread(&i,4,1,f)==1);if(!i)break;CHECK(i>0&&i<=n&&!db[i].visited&&fread(db+i,sizeof(Node),1,f)==1&&db[i].visited);}
 CHECK(fread(edges,sizeof(Edge),ne,f)==(size_t)ne&&fgetc(f)==EOF);done(f);
}
static void trim(void){
 int out=0;
 for(int i=1;i<=n;i++)if(db[i].visited&&!(db[i].ply&1)&&!db[i].n&&db[i].win!=2)db[i].visited=0;
 Edge *fresh=calloc(ne,sizeof(Edge));CHECK(fresh);
 for(int i=1;i<=n;i++){
  Node *s=db+i;int first=out;
  for(int j=0;j<s->n;j++){
   Edge e=edges[s->first+j];
   if(db[e.to].visited)fresh[out++]=e;
  }
  s->first=first;s->n=out-first;
 }
 free(edges);edges=fresh;ne=out;
}
typedef struct {Q leaves,unbounded,late,bad;int choice,proof,under,minimax;} Eval;
static Eval *memo;
static int tieCount,tieReduced;
static int cost(int id){
 Node *s=db+id;
 if(s->win==1)return s->ply;
 if(s->v>0)return INF+1;
 return total(id);
}
static void fastest(int i){
 Node *s=db+i;
 if(s->visited)return;
 s->visited=1;
 int low=INT_MAX;
 if(!(s->ply&1))for(int j=0;j<s->n;j++){
  int c=cost(edges[s->first+j].to);if(c<low)low=c;
 }
 int out=0;
 for(int j=0;j<s->n;j++){
  Edge e=edges[s->first+j];
  if((s->ply&1)||cost(e.to)==low){edges[s->first+out++]=e;fastest(e.to);}
 }s->n=out;
}
static void filter_speed(void){
 for(int i=1;i<=n;i++)db[i].visited=0;
 fastest(root);
 Edge *fresh=calloc(ne,sizeof(Edge));CHECK(fresh);int out=0;
 for(int i=1;i<=n;i++)if(db[i].visited){
  Node *s=db+i;memcpy(fresh+out,edges+s->first,s->n*sizeof(Edge));s->first=out;out+=s->n;
 }
 free(edges);edges=fresh;ne=out;
}
static Eval solve(int i){
 if(memo[i].leaves)return memo[i];
 Node s=db[i];int white=s.ply&1;
 Eval r={0,0,0,0,-1,white,white,white?0:INF};
 if(!s.n){
  int good=(s.win==1)||(white&&s.v<0);
  int d=cost(i);
  r=(Eval){1,good&&d==INF,good&&d>33&&d<INF,!good,-1,good,good&&d<=33,good?d:INF};
 }else{
  int best=INT_MAX,tie=0,reduced=0;
  for(int j=0;j<s.n;j++){
   int k=s.first+j,u=edges[k].to;Eval a=solve(u);
   if(white){
    r.proof&=a.proof;r.under&=a.under;
    if(a.minimax>r.minimax)r.minimax=a.minimax;
    CHECK(UINT64_MAX-r.leaves>=a.leaves);
    r.leaves+=a.leaves;r.late+=a.late;r.unbounded+=a.unbounded;r.bad+=a.bad;
   }else{
    r.proof|=a.proof;r.under|=a.under;
    if(a.minimax<r.minimax)r.minimax=a.minimax;
    int c=cost(u);
    if(c<best){tie=reduced=0;}
    if(c==best){tie=1;if(a.leaves!=r.leaves)reduced=1;}
    if(c<best||(c==best&&a.leaves<r.leaves)){
     best=c;r.choice=k;r.leaves=a.leaves;r.bad=a.bad;r.late=a.late;r.unbounded=a.unbounded;
    }
   }
  }
  tieCount+=tie;tieReduced+=reduced;
 }
 return memo[i]=r;
}
static Eval evaluate(void){
 free(memo);memo=calloc(n+1,sizeof(Eval));CHECK(memo);tieCount=tieReduced=0;
 Eval a=solve(root);printf("W=%d 33=%d leaves=%llu bad=%llu unknown=%llu late=%llu ties=%d leafDecisions=%d\n",a.proof,a.under,(unsigned long long)a.leaves,(unsigned long long)a.bad,(unsigned long long)a.unbounded,(unsigned long long)a.late,tieCount,tieReduced);return a;
}

