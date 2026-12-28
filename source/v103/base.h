#define LIB96
#include "../v102/search.c"
#define TOTAL 484204
static int full[TOTAL+1],one[TOTAL+1],marks[TOTAL+1],length,ways[G],reach[G],dead[G],changed96[G],nchanges;
static void trace96(int j){
 for(int w=0;w<N;w++){
  int k=g[j].to[w];if(k>0&&g[k].cost)trace96(k);
  else if(k<0){if(!one[-k])marks[length++]=-k;one[-k]++;}
 }
}
static void load102(void){load101();static int dead[G];
 char line[8192],*v[24];FILE *f=openfile( "map/v102/removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile( "map/v102/new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile( "map/v102/replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile( "map/v102/aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1200000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile(DIR "tail_replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=atoi(v[0]),w=point(v[1]),m=point(v[4]);
  int source=atoi(v[8]),sw=point(v[9]),sm=point(v[10]),trans=atoi(v[11]);
  Board actual=after(i,w,m),verified=after(source,sw,sm);actual=turn(&actual,trans);CHECK(same(&actual,&verified)&&rot[trans][m]==sm);
  CHECK(!dead[i]&&g[i].to[w]<0&&g[i].m[w]==point(v[2])&&g[i].d[w]==atoi(v[3]));
  g[i].m[w]=m;g[i].d[w]=atoi(v[5]);g[i].kind[w]=atoi(v[6]);g[i].to[w]=0;
  
 }done(f);
 f=openfile( "map/v102/links.csv","r");CHECK(fgets(line,sizeof line,f));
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
 printf("v102 nodes %d\n",cost96());
}

static void original96(void){
 ways[0]=1;
 for(int ply=1;ply<=33;ply+=2)for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==ply){
  CHECK(ways[i]>0);for(int w=0;w<N;w++){
   int j=g[i].to[w];if(j>0)ways[j]+=ways[i];else if(j<0)full[-j]+=ways[i];
  }
 }
 int nun=0;for(int i=1;i<=TOTAL;i++)nun+=full[i]>0;FILE *f0=openfile(DIR "pending_unique.csv","r");char line[512];CHECK(fgets(line,sizeof line,f0));int need=0;while(fgets(line,sizeof line,f0))need++;done(f0);CHECK(nun==need);

 printf("pending reached %d root %d\n",nun,g[0].mx);CHECK(g[0].mx==33);
 FILE *f=openfile(DIR "upstream.csv","wb");fputs("layer,parent,ply,black,white,defense,reply,limit,target,distinct,exclusive\n",f);
 for(int i=0;i<G;i++)if(g[i].active&&g[i].cost&&g[i].ply>=3&&g[i].ply<=7){
  for(int w=0;w<N;w++){
   int j=g[i].to[w];if(j<=0||g[j].cost<20)continue;
   length=0;trace96(j);int exclusive=0;
   for(int t=0;t<length;t++){int id=marks[t];CHECK(ways[i]*one[id]<=full[id]);exclusive+=ways[i]*one[id]==full[id];one[id]=0;}
   if(exclusive<20)continue;
   fprintf(f,"%d,%d,%d,",layer96(i),sub(i),g[j].ply);board96(f,g[i].b);
   fprintf(f,",%s,%s,%d,%d,%d,%d\n",coord[w],coord[g[i].m[w]],g[i].d[w],j,length,exclusive);
  }
 }
 done(f);
}
static int old_rank(void){load102();original96();return 0;}

