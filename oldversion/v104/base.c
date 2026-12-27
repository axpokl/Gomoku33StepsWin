#define ALL5
#include "../v103/finish.c"
#define D4 "map/v104/"
#define LIM4 (NG+30000)
static void snapshot4(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);load102();parent5();proveold5();
 FILE *f=openfile(D4 "scratch_legacy.bin","wb");int n=0;
 for(int i=0;i<G;i++)if(g[i].active){
  Vertex *p=g+i;CHECK(fwrite(&i,4,1,f)==1&&fwrite(p,sizeof *p,1,f)==1&&fwrite(p->to,4,N,f)==N);n++;
  if(p->to!=blank96)free(p->to);
 }
 done(f);CHECK(n==592944);free(g);g=calloc(LIM4,sizeof(Vertex));dest5=calloc((592944+K5)*N,sizeof(int));CHECK(g&&dest5);
 f=openfile(D4 "scratch_legacy.bin","rb");for(int k=0;k<n;k++){int i;CHECK(fread(&i,4,1,f)==1);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1);p->to=dest5+k*N;CHECK(fread(p->to,4,N,f)==N);oldmx[i]=p->mx;}
 done(f);CHECK(DeleteFileA(D4 "scratch_legacy.bin"));
 for(int i=G;i<NG;i++){Target *t=targets+i-G;Vertex *p=g+i;p->b=t->board;p->ply=t->ply;p->to=dest5+n++*N;oldmx[i]=p->mx=t->cap;}
}
static void update4(void){
 FILE *f=openfile(F5 "align.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));int n=0;
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==10);int i=atoi(v[0]),w=point(v[1]);Vertex *p=g+i;CHECK(i<G&&w<N&&p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&p->to[w]==atoi(v[4]));
 p->m[w]=point(v[5]);p->d[w]=atoi(v[6]);p->kind[w]=atoi(v[7]);p->to[w]=0;n++;}
 done(f);CHECK(n==107);
}
static U expected[NG];
static int counts5[NG];
static int iv5(const char *s){char *end;long k=strtol(s,&end,10);CHECK(!*end&&k>=0&&k<INT_MAX);return (int)k;}
static int fields5(char *s,char **v){s[strcspn(s,"\r\n")]=0;return fields76(s,v);}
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
     p->m[w]=m;p->d[w]=d;p->kind[w]=kind;paths++;freq[m]++;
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
  if(i<G)CHECK(p->d[w]==d);else CHECK(p->kind[w]==8&&p->d[w]==expected[j]);
  Board b=after(i,w,m);b=turn(&b,t);CHECK(same(&b,&g[j].b));p->to[w]=j;p->d[w]=d;
 }done(f);
 for(int id=0;id<K5;id++)if(expected[G+id])for(int w=0;w<N;w++)CHECK((g[G+id].kind[w]==8)==!!g[G+id].to[w]);
}
int main(void){
 snapshot4();update4();import5();live5[0]=1;int n=0,c=0;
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
 CHECK(n==692669&&c==537&&g[0].mx==33);
 FILE *data=openfile(D4 "scratch_graph.bin","wb");int ai=0;
 for(int i=0;i<NG;i++)if(live5[i]){
  Vertex *p=g+i;p->active=1;
  for(int w=0;w<N;w++)if(p->d[w]&&p->kind[w]==4&&!p->to[w])ai++;
  CHECK(fwrite(&i,4,1,data)==1&&fwrite(p,sizeof *p,1,data)==1&&fwrite(p->to,4,N,data)==N);
 }
 done(data);printf("AI references=%d\n",ai);CHECK(ai==154687);
 printf("reachable=%d reduced edges=%d root=%d graph_ok=1\n",n,c,g[0].mx);return 0;
}
