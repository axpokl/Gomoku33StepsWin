#include "../v104/core.h"
#define DIR7 "map/v107/extended/"
#define L7 (LIM4+35000)
static U live7[L7],ex7[L7];
static int parts7,rows7;
static FILE *play7(int h,const char *mode7){char s[100];sprintf(s,DIR7 "play_%02d.csv",h);return openfile(s,mode7);}
static int read7(FILE *f,char *s,char **v,int n){if(!fgets(s,32768,f))return 0;s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==n);return 1;}
static FILE *header7(char *path){FILE *f=openfile(path,"rb");char s[1024];CHECK(fgets(s,sizeof s,f));return f;}
int main(void){
 setbuf(stdout,NULL);init();init_lines();g=calloc(L7,sizeof(Vertex));int *mem=calloc(685000*N,4);CHECK(mem&&g);
 FILE *f=openfile("map/v107/scratch_graph.bin","rb");int i,n=0;char row[32768],*v[32];
 while(fread(&i,4,1,f)==1){
  CHECK(i>=0&&i<LIM4&&!g[i].active&&n<649845);Vertex *p=g+i;CHECK(fread(p,sizeof *p,1,f)==1&&p->active);p->to=mem+n++*N;CHECK(fread(p->to,4,N,f)==N);
 }CHECK(n==649845);done(f);
 f=header7(DIR7 "removed.csv");while(read7(f,row,v,3)){i=atoi(v[0]);CHECK(g[i].active);g[i].active=0;}done(f);
 f=header7(DIR7 "change.csv");while(read7(f,row,v,11)){
  i=atoi(v[0]);Vertex *p=g+i;int w=point(v[1]);CHECK(p->active&&w<N&&p->m[w]==point(v[2])&&p->d[w]==atoi(v[3])&&p->to[w]==atoi(v[4]));
  p->m[w]=point(v[5]);p->d[w]=atoi(v[6]);p->kind[w]=atoi(v[7]);p->to[w]=atoi(v[8]);
 }done(f);
 f=header7(DIR7 "new.csv");while(read7(f,row,v,8)){
  i=atoi(v[0]);CHECK(i>=LIM4&&i<L7&&!g[i].active&&n<685000);Vertex *p=g+i;p->active=1;p->b=parse_board(v+3);p->mx=atoi(v[2]);p->ply=atoi(v[1]);p->to=mem+n++*N;int dm=point(v[5]);
  for(int e=0;e<2;e++){const char *s=v[6+e];while(*s){int w=token76(&s),m=dm;CHECK(w<N&&!p->d[w]&&*s++==':');if(e){m=token76(&s);CHECK(m!=dm&&*s++==':');}
   int d=0,j=0;while(isdigit(*s))d=d*10+*s++-'0';CHECK(*s++==':');int k=*s++-'0';if(*s==':'){s++;while(isdigit(*s))j=j*10+*s++-'0';}if(*s)CHECK(*s++==' ');
   p->m[w]=m;p->d[w]=d;p->kind[w]=k;p->to[w]=j;
  }}
 }done(f);
 f=header7(DIR7 "bounds.csv");while(read7(f,row,v,5)){
  i=atoi(v[0]);int w=point(v[1]);Vertex *p=g+i;CHECK(p->active&&p->to[w]==atoi(v[2])&&p->d[w]==atoi(v[3]));p->d[w]=atoi(v[4]);
 }done(f);
 f=header7(DIR7 "parents.csv");while(read7(f,row,v,8)){i=atoi(v[0]);CHECK(g[i].active);g[i].mx=atoi(v[3]);}done(f);
 int size=0,parents=0,links=0,ai=0,dft=0,c13=0,n13=0,z13=0;long long white=0;live7[0]=1;f=NULL;
 for(int ply=1;ply<=31;ply+=2)for(i=0;i<L7;i++)if(g[i].active&&g[i].ply==ply){
  Vertex *p=g+i;CHECK(live7[i]&&stones(p->b)==ply);int freq[N]={0},dm=0,mx=0;
  int frames[N]={0};
  for(int w=0;w<N;w++){
   CHECK(free_at(&p->b,w)==!!p->d[w]);if(!p->d[w])continue;
   int m=p->m[w],d=p->d[w],j=p->to[w];CHECK(m<N&&m!=w&&free_at(&p->b,m)&&d%2&&d>=ply+2&&d<=33);Board b=after(i,w,m);
   CHECK(!five(&b,1,w)&&!!five(&b,0,m)==(d==ply+2));if(mx<d)mx=d;white++;
   if(++freq[m]>freq[dm])dm=m;
   if(j){CHECK(j>0&&j<L7&&g[j].active&&g[j].ply==ply+2&&g[j].mx==d);
    int t;for(t=0;t<8;t++){Board y=turn(&g[j].b,t);if(same(&b,&y))break;}CHECK(t<8);frames[w]=t;live7[j]=1;links++;}
   else if(p->kind[w]==4)ai++;
  }
  CHECK(mx==p->mx);dft+=freq[dm];parents++;if(ply==13){c13++;n13+=212;z13+=freq[dm];}
  if(!f||ftell(f)>49000000){if(f)done(f);f=play7(parts7++,"wb");fputs("parent,ply,limit,black,white,default,exceptions,links\n",f);}
  fprintf(f,"%d,%d,%d,",i,ply,mx);board96(f,p->b);fprintf(f,",%s,",coord[dm]);
  int a=0;for(int w=0;w<N;w++)if(p->d[w]&&p->m[w]!=dm){if(a++)fputc(' ',f);fprintf(f,"%s:%s",coord[w],coord[p->m[w]]);}
  a=0;fputc(',',f);for(int w=0;w<N;w++)if(p->to[w]){if(a++)fputc(' ',f);fprintf(f,"%s:%d:%d",coord[w],p->to[w],frames[w]);}fputc(10,f);
 }done(f);
 for(int h=0;h<parts7;h++){
  f=play7(h,"rb");CHECK(fgets(row,sizeof row,f));while(read7(f,row,v,8)){
   i=atoi(v[0]);Vertex *p=g+i;Board b=parse_board(v+3);CHECK(live7[i]&&!ex7[i]++&&p->ply==atoi(v[1])&&p->mx==atoi(v[2])&&same(&b,&p->b));rows7++;
   int dm=point(v[5]);CHECK(dm<N);U reps[N];memset(reps,dm,N);int child[N]={0};
   const char *s=v[6];while(*s){int w=token76(&s);CHECK(*s++==':'&&w<N&&p->d[w]&&reps[w]==dm);reps[w]=token76(&s);CHECK(reps[w]!=dm);if(*s)CHECK(*s++==' ');}
   s=v[7];while(*s){int w=token76(&s),j=0;CHECK(w<N&&!child[w]&&*s++==':');while(isdigit(*s))j=j*10+*s++-'0';CHECK(*s++==':'&&j==p->to[w]&&j>0);int t=*s++-'0';CHECK(t>=0&&t<8);Board x=turn(&g[j].b,t),y=after(i,w,reps[w]);CHECK(same(&x,&y));child[w]=j;if(*s)CHECK(*s++==' ');}
   for(int w=0;w<N;w++)if(p->d[w])CHECK(reps[w]==p->m[w]&&child[w]==p->to[w]);
  }done(f);
 }
 CHECK(rows7==parents);f=header7(DIR7 "graph.csv");CHECK(read7(f,row,v,10)&&atoi(v[0])==parents&&atoi(v[5])==white&&atoi(v[6])==white-links&&atoi(v[7])==ai&&atoi(v[9])==g[0].mx);done(f);
 printf("parents=%d white=%lld links=%d default=%d exceptions=%lld H8=%d parts=%d checked=1\n",parents,white,links,dft,white-dft,g[0].mx,parts7);
 printf("ply13 parents=%d white=%d default=%d exceptions=%d\n",c13,n13,z13,n13-z13);
}
