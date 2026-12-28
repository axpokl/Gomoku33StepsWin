#define PATHLIB
#include "best.c"
/* Retain a single legal root orientation for each reachable parent. */
static int from4[LIM4],defense4[LIM4];
static U frame4[LIM4];
static int play4(int i,Board *p,FILE *f){
 if(!i){put(p,0,112);fputs("h8",f);return 1;}
 int j=from4[i],w=defense4[i],n=play4(j,p,f);
 int t=frame4[j],a=rot[t][w],b=rot[t][g[j].m[w]];put(p,1,a);CHECK(!five(p,1,a));put(p,0,b);CHECK(!five(p,0,b));
 fprintf(f," %s %s",coord[a],coord[b]);Board y=turn(&g[i].b,frame4[i]);CHECK(same(p,&y));return n+2;
}
int main(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);input4();loadpool4();readchanges4();attach6();reduce6();
 for(int i=0;i<LIM4;i++)from4[i]=-1;from4[0]=0;
 for(int d=1;d<33;d+=2)for(int i=0;i<LIM4;i++)if(reach4[i]&&g[i].ply==d){
  CHECK(from4[i]>=0);for(int w=0;w<N;w++){
   int j=g[i].to[w];if(j<=0||from4[j]>=0)continue;
   Board b=after(i,w,g[i].m[w]);int t=0;while(t<8){Board x=turn(&g[j].b,t);if(same(&b,&x))break;t++;}
   CHECK(t<8);frame4[j]=compose[frame4[i]][t];from4[j]=i;defense4[j]=w;
  }
 }
 FILE *r=openfile(V7 "ranked.csv","rb"),*out=openfile(V7 "paths.csv","wb");char line[16384],*v[24];
 CHECK(fgets(line,sizeof line,r));fputs("parent,ply,limit,pending,path,default,defenses\n",out);
 int rows=0;
 while(fgets(line,sizeof line,r)){
  CHECK(fields76(line,v)==11);int i=atoi(v[0]);CHECK(reach4[i]);Vertex *p=g+i;int t=frame4[i],normal=point(v[6]),n=0;
  fprintf(out,"%d,%d,%d,%d,",i,p->ply,p->mx,atoi(v[5]));Board b={0};CHECK(play4(i,&b,out)==p->ply);CHECK(normal<N);fprintf(out,",%s,",coord[rot[t][normal]]);
  for(int w=0;w<N;w++)if(!p->to[w]&&p->d[w]&&p->kind[w]==4){
   int a=rot[t][w],m=rot[t][p->m[w]];Board z=b;put(&z,1,a);put(&z,0,m);Board x=after(i,w,p->m[w]);x=turn(&x,t);CHECK(same(&z,&x));
   if(n++)fputc(' ',out);fprintf(out,"%s:%s:%d",coord[a],coord[m],p->d[w]);
  }
  CHECK(n==atoi(v[5]));fputc(10,out);rows++;
 }
 done(r);done(out);printf("H8 paths=%d\n",rows);return 0;
}
