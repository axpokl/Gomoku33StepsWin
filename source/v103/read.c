#define ALL5
#include "finish.c"
static U expected[NG];
static int counts5[NG];
static int iv5(const char *s){char *end;long k=strtol(s,&end,10);CHECK(!*end&&k>=0&&k<INT_MAX);return (int)k;}
static int fields5(char *s,char **v){s[strcspn(s,"\r\n")]=0;return fields76(s,v);}
static void patch5(void){
 char line[1024],*v[24];FILE *f=openfile(F5 "reused.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields5(line,v)==6);int j=iv5(v[0]),i=iv5(v[1]),w=point(v[2]),tr=iv5(v[3]),m=point(v[4]),d=iv5(v[5]);
  CHECK(i<G&&w<N&&j<JOBS&&route[j].rep==j&&tr<8);
  Vertex *p=g+i;CHECK(!p->to[w]&&p->d[w]==d&&p->kind[w]!=4&&rot[tr][p->m[w]]==m&&d<=route[j].limit);
  Board b=p->b;put(&b,1,w);b=turn(&b,tr);Board c=targets[j/N].board;put(&c,1,j%N);CHECK(same(&b,&c));
  hits[j]=(Hit){j,0,0,0,m,d,6,0};
 }done(f);
 f=openfile(F5 "align.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields5(line,v)==10);int i=iv5(v[0]),w=point(v[1]),m=point(v[5]),j=iv5(v[8]),tr=iv5(v[9]);
  CHECK(i<G&&w<N&&m<N&&j<JOBS&&tr<8);Vertex *p=g+i;Hit a=hits[j];
  CHECK(p->m[w]==point(v[2])&&p->d[w]==iv5(v[3])&&p->to[w]==atoi(v[4])&&a.id==j&&a.d==iv5(v[6])&&a.k==iv5(v[7])&&rot[tr][m]==a.m&&a.d<=p->mx);
  Board b=p->b;put(&b,1,w);b=turn(&b,tr);Board c=targets[j/N].board;put(&c,1,j%N);CHECK(same(&b,&c));
  p->to[w]=0;p->m[w]=m;p->kind[w]=a.k;p->d[w]=a.d;
 }done(f);
 f=openfile(F5 "intersections.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields5(line,v)==11);int j=iv5(v[0]),i=iv5(v[1]),w=iv5(v[2]),t=iv5(v[9]);CHECK(i<G&&w<N&&j<JOBS&&t<8&&rot[t][g[i].m[w]]==hits[j].m);
 }done(f);
}
static void import5(void){
 char line[8192],*v[24],name[128];int rows=0,paths=0;
 for(int part=0;part<K5;part+=10000){
  sprintf(name,F5 "wl_v102_wb5_%05d.csv",part);FILE *f=openfile(name,"rb");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields5(line,v)==9);int id=iv5(v[0]),dm=point(v[6]);CHECK(id>=part&&id<part+10000&&id<K5&&dm<N&&!expected[G+id]);Vertex *p=g+G+id;
   Board b=parse_board(v+4);CHECK(same(&p->b,&b)&&iv5(v[1])==p->ply&&iv5(v[2])==oldmx[G+id]&&*v[7]);expected[G+id]=iv5(v[3]);int freq[N]={0};rows++;
   for(int ex=0;ex<2;ex++){
    const char *s=v[7+ex];while(*s){
     int w=token76(&s),m=dm,d=0;CHECK(*s++==':');if(ex){m=token76(&s);CHECK(*s++==':'&&m!=dm);}
     while(isdigit(*s))d=10*d+*s++-'0';CHECK(*s++==':');int kind=*s++-'0';if(*s)CHECK(*s++==' ');
     CHECK(!p->d[w]&&free_at(&b,w)&&free_at(&b,m)&&m!=w&&kind>=1&&kind<=8);
     int j=id*N+w;Route r=route[j];Hit a=hits[r.rep];CHECK(a.d&&m==rot[inv[r.frame]][rot[route[r.rep].frame][a.m]]);
     CHECK(kind==8?(a.k==4&&d<=a.d):(kind==a.k&&d==a.d));p->m[w]=m;p->d[w]=d;p->kind[w]=kind;paths++;freq[m]++;
    }
   }
   for(int i=0;i<N;i++)CHECK(freq[dm]>=freq[i]);
  }done(f);
 }
 printf("read rows=%d defenses=%d\n",rows,paths);
 FILE *f=openfile(F5 "links.csv","r");CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields5(line,v)==6);int i=iv5(v[0]),w=point(v[1]),m=point(v[2]),j=G+iv5(v[3]),t=iv5(v[4]),d=iv5(v[5]);
  CHECK(i<NG&&w<N&&m<N&&j<NG&&t<8&&oldmx[j]<=d);
  if(i>=G&&!expected[i])continue;
  Vertex *p=g+i;CHECK(p->m[w]==m&&p->to[w]<=0);
  if(i<G)CHECK(p->d[w]==d);else CHECK(p->kind[w]==8&&p->d[w]==expected[j]&&hits[route[(i-G)*N+w].rep].d==d);
  Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&b,&g[j].b));p->to[w]=j;p->d[w]=d;
 }done(f);
 for(int id=0;id<K5;id++)if(expected[G+id])for(int w=0;w<N;w++)CHECK((g[G+id].kind[w]==8)==!!g[G+id].to[w]);
}
int main(void){
 input5();patch5();import5();live5[0]=1;int n=0,c=0;
 for(int d=1;d<=33;d+=2)for(int i=0;i<NG;i++)if(live5[i]&&g[i].ply==d){
  Vertex *p=g+i;n++;for(int w=0;w<N;w++){
   CHECK(!!p->d[w]==free_at(&p->b,w));if(!p->d[w])continue;
   int j=p->to[w],m=p->m[w];CHECK(j>=0&&j<NG&&p->d[w]<=oldmx[i]&&p->d[w]>=d+2&&(p->d[w]&1));
   Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));put(&b,0,m);CHECK(!!five(&b,0,m)==(p->d[w]==d+2));
   if(j){Board key,k2;canonical84(b,&key);canonical84(g[j].b,&k2);CHECK(same(&key,&k2)&&g[j].ply==d+2);live5[j]=1;}
  }
 }
 for(int i=G;i<NG;i++)CHECK(!!expected[i]==!!live5[i]);
 FILE *f=openfile(F5 "bounds.csv","r");char line[256],*v[24];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  CHECK(fields5(line,v)==5);int i=iv5(v[0]),w=point(v[1]),j=iv5(v[2]),d=iv5(v[3]),e=iv5(v[4]);CHECK(i<NG&&w<N&&j>0&&j<NG&&e<d&&g[i].to[w]==j&&g[i].d[w]==d);g[i].d[w]=e;c++;
 }done(f);
 for(int d=33;d>0;d-=2)for(int i=0;i<NG;i++)if(live5[i]&&g[i].ply==d){
  Vertex *p=g+i;int mx=0;for(int w=0;w<N;w++)if(p->d[w]){int j=p->to[w];if(j)CHECK(g[j].mx==p->d[w]);if(mx<p->d[w])mx=p->d[w];}
  CHECK(mx<=oldmx[i]&&mx>d&&(i<G||mx==expected[i]));p->mx=mx;
 }
 printf("reachable=%d reduced edges=%d root=%d graph_ok=1\n",n,c,g[0].mx);return 0;
}
