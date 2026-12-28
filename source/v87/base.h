/* Only the first white reply layer of the corrected book is enumerated. */
#define main old76
#include "../v73/layers.c"
#undef main
static int number76(const char *s,int high){
 char *e;long v=strtol(s,&e,10);CHECK(*s&&!*e&&v>=0&&v<=high);return (int)v;
}
static int token76(const char **s){
 const char *p=*s;int x=tolower((unsigned char)*p++)-'a';CHECK(x>=0&&x<15&&isdigit((unsigned char)*p));
 int y=*p++-'0';if(isdigit((unsigned char)*p))y=y*10+*p++-'0';
 CHECK(y>0&&y<=15);*s=p;return x+15*(y-1);
}
static int fields76(char *s,char **r){
 int count=0;while(s&&count<24){r[count++]=s;char *p=strchr(s,',');if(!p)break;*p=0;s=p+1;}
 return count;
}
#define COUNT83 6554
#define INPUT83 "map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv"
#define OUT83 "map/v87/"
typedef struct { Board b;int ply,cap,best,spent; char stones[180]; } Row83;
static Row83 rows83[COUNT83];
static int ids[COUNT83],n83,mode83,long83,capmode,lo83,hi83;
static FILE *log83;
static CRITICAL_SECTION lock83;
static void load83(void){
 FILE *f=openfile(INPUT83,"r");char s[65536],*r[24];CHECK(fgets(s,sizeof s,f));
 for(int id=0;id<COUNT83;id++){
  CHECK(fgets(s,sizeof s,f)&&fields76(s,r)>=10&&atoi(r[0])==id);
  Row83 *u=rows83+id;u->ply=atoi(r[2]);u->cap=atoi(r[6]);
  CHECK(u->ply%2&&u->ply>0&&u->ply<u->cap&&u->cap<=33&&u->cap%2);
  CHECK(strlen(r[3])+strlen(r[4])<150);sprintf(u->stones,"%s/%s",r[3],r[4]);
  const char *p[2]={r[3],r[4]};
  for(int i=0;i<u->ply;i++){
   int c=i&1,m=token76(&p[c]);CHECK(free_at(&u->b,m));put(&u->b,c,m);CHECK(!five(&u->b,c,m));
  }
  CHECK(!*p[0]&&!*p[1]&&has(&u->b,0,112));
 }
 CHECK(!fgets(s,sizeof s,f));done(f);
}

