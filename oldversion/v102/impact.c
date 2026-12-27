#define LIB96
#include "search.c"
#define TOTAL 484204
static int full[TOTAL+1],one[TOTAL+1],marks[TOTAL+1],length,ways[G],reach[G],dead[G],changed96[G],nchanges;
static void trace96(int j){
 for(int w=0;w<N;w++){
  int k=g[j].to[w];if(k>0&&g[k].cost)trace96(k);
  else if(k<0){if(!one[-k])marks[length++]=-k;one[-k]++;}
 }
}
static void original96(void){
 ways[0]=1;
 for(int ply=1;ply<=33;ply+=2)for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==ply){
  CHECK(ways[i]>0);for(int w=0;w<N;w++){
   int j=g[i].to[w];if(j>0)ways[j]+=ways[i];else if(j<0)full[-j]+=ways[i];
  }
 }
 int nun=0;for(int i=1;i<=TOTAL;i++)nun+=full[i]>0;CHECK(nun==100678);
 FILE *f=openfile(DIR "replace.csv","r"),*out=openfile(DIR "impact.csv","wb");
 char line[512],*v[24];CHECK(fgets(line,sizeof line,f));fputs("task,layer,parent,ply,black,white,defense,old_move,new_move,new_bound,kind,distinct_before,exclusive_before\n",out);
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]),j=ix(atoi(v[5]),atoi(v[6]));
  CHECK(g[i].to[w]==j&&g[i].m[w]==point(v[4]));
  int alone=0;length=0;trace96(j);
  for(int t=0;t<length;t++){int id=marks[t];CHECK(ways[i]*one[id]<=full[id]);alone+=ways[i]*one[id]==full[id];one[id]=0;}
  fprintf(out,"%s,%s,%s,%d,",v[0],v[1],v[2],g[i].ply+2);board96(out,g[i].b);fprintf(out,",%s,%s,%s,%s,%s,%d,%d\n",v[3],v[4],v[7],v[8],v[9],length,alone);
 }done(f);done(out);
}
static U bits96[1<<24];
static unsigned fp96(Board b){Q h=17;for(int a=0;a<2;a++)for(int k=0;k<4;k++)h=(h^b.a[a][k])*1099511628211ULL;return (h^(h>>32))&16777215;}
static U edits[G][29];static void audit96(void){
 char line[8192],*v[24];FILE *f=openfile(DIR "removed.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==2);dead[ix(atoi(v[0]),atoi(v[1]))]=1;}done(f);
 f=openfile(DIR "new.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==7);int i=atoi(v[0]);Vertex *p=g+i;CHECK(!p->active);p->active=1;p->ply=atoi(v[2]);p->b=parse_board(v+3);
  const char *s=v[6];while(*s&&*s!='\r'&&*s!='\n'){
   int w=token76(&s);CHECK(*s++==':');int m=token76(&s);CHECK(*s++==':');int d=atoi(s);while(isdigit(*s))s++;CHECK(*s++==':');int k=*s++-'0';if(*s==' ')s++;
   CHECK(!p->d[w]);p->m[w]=m;p->d[w]=d;p->kind[w]=k;
  }
 }done(f);
 f=openfile(DIR "replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=ix(atoi(v[1]),atoi(v[2])),w=point(v[3]);CHECK(!dead[i]);edits[i][w/8]|=1<<(w%8);g[i].m[w]=point(v[7]);g[i].d[w]=atoi(v[8]);g[i].kind[w]=atoi(v[9]);g[i].to[w]=0;
 }done(f);
 f=openfile(DIR "aligned.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]),w=point(v[1]),m=point(v[3]),d=atoi(v[4]),k=atoi(v[5]),j=atoi(v[6]),u=point(v[7]),t=atoi(v[8]);
  CHECK(i>=1200000?g[i].m[w]==m:g[i].m[w]==point(v[2]));
  Board b=after(i,w,m),z=after(j,u,g[j].m[u]);b=turn(&b,t);
  CHECK(same(&b,&z)&&rot[t][m]==g[j].m[u]&&g[j].d[u]==d&&g[j].kind[u]==k);
  edits[i][w/8]|=1<<(w%8);if(g[i].to!=blank96)g[i].to[w]=0;
  g[i].m[w]=m;g[i].d[w]=d;g[i].kind[w]=k;
 }done(f);
 f=openfile(DIR "tail_replace.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==13);int i=atoi(v[0]),w=point(v[1]),m=point(v[4]);
  int source=atoi(v[8]),sw=point(v[9]),sm=point(v[10]),trans=atoi(v[11]);
  Board actual=after(i,w,m),verified=after(source,sw,sm);actual=turn(&actual,trans);CHECK(same(&actual,&verified)&&rot[trans][m]==sm);
  CHECK(!dead[i]&&g[i].to[w]<0&&g[i].m[w]==point(v[2])&&g[i].d[w]==atoi(v[3]));
  g[i].m[w]=m;g[i].d[w]=atoi(v[5]);g[i].kind[w]=atoi(v[6]);g[i].to[w]=0;
  edits[i][w/8]|=1<<(w%8);
 }done(f);
 f=openfile(DIR "links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==6);int i=atoi(v[0]),w=point(v[1]),m=point(v[2]),j=atoi(v[3]),t=atoi(v[4]);
  if(g[i].to==blank96){g[i].to=calloc(N,sizeof(int));CHECK(g[i].to);}CHECK(!dead[i]&&!dead[j]&&g[i].m[w]==m&&g[i].to!=blank96&&g[i].ply+2==g[j].ply);Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&g[j].b,&b));
  g[i].to[w]=j;g[i].d[w]=atoi(v[5]);
 }done(f);
 reach[0]=1;int seen=0;
 for(int ply=1;ply<=33;ply+=2)for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==ply){
  if(dead[i]){CHECK(!reach[i]);continue;}CHECK(reach[i]);seen++;
  int mx=0;for(int w=0;w<N;w++){
   Vertex *p=g+i;CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   CHECK(p->m[w]!=w&&free_at(&p->b,p->m[w])&&p->d[w]%2&&p->d[w]<=33&&p->d[w]>=ply+2);
   if(mx<p->d[w])mx=p->d[w];int j=p->to[w];if(j>0)reach[j]=1;
  }g[i].mx=mx;
 }
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int i=0;i<G;i++)if(reach[i])for(int w=0;w<N;w++)if(g[i].d[w]){
  int j=g[i].to[w];if(j>0)CHECK(reach[j]&&g[i].d[w]==g[j].mx);
  if(i>=1200000||(edits[i][w/8]&(1<<(w%8)))){
   Board b=g[i].b,k;put(&b,1,w);int t=canonical84(b,&k);Cell *z=audit_lookup(k,1);z->listed=1+rot[t][g[i].m[w]];z->rap=i;z->local=w;
   for(int x=0;x<8;x++)bits96[fp96(turn(&b,x))]=1;
  }
 }
 int conflicts=0;FILE *cf=openfile(DIR "conflict.csv","wb");
 for(int i=0;i<G;i++)if(reach[i])for(int w=0;w<N;w++)if(g[i].d[w]){
  Board b=g[i].b,k;put(&b,1,w);if(!bits96[fp96(b)])continue;
  int t=canonical84(b,&k);Cell *z=audit_lookup(k,0);
  if(z&&z->listed!=1+rot[t][g[i].m[w]]){Board one=after(i,w,g[i].m[w]),two=after(z->rap,z->local,g[z->rap].m[z->local]),a1,a2;canonical84(one,&a1);canonical84(two,&a2);
     int chosenm=rot[inv[t]][z->listed-1];fprintf(cf,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",z->rap,z->local,i,w,g[i].m[w],chosenm,g[i].d[w],g[i].to[w],g[i].kind[w],same(&a1,&a2));conflicts++;}
 }
 done(cf);CHECK(!conflicts);printf("reachable %d root %d changed white positions conflict=%d\n",seen,g[0].mx,conflicts);
}
int main(void){load101();original96();audit96();return 0;}
