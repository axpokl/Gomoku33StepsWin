#include "../v88/timed.h"
#undef CHECK
#define CHECK(c) do{if(!(c)){fprintf(stderr,"v89 check failed at %d: %s\n",__LINE__,#c);exit(2);}}while(0)
#define DIR89 "map/v89/"
#define SRC89 "map/v88/variant/"
#define BASE_COUNT 6554
#define EXTRA_MAX 17406
#define PARENT_MAX (BASE_COUNT+EXTRA_MAX+1)
#define NODE_MAX 5200000
#define HASH_SIZE (1<<23)
#define SHARD 800000

typedef struct {
 Board board;
 int next, parent, sample, oldUses, newUses, work, tree;
 unsigned us;
 U w,b,view,ply,cap,required,need,kind,total,stopped,terminal;
} GraphNode;
typedef struct {
 Board board;
 int node, number, leaf, count, edges[N];
 U move[N], limit[N], ply, cap, worst, verified, pathView;
 char path[192];
} GraphParent;
static GraphNode *nodes89;
static GraphParent *parents89;
static int *hash89,*jobs89;
static int n89,p89,njobs89,extMap[EXTRA_MAX+1];
static long long baseEdges,extraEdges,internalEdges,leafEdges,tightEdges;
static int aliasParents, tightParents;
static int split89(char *str,char **f){
 str[strcspn(str,"\r\n")]=0;
 int n=0;do{CHECK(n<24);f[n++]=str;str=strchr(str,',');if(str)*str++=0;}while(str);
 return n;
}
static unsigned hashBoard(Board b){
 Q h=31;
 for(int c=0;c<2;c++)for(int j=0;j<4;j++)h=(h^b.a[c][j])*1099511628211ULL;
 return (unsigned)(h^(h>>32))&(HASH_SIZE-1);
}
static Board canonical(Board b,int *t){
 Board v=b;*t=0;
 for(int j=1;j<8;j++){Board x=turn(&b,j);if(memcmp(&x,&v,sizeof v)<0){v=x;*t=j;}}
 return v;
}
static int findNode(Board b,int create){
 int h=hashBoard(b);
 for(int k=hash89[h];k;k=nodes89[k].next)if(same(&nodes89[k].board,&b))return k;
 if(!create)return 0;
 CHECK(++n89<NODE_MAX);
 nodes89[n89].board=b;nodes89[n89].next=hash89[h];nodes89[n89].required=33;nodes89[n89].sample=-1;
 hash89[h]=n89;return n89;
}
static void checkPath(GraphParent *p){
 Board b={0};int ply=0;char path[192];strcpy(path,p->path);
 for(char *s=strtok(path," ");s;s=strtok(NULL," ")){
  s[0]=(char)tolower((unsigned char)s[0]);int m=point(s);CHECK(m<N&&free_at(&b,m));put(&b,ply%2,m);ply++;
 }
 CHECK(ply==p->ply);b=turn(&b,p->pathView);CHECK(same(&b,&p->board));
}
static void addParent(int i){
 GraphParent *p=parents89+i;checkPath(p);int t;Board b=canonical(p->board,&t);int k=findNode(b,1);
 GraphNode *n=nodes89+k;
 CHECK(!n->parent);n->parent=i+1;n->ply=p->ply;n->cap=p->cap;p->node=k;
}
static void setEdge(GraphParent *p,int w,int b,int d){
 CHECK(w<N&&b<N&&w>=0&&b>=0&&w!=b&&!p->limit[w]);
 CHECK(free_at(&p->board,w)&&free_at(&p->board,b)&&d>=p->ply+2&&d<=p->cap&&d%2);
 p->move[w]=b;p->limit[w]=d;p->count++;if(d>p->worst)p->worst=d;
}
static void readBase(void){
 FILE *f=openfile(SRC89 "wl_v87_reselected.csv","r"),*paths=openfile("map/v86/paths.csv","r");
 char line[65536],pl[1024],*r[24],*v[24];
 CHECK(fgets(line,sizeof line,f)&&fgets(pl,sizeof pl,paths));
 for(int i=0;i<BASE_COUNT;i++){
  GraphParent *p=parents89+i;Row83 *a=rows83+i;
  CHECK(fgets(line,sizeof line,f)&&split89(line,r)==13&&atoi(r[0])==i);
  CHECK(fgets(pl,sizeof pl,paths)&&split89(pl,v)>=4&&atoi(v[0])==i&&strlen(v[3])<sizeof p->path);
  strcpy(p->path,v[3]);p->number=i;p->board=a->b;p->ply=a->ply;p->cap=a->cap;
  char stones[180];snprintf(stones,sizeof stones,"%s/%s",r[3],r[4]);CHECK(!strcmp(stones,a->stones));
  CHECK(atoi(r[2])==p->ply&&atoi(r[5])==p->cap&&atoi(r[6])==N-p->ply&&atoi(r[7])==N-p->ply&&atoi(r[8])==0);
  const char *s=r[9];int def=token76(&s);CHECK(!*s&&def<N);
  s=r[10];while(*s){
   char *end;int d=strtol(s,&end,10);CHECK(*end=='=');s=end+1;
   for(;;){int w=token76(&s);setEdge(p,w,def,d);if(*s!=' ')break;s++;if(*s=='|'){CHECK(s[1]==' ');s+=2;break;}}
  }
  CHECK(p->count>0);
  s=r[11];while(*s){int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':'&&m!=def);char *end;int d=strtol(s,&end,10);setEdge(p,w,m,d);s=end+(*end==' ');}
  CHECK(p->count==N-p->ply);for(int w=0;w<N;w++)CHECK(!!p->limit[w]==!!free_at(&p->board,w));
  s=r[12];while(*s){int w=token76(&s);CHECK(*s++==':');char *end;int j=strtol(s,&end,10);CHECK(*end++==':'&&j>0&&j<BASE_COUNT);int t=*end++-'0';CHECK(t>=0&&t<8);
   Board b=p->board;put(&b,1,w);put(&b,0,p->move[w]);b=turn(&b,t);CHECK(same(&b,&rows83[j].b)&&p->limit[w]==rows83[j].cap);s=end+(*end==' ');
  }
  addParent(i);
 }
 CHECK(!fgets(line,sizeof line,f)&&!fgets(pl,sizeof pl,paths));done(f);done(paths);
 p89=BASE_COUNT;
}
static void readExtra(void){
 FILE *f=openfile(SRC89 "routes.csv","r");
 char line[65536],*r[24];CHECK(fgets(line,sizeof line,f));int total=0;
 while(fgets(line,sizeof line,f)){
  CHECK(split89(line,r)==9);int i=atoi(r[0]),w=point(r[1]),m=point(r[2]),t=atoi(r[3]),id=atoi(r[4]),j=atoi(r[5]);
  CHECK(i>=0&&i<BASE_COUNT&&w<N&&m<N&&t>=0&&t<8&&j>0&&j<=EXTRA_MAX&&atoi(r[8])==1);
  GraphParent *p=parents89+i;CHECK(p->limit[w]&&p->move[w]==m&&!p->edges[w]);p->edges[w]=j;
  Board b=p->board;put(&b,1,w);put(&b,0,m);b=turn(&b,t);int k;
  if(!extMap[j]){
   k=p89++;CHECK(p89<PARENT_MAX);extMap[j]=k+1;GraphParent *q=parents89+k;
   q->board=b;q->pathView=t;q->number=j;q->leaf=id;q->ply=p->ply+2;q->cap=p->limit[w];CHECK(strlen(r[6])<sizeof q->path);strcpy(q->path,r[6]);addParent(k);
  }else{
   k=extMap[j]-1;GraphParent *q=parents89+k;CHECK(q->leaf==id&&same(&q->board,&b)&&q->ply==p->ply+2);
   if(p->limit[w]<q->cap)q->cap=p->limit[w];
  }
  total++;
 }
 done(f);CHECK(total==18599&&p89==BASE_COUNT+17401);
 f=openfile(SRC89 "wl_v87_fill_vct1s_wb1.csv","r");CHECK(fgets(line,sizeof line,f));int num=0;
 while(fgets(line,sizeof line,f)){
  CHECK(split89(line,r)==8);int j=atoi(r[0]);CHECK(j>0&&j<=EXTRA_MAX&&extMap[j]);GraphParent *p=parents89+extMap[j]-1;
  CHECK(p->leaf==atoi(r[1])&&!p->count&&atoi(r[2])==p->cap&&atoi(r[3])<=p->cap&&atoi(r[4])==N-p->ply);
  const char *s=r[5];int def=token76(&s);CHECK(!*s&&def<N);
  for(int a=6;a<=7;a++){s=r[a];while(*s){int w=token76(&s);CHECK(*s++==':');int m=def;if(a==7){m=token76(&s);CHECK(*s++==':'&&m!=def);}char *end;int d=strtol(s,&end,10);setEdge(p,w,m,d);s=end+(*end==' ');}}
  CHECK(p->count==N-p->ply&&p->worst==atoi(r[3]));for(int w=0;w<N;w++)CHECK(!!p->limit[w]==!!free_at(&p->board,w));
  num++;
 }
 done(f);CHECK(num==17401);
}
static void addEdges(void){
 for(int i=0;i<p89;i++){
  GraphParent *p=parents89+i;Board view[8];for(int t=0;t<8;t++)view[t]=turn(&p->board,t);
  for(int w=0;w<N;w++)if(p->limit[w]){
   int b=p->move[w],d=p->limit[w];Board actual=p->board;put(&actual,1,w);CHECK(!five(&actual,1,w));put(&actual,0,b);
   int terminal=five(&actual,0,b);CHECK(terminal==(d==p->ply+2));
   Board best={0};int tbest=0;
   for(int t=0;t<8;t++){
    Board z=view[t];int tw=rot[t][w],tb=rot[t][b];z.a[1][tw>>6]|=(Q)1<<(tw&63);z.a[0][tb>>6]|=(Q)1<<(tb&63);
    if(!t||memcmp(&z,&best,sizeof z)<0){best=z;tbest=t;}
   }
   int k=findNode(best,1);GraphNode *n=nodes89+k;
   if(n->ply)CHECK(n->ply==p->ply+2&&n->terminal==terminal);else{n->ply=p->ply+2;n->terminal=terminal;}
   if(n->parent)CHECK(!terminal);
   if(p->edges[w]){
    int j=p->edges[w];CHECK(i<BASE_COUNT&&extMap[j]&&n->parent==extMap[j]);
   }
   p->edges[w]=k;
   if(i<BASE_COUNT){baseEdges++;n->oldUses++;}else{extraEdges++;n->newUses++;}
   if(!n->parent||d<parents89[n->parent-1].worst){
    if(n->parent)tightEdges++;else leafEdges++;
    if(!n->need||d<n->required){
     n->need=1;n->required=d;n->sample=i;n->w=w;n->b=b;n->view=tbest;
    }
   }else internalEdges++;
  }
  if(!(i%4000))printf("graph parents=%d nodes=%d\n",i,n89);
 }
 CHECK(baseEdges==1402772&&extraEdges==3729658);
 jobs89=calloc(n89+1,sizeof(int));CHECK(jobs89);
 for(int k=1;k<=n89;k++){
  GraphNode *n=nodes89+k;
  if(n->need){
   CHECK(n->sample>=0&&n->required>=n->ply&&n->required<=33&&n->required%2);
   jobs89[++njobs89]=k;if(n->parent)tightParents++;
  }else CHECK(n->parent);
 }
 printf("graph parents=%d all=%d jobs=%d leaf_edges=%lld internal_edges=%lld tight_edges=%lld tight_parents=%d\n",p89,n89,njobs89,leafEdges,internalEdges,tightEdges,tightParents);
}
static void graph89(void){
 LARGE_INTEGER f;CHECK(QueryPerformanceFrequency(&f));hz=f.QuadPart;
 init();init_lines();load83();
 nodes89=calloc(NODE_MAX,sizeof(GraphNode));parents89=calloc(PARENT_MAX,sizeof(GraphParent));hash89=calloc(HASH_SIZE,sizeof(int));CHECK(nodes89&&parents89&&hash89);
 readBase();readExtra();addEdges();
}
