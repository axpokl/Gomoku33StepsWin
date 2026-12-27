#define AUDIT_LIBRARY
#include "../v92/audit.c"
#define DIR "map/v102/"
#define BASE "map/v90/variant/"
#define DEL "map/v95/"
#define G 1290000
#define R (390000)
#define S (710000)
typedef struct {Board b;int cost,inc;U ply,mx,active,delta;U m[N],d[N],kind[N];int *to;} Vertex;
static Vertex *g;static int blank96[N];
static int ix(int a,int id){return (a==4?S:a==3?R:a*130000)+id;}
static int layer96(int i){return i>=S?4:i>=R?3:i/130000;}
static int sub(int i){return i-ix(layer96(i),0);}
static void board96(FILE *f,Board b){for(int c=0;c<2;c++){for(int m=0;m<N;m++)if(has(&b,c,m))fputs(coord[m],f);if(!c)fputc(',',f);}}
static Board after(int i,int w,int m){Board b=g[i].b;put(&b,1,w);put(&b,0,m);return b;}
static void fill96(int l,int id,int w,int m,int d){
 Vertex *p=g+ix(l,id);CHECK(!p->d[w]&&w!=m&&free_at(&p->b,w)&&free_at(&p->b,m));p->m[w]=m;p->d[w]=d;p->kind[w]=5;
}
static void base96(void){
 char buf[1024],*r[24];FILE *f0=openfile(BASE "positions.csv","r");CHECK(fgets(buf,sizeof buf,f0));
 while(fgets(buf,sizeof buf,f0)){CHECK(fields76(buf,r)==8);int a=atoi(r[0]),i=atoi(r[1]);Vertex *p=g+ix(a,i);p->active=parents[a][i].valid=1;p->b=parse_board(r+5);p->ply=atoi(r[2]);p->mx=atoi(r[4]);}done(f0);
for(int part=0;part<=13;part++){
  char name[180],line[65536],*v[24];
  int layer=part>1?2:part;
  if(part<2)sprintf(name,"map/v90/variant/" "wl_v88_reselected_v90_%s.csv",part?"first":"base");
  else sprintf(name,"map/v90/variant/" "wl_v88_reselected_v90_second_%02d.csv",part-1);
  FILE *f=openfile(name,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==(layer==0?13:layer==1?8:9));
   int id=atoi(v[0]),col=layer==0?9:layer==1?5:6,def=point(v[col]);CHECK(def<N);
   for(int ex=0;ex<2;ex++){
    const char *s=v[col+1+ex];int d=0;
    while(*s&&*s!='\r'&&*s!='\n'){
     if(*s==' '||*s=='|'){s++;continue;}
     if(!layer&&!ex&&isdigit(*s)){d=atoi(s);s=strchr(s,'=')+1;}
     int w=token76(&s),m=def;
     if(ex){CHECK(*s++==':');m=token76(&s);}
     if(layer||ex){CHECK(*s++==':');d=atoi(s);while(isdigit(*s))s++;}
     if(layer==2){CHECK(*s++==':');while(isdigit(*s))s++;}
     if(parents[layer][id].valid)fill96(layer,id,w,m,d);
    }
   }
  }done(f);
 }



}
static void read96(int l,int part){
 char file[200],line[65536],*v[24];
 if(part<0)sprintf(file,DEL "wl_v9%d_reselected_wb%d_delta.csv",l-2,l);
 else sprintf(file,l==3?IN "wl_v90_reselected_wb3_%06d.csv":OUT "wl_v91_wb4_%06d.csv",part?20+20000*(part-1):0);
 FILE *f=openfile(file,"rb");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==14);int id=atoi(v[0]);Vertex *p=g+ix(l,id);if(p->delta)continue;
  p->active=1;p->delta=part<0;p->b=parse_board(v+9);p->ply=atoi(v[6]);p->mx=atoi(v[8]);int def=point(v[11]);
  for(int ex=0;ex<2;ex++){
   const char *s=v[12+ex];while(*s&&*s!='\r'&&*s!='\n'){
    int w=token76(&s),m=def,d=0;CHECK(*s++==':');if(ex){m=token76(&s);CHECK(*s++==':');}
    while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
    fill96(l,id,w,m,d);p->kind[w]=k;
   }
  }
 }done(f);
}
static void links96(int a){
 FILE *f=openfile(a?IN "third_links.csv":BASE "links.csv","r");char line[1024],*v[24];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==(a?7:8));int i=ix(atoi(v[0]),atoi(v[1])),w=point(v[2]),m=point(v[3]),j=ix(a?3:atoi(v[4]),atoi(v[a?4:5]));
  if(!g[j].active){CHECK(a);continue;}
  CHECK(g[i].active&&!g[i].to[w]&&g[i].m[w]==m);Board b=after(i,w,m);b=turn(&b,atoi(v[a?5:6]));CHECK(same(&b,&g[j].b));if(g[i].to==blank96)g[i].to=calloc(N,sizeof(int));g[i].to[w]=j;
 }done(f);
}
static int cost96(void){
 int nodes=0;
 for(int d=33;d>0;d-=2)for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==d){
  Vertex *p=g+i;nodes++;p->cost=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int j=p->to[w];if(j>0){CHECK(g[j].active&&g[j].ply==d+2);g[j].inc++;p->cost+=g[j].cost;}
   else if(j<0)p->cost++;
  }
 }return nodes;
}
static void original_graph(void){
 setbuf(stdout,NULL);init();init_lines();g=calloc(G,sizeof(Vertex));CHECK(g);for(int i=0;i<G;i++)g[i].to=blank96;table=calloc(4194304,sizeof(Cell));CHECK(table);
 base96();printf("base loaded\n");
 char line[1024],*v[24];FILE *f=openfile(DEL "replace.csv","r");CHECK(fgets(line,sizeof line,f));while(fgets(line,sizeof line,f))g[S+atoi(line)].delta=1;done(f);
 for(int l=3;l<=4;l++){for(int a=-1;a<14+l;a++)read96(l,a);printf("read %d\n",l);}
 links96(0);links96(1);
 f=openfile(DEL "pending_unique.csv","r");CHECK(fgets(line,sizeof line,f));int n=0;
 while(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3);Cell *z=audit_lookup(parse_board(v+1),1);z->listed=-(++n);z->rap=atoi(v[0]);}done(f);
 for(int i=S;i<G;i++)if(g[i].active){Cell *p=audit_lookup(g[i].b,1);CHECK(p->local==99);p->local=i;}
 int linked=0,missing=0,refs=0;
 for(int i=R;i<G;i++)if(g[i].active){
  Vertex *p=g+i;int cnt=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   cnt++;if(p->kind[w]!=4)continue;if(p->to==blank96)p->to=calloc(N,sizeof(int));
   Board b=after(i,w,p->m[w]),key;canonical84(b,&key);Cell *z=audit_lookup(key,0);
   if(z&&z->local>=S&&i<S){p->to[w]=z->local;linked++;}
   else if(z&&z->listed<0){p->to[w]=z->listed;refs++;}
   else missing++;
  }CHECK(cnt==N-p->ply);
 }
 int nodes=cost96(),lost=0;for(int i=1;i<G;i++)if(g[i].active&&!g[i].inc)lost++;
 printf("nodes %d lost %d linked %d pendingrefs %d other %d root %d\n",nodes,lost,linked,refs,missing,g[0].cost);
 free(table);table=NULL;
}