#define DIR84 "map/v87/"
#define MAX84 1402800
typedef struct {Board b;int next,id,w,cap,ply,t,book,def;} Slot84;
static Slot84 slots84[MAX84];
static int count84,all84,used84[COUNT83][N],tr84[COUNT83][N],old84[COUNT83][N],link84[COUNT83][N];
static int child87[MAX84],prior87[MAX84],early87[COUNT83];
static int def84[COUNT83],null84[COUNT83],hint84[MAX84],kind84[MAX84];
static int canonical84(Board b,Board *dst){
 *dst=b;int best=0;
 for(int t=1;t<8;t++){Board z=turn(&b,t);if(memcmp(&z,dst,sizeof b)<0){best=t;*dst=z;}}
 return best;
}
static int hash84(Board b){
 Q h=31;for(int i=0;i<2;i++)for(int j=0;j<4;j++)h=(h^b.a[i][j])*1099511628211ULL;
 return (h^(h>>32))&(HSIZE-1);
}
static void enumerate84(void){
 init();init_lines();load83();memset(old84,-1,sizeof old84);
 FILE *f=openfile(INPUT83,"r");char s[65536],*r[24];CHECK(fgets(s,sizeof s,f));int links=0,conflicts=0;
 for(int i=0;i<COUNT83;i++){
  Row83 *u=rows83+i;CHECK(fgets(s,sizeof s,f)&&fields76(s,r)==10);
  int nlinks=0;char *p=r[9];
  while(isalpha((unsigned char)*p)){
   int m=token76((const char**)&p);CHECK(*p++=='=');int w=token76((const char**)&p);CHECK(*p++==':');
   char *end;int to=strtol(p,&end,10);CHECK(*end++==':'&&to>=0&&to<COUNT83&&*end>='0'&&*end<='7');int t=*end++-'0';
   CHECK(old84[i][w]<0);old84[i][w]=m;link84[i][w]=to;
   Board a=u->b;put(&a,1,w);put(&a,0,m);Board dst=turn(&a,t),z=turn(&rows83[to].b,t);
   CHECK((same(&dst,&rows83[to].b)||same(&a,&z))&&rows83[to].cap<=u->cap);
   p=end;if(*p==' '){CHECK(!strncmp(p," | ",3));p+=3;}links++;nlinks++;
  }CHECK(nlinks==atoi(r[7]));
  for(int w=0;w<N;w++)if(free_at(&u->b,w)){
   Board b=u->b;put(&b,1,w);Board v;int t=canonical84(b,&v),h=hash84(v),k=heads[h];
   while(k&&!same(&slots84[k].b,&v))k=slots84[k].next;
   if(!k){
    k=++count84;CHECK(k<MAX84);slots84[k]=(Slot84){v,heads[h],i,w,u->cap,u->ply+1,t,NONE,NONE};heads[h]=k;
   }
   Slot84 *a=slots84+k;CHECK(a->ply==u->ply+1);
   if(a->cap>u->cap)a->cap=u->cap;
   if(old84[i][w]>=0){
    int m=rot[t][old84[i][w]];if(a->book<N&&a->book!=m)conflicts++;
    if(a->book==NONE)a->book=m;
   }
   used84[i][w]=k;tr84[i][w]=t;all84++;
  }
 }
 done(f);CHECK(links==7173&&count84==1245129&&all84==1402772);
 printf("white=%d unique=%d old=%d conflicts=%d\n",all84,count84,links,conflicts);
}
static void hints87(void){
 FILE *f=openfile(DIR84 "hints.csv","r");char s[256];CHECK(fgets(s,sizeof s,f));
 for(int k=1;k<=count84;k++){
   int q,i,w,c,m,j;Slot84 *a=slots84+k;
   CHECK(fgets(s,sizeof s,f)&&sscanf(s,"%d,%d,%d,%d,%d,%d",&q,&i,&w,&c,&m,&j)==6);
   CHECK(k==q&&a->id==i&&a->w==w&&c<=a->cap&&c>a->ply&&c%2&&j>=0&&j<COUNT83);
   CHECK(m==NONE||(m>=0&&m<N&&free_at(&a->b,m)));
   CHECK(j?(a->book==m&&m<N&&c<=rows83[j].cap):(a->book==NONE&&c==a->cap));
   if(j){ Board bb=a->b;put(&bb,0,m);int found=0;
    for(int t=0;t<8;t++){Board z=turn(&bb,t);if(same(&z,&rows83[j].b))found=1;}CHECK(found);
   }
   child87[k]=j;prior87[k]=m;a->cap=c;
 }
 CHECK(!fgets(s,sizeof s,f));done(f);
}
static unsigned __stdcall plan84(void *arg){
 (void)arg;Search *q=workspace(),*z=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=COUNT83)break;
  Row83 *u=rows83+i;int m=NONE,d=prove(q,&u->b,u->ply+1,u->cap,50000,&m);
  if(!d){
   int freq[N]={0},high=0;
   for(int w=0;w<N;w++)if(old84[i][w]>=0){int j=old84[i][w];if(++freq[j]>high){m=j;high=freq[j];}}
  }
  def84[i]=m;null84[i]=d;
  for(int w=0;w<N;w++){
   int k=used84[i][w];if(!k)continue;Slot84 *a=slots84+k;if(a->id!=i||a->w!=w)continue;
   int t=a->t;Board b=u->b;put(&b,1,w);
   if(five(&b,1,w)){kind84[k]=5;hint84[k]=NONE;continue;}
   int y=NONE,source=0;
   if(a->book<N){y=rot[inv[t]][a->book];source=1;}
   if(y==NONE&&prior87[k]<N){y=rot[inv[t]][prior87[k]];source=6;}
   if(y==NONE&&m<N&&m!=w&&d){
    Board b2=b;put(&b2,0,m);
    if(five(&b2,0,m)||replay_win(&q->tr,&b2,1,q->vct,d-u->ply-2)){y=m;source=2;}
   }
   if(y==NONE&&use_move(z,b,a->ply,a->cap,m,700)){y=m;source=2;}
   if(y==NONE){
    int mv=NONE;if(prove(z,&b,a->ply,a->cap,1100,&mv)){y=mv;source=3;}
   }
   if(y==NONE&&m<N&&m!=w){y=m;source=4;}
   if(y<N)CHECK(free_at(&b,y));
   kind84[k]=source;hint84[k]=y<N?rot[t][y]:NONE;
  }
  InterlockedIncrement(&finished);
 }
 release(q);release(z);return 0;
}
static void prepare84(void){
 pool(14,plan84);CHECK(finished==COUNT83);
 FILE *f=openfile(DIR84 "candidates.csv","wb");
 fputs("task,parent,white_point,orientation,limit,black_hint,source\n",f);
 int n[7]={0};
 for(int k=1;k<=count84;k++){
  Slot84 a=slots84[k];n[kind84[k]]++;
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",k,a.id,a.w,a.t,a.cap,hint84[k],kind84[k]);
 }
 done(f);
 f=openfile(DIR84 "defaults.csv","wb");fputs("id,default_point,pass_hint_total\n",f);
 for(int i=0;i<COUNT83;i++)fprintf(f,"%d,%d,%d\n",i,def84[i],null84[i]);
 done(f);
 printf("empty=%d old=%d def=%d search=%d suggested=%d white5=%d previous_hints=%d\n",n[0],n[1],n[2],n[3],n[4],n[5],n[6]);
}
