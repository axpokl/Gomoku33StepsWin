#include "../v104/core.h"
#undef NG
#undef LIM4
#define NG 1454726
#define LIM4 1600000
#define PRE "map/v107/extended/"
#define D8 "map/v108/"
static U live7[LIM4];
static int read7(FILE *f,char *s,char **v,int n){if(!fgets(s,32768,f))return 0;s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==n);return 1;}
static FILE *header7(char *path){FILE *f=openfile(path,"rb");char s[1024];CHECK(fgets(s,sizeof s,f));return f;}
static void base8(void){int *mem=dest5;
 FILE *f=openfile("map/v108/scratch_graph.bin","rb");int i,n=0;char row[32768],*v[32];
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<1419726&&!g[i].active&&n<649845);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);p->to=mem+n++*N;CHECK(fread(p->to,4,N,f)==N);
 }CHECK(n==649845);done(f);
 f=header7(PRE "removed.csv");while(read7(f,row,v,3)){i=atoi(v[0]);CHECK(g[i].active);g[i].active=0;}done(f);
 f=header7(PRE "change.csv");while(read7(f,row,v,11)){
  i=atoi(v[0]);Vertex *p=g+i;int w=point(v[1]);CHECK(p->active&&w<N&&p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&p->to[w]==atoi(v[4]));
  p->m[w]=point(v[5]);p->d[w]=atoi(v[6]);p->kind[w]=atoi(v[7]);p->to[w]=atoi(v[8]);
 }done(f);
 f=header7(PRE "new.csv");while(read7(f,row,v,8)){
  i=atoi(v[0]);CHECK(i>=1419726&&i<NG&&!g[i].active&&n<685000);Vertex *p=g+i;p->active=1;p->b=parse_board(v+3);p->mx=atoi(v[2]);p->ply=atoi(v[1]);p->to=mem+n++*N;int dm=point(v[5]);
  for(int e=0;e<2;e++){const char *s=v[6+e];while(*s){int w=token76(&s),m=dm;CHECK(w<N&&!p->d[w]&&*s++==':');if(e){m=token76(&s);CHECK(m!=dm&&*s++==':');}
   int d=0,j=0;while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==':'){s++;while(isdigit(*s))j=j*10+*s++-'0';}if(*s)CHECK(*s++==' ');
   p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;
  }}
 }done(f);
 f=header7(PRE "bounds.csv");while(read7(f,row,v,5)){
  i=atoi(v[0]);int w=point(v[1]);Vertex *p=g+i;CHECK(p->active&&p->to[w]==atoi(v[2])&&p->d[w]==atoi(v[3]));p->d[w]=atoi(v[4]);
 }done(f);
 f=header7(PRE "parents.csv");while(read7(f,row,v,8)){i=atoi(v[0]);CHECK(g[i].active);g[i].mx=atoi(v[3]);}done(f);
}

static void emit9(char*file,char*dest){
 FILE*f=header7(file),*o=openfile(dest,"wb");char row[32768],*v[32];int n=0,edges=0,strict=0;
 int live=0;for(int i=0;i<LIM4;i++)live+=!!g[i].active;
 memset(live7,0,sizeof live7);
 while(read7(f,row,v,8)){
 int i=atoi(v[0]);CHECK(i>=0&&i<LIM4&&!live7[i]++);Vertex*p=g+i;Board b=parse_board(v+3);
 CHECK(p->active&&same(&p->b,&b)&&p->mx==atoi(v[2])&&p->ply==atoi(v[1]));
 int dm=point(v[5]);U rep[N];memset(rep,dm,N);int link[N]={0};const char*s=v[6];
 while(*s){int w=token76(&s);CHECK(w<N&&*s++==':');rep[w]=token76(&s);if(*s)CHECK(*s++==' ');}
 s=v[7];while(*s){int w=token76(&s),j=0;CHECK(w<N&&*s++==':');while(isdigit(*s))j=j*10+*s++-'0';CHECK(j>0&&j<LIM4&&*s++==':');s++;link[w]=j;if(*s)CHECK(*s++==' ');}
 int mx=0;for(int w=0;w<N;w++){int d=p->d[w];CHECK(!!d==free_at(&b,w));if(!d)continue;
 CHECK(p->m[w]==rep[w]&&p->to[w]==link[w]&&d<=p->mx&&d>=p->ply+2&&(d&1)&&d<=33);
 if(link[w])CHECK(g[link[w]].mx==d);else strict+=d<p->mx;
 if(mx<d)mx=d;edges++;
 }CHECK(mx==p->mx&&fwrite(p->d,1,N,o)==N);n++;
 }done(o);done(f);CHECK(live==n);printf("%s parents=%d edges=%d tighter_leaves=%d\n",file,n,edges,strict);
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();g=calloc(LIM4,sizeof(Vertex));dest5=calloc(810000*N,4);CHECK(g&&dest5);base8();
 emit9(PRE "play_00.csv","map/v109/cap107.bin");
 int n=685000,i;char row[32768],*v[32];FILE*f;
 f=header7(D8 "removed.csv");while(read7(f,row,v,3)){i=atoi(v[0]);CHECK(g[i].active);g[i].active=0;}done(f);
 f=header7(D8 "change.csv");while(read7(f,row,v,11)){
  i=atoi(v[0]);Vertex *p=g+i;int w=point(v[1]);CHECK(p->active&&w<N&&p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&p->to[w]==atoi(v[4]));
  p->m[w]=point(v[5]);p->d[w]=atoi(v[6]);p->kind[w]=atoi(v[7]);p->to[w]=atoi(v[8]);
 }done(f);
 f=header7(D8 "new.csv");while(read7(f,row,v,8)){
  i=atoi(v[0]);CHECK(i>=NG&&i<LIM4&&!g[i].active&&n<810000);Vertex *p=g+i;p->active=1;p->b=parse_board(v+3);p->mx=atoi(v[2]);p->ply=atoi(v[1]);p->to=dest5+n++*N;int dm=point(v[5]);
  for(int e=0;e<2;e++){const char *s=v[6+e];while(*s){int w=token76(&s),m=dm;CHECK(w<N&&!p->d[w]&&*s++==':');if(e){m=token76(&s);CHECK(m!=dm&&*s++==':');}
   int d=0,j=0;while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==':'){s++;while(isdigit(*s))j=j*10+*s++-'0';}if(*s)CHECK(*s++==' ');
   p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;
  }}
 }done(f);
 f=header7(D8 "bounds.csv");while(read7(f,row,v,5)){
  i=atoi(v[0]);int w=point(v[1]);Vertex *p=g+i;CHECK(p->active&&p->to[w]==atoi(v[2])&&p->d[w]==atoi(v[3]));p->d[w]=atoi(v[4]);
 }done(f);
 f=header7(D8 "parents.csv");while(read7(f,row,v,8)){i=atoi(v[0]);CHECK(g[i].active);g[i].mx=atoi(v[3]);}done(f);

 emit9(D8 "play_00.csv","map/v109/cap108.bin");
}