static int priorleaf[G];static U priorD[G];
static void load96(void){original_graph();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v96/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v96/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v96/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v96/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1043000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile( "map/v96/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v96 nodes %d\n",cost96());
}

static void load97(void){load96();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v97/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v97/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v97/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v97/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1050000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile( "map/v97/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v97 nodes %d\n",cost96());
}

static void load98(void){load97();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v98/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v98/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v98/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v98/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1060000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile( "map/v98/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v98 nodes %d\n",cost96());
}

static void load99(void){load98();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v99/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v99/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v99/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v99/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1070000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile( "map/v99/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v99 nodes %d\n",cost96());
}

static void load100(void){load99();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v100/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v100/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v100/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v100/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1130000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile( "map/v100/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v100 nodes %d\n",cost96());
}

static void load101(void){load100();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v101/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v101/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v101/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v101/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1160000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile("map/v101/tail_replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==8);int i=atoi(v[0]),w=point(v[1]),m=point(v[4]);
  CHECK(!dead[i]&&g[i].to[w]<0&&g[i].m[w]==point(v[2])&&g[i].d[w]==atoi(v[3]));
  g[i].m[w]=m;g[i].d[w]=atoi(v[5]);g[i].kind[w]=atoi(v[6]);g[i].to[w]=0;
  
 }done(f);
 f=openfile( "map/v101/links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  if(g[i].to==blank96){g[i].to=calloc(N,sizeof(int));CHECK(g[i].to);}CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);

 for(int i=0;i<G;i++)if(g[i].active){
  if(dead[i]){g[i].active=0;continue;}
  Vertex *p=g+i;p->inc=0;int mx=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   if(mx<p->d[w])mx=p->d[w];
   if(p->to[w]>0)CHECK(!dead[p->to[w]]);
  }
  p->mx=mx;
 }
 printf("v101 nodes %d\n",cost96());
}

typedef struct{int i,w,j,weight,alt,am;} Work96;
static Work96 tasks[600000];static int ntask,ids96[G];
static int compare96(const void *a,const void *b){return ((Work96*)b)->weight-((Work96*)a)->weight;}
static void index96(void){
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<G;i++)if(g[i].active){
  Board key;canonical84(g[i].b,&key);Cell *p=audit_lookup(key,1);
  ids96[i]=p->listed;p->listed=i+1;
 }
 for(int i=0;i<S;i++)if(g[i].active&&g[i].cost)for(int w=0;w<N;w++){
  int j=g[i].to[w];if(j>0&&((g[j].ply==5&&g[j].cost>=65)||(g[j].ply==7&&g[j].cost>=40)||(g[j].ply==9&&j<S&&g[j].cost>=65)))tasks[ntask++]=(Work96){i,w,j,g[j].cost,0,0};
 }
 qsort(tasks,ntask,sizeof(Work96),compare96);printf("jobs %d\n",ntask);
}
static int depth102(int j,int weight){
 int ply=g[j].ply;
 if(j<R&&ply<=7&&weight>=65)return 3;
 return (j<S&&ply<=9&&weight>=12)?2:1;
}
static unsigned __stdcall run96(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];sprintf(fn,DIR "search_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "search_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 Engine *e=activeEngines+tid;
 sprintf(fn,DIR "rapfi_%02d.csv",tid);FILE *log=openfile(fn,"wb");
 launch(e);CHECK(SetProcessAffinityMask(e->process,masks[tid]));
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=ntask)break;
  Work96 *a=tasks+t;int i=a->i,w=a->w,j=a->j,ply=g[j].ply,old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
  int hint[2]={NONE,NONE};
  if(a->weight>=200&&ply<=7){
   for(int round=0;round<2;round++){
    int nodes=round?(ply<=7?(a->weight>=3000?1800000:350000):145000):9000;
    fprintf(e->in,"INFO max_node %d\nINFO time_left 50000000\n",nodes);CHECK(!fflush(e->in));
    ask84(e,t,b,ply-1,NONE,33,nodes,hint+round,log);CHECK(hint[round]<N&&free_at(&b,hint[round]));
   }
   CHECK(!fflush(log));
  }
  int best=a->weight;
  for(int m=0;m<N;m++)if(free_at(&b,m)){
   Board z=b,key;put(&z,0,m);canonical84(z,&key);Cell *c=audit_lookup(key,0);if(!c)continue;
   for(int k=c->listed-1;k>=0;k=ids96[k]-1)if(layer96(k)>=layer96(j)&&g[k].cost<best){best=g[k].cost;a->alt=k;a->am=m;}
  }
  Option o[N];int n=choices(&b,o,N);
  Answer ans={0};int win=NONE;
  for(int x=-3;x<n&&x<20;x++){
   int m=x==-3?hint[1]:x==-2?hint[0]:x==-1?old:o[x].m;if(m>=N||(x>=0&&m==old))continue;Board z=b;put(&z,0,m);
   ans=solve91(q,z,ply,x<0?29:33,1);if(!ans.total)continue;
   cert(pf,t,w,ans,&q->tr,z,ply);win=m;InterlockedIncrement(&solved);break;
  }
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",t,i,w,old,j,ply,a->weight,a->alt,a->am,best,win,ans.total,ans.kind,ans.us,ans.tree,tid);
  CHECK(!fflush(pf)&&!fflush(f));if(!(InterlockedIncrement(&completed)%100))printf("tested=%ld strict=%ld\n",completed,solved);
 }fputs("END\n",e->in);fflush(e->in);fclose(e->in);fclose(e->out);CloseHandle(e->process);done(log);done(f);done(pf);release(q);return 0;
}
static void workers96(unsigned (__stdcall *proc)(void*)){
 cpuN=0;start_cpu();LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);hz=freq.QuadPart;vcf_limit=30000;cursor=-1;HANDLE th[20];CHECK(cpuN>=20);
 for(int i=0;i<20;i++){th[i]=(HANDLE)_beginthreadex(NULL,0,proc,(void*)(intptr_t)i,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],masks[i]));ResumeThread(th[i]);}
 for(;;){DWORD code=WaitForMultipleObjects(20,th,TRUE,group?10:INFINITE);if(code==WAIT_OBJECT_0)break;CHECK(code==WAIT_TIMEOUT);for(int h=0;h<20;h++){Engine *e=activeEngines+h;if(InterlockedCompareExchange(&e->waiting,2,1)==2){DWORD n;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&n,NULL));}}}
 for(int h=0;h<20;h++)CloseHandle(th[h]);
}
#ifndef LIB96
int main(void){load101();index96();group=CreateJobObjectA(NULL,NULL);CHECK(group);JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));workers96(run96);CloseHandle(group);printf("tested %ld strict %ld\n",completed,solved);return 0;}
#endif
