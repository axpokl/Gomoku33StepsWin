#define main original_search
#include "search.c"
#undef main
#define BUCKETS 192
typedef struct {Board b; U total,kind;} Record;
static FILE *buckets[BUCKETS];
static int head91[HSIZE],next91[COUNT],uses[COUNT];
static U internal[3][130000][N],admitted[COUNT];
static int edges91,identified;
static long long written;
static void path91(char *s,int i){sprintf(s,"map/v92/old_tmp_%03d.bin",i);}
static Board *removed;
static int *removeHead,*removeNext,removeN;
static void load_removed(void){
 removed=calloc(332383,sizeof(Board));removeHead=calloc(HSIZE,4);removeNext=calloc(332383,4);CHECK(removed&&removeHead&&removeNext);
 FILE *f=openfile("map/v91/pending_unique.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3&&removeN<332383);
  Board *b=removed+removeN;for(int c=0;c<2;c++){const char *p=v[c+1];while(*p){int m=token76(&p);put(b,c,m);}}
  int h=hash84(*b);removeNext[removeN]=removeHead[h];removeHead[h]=++removeN;
 }done(f);CHECK(removeN==332383);
}
static void send91(Board b,int total,int kind){
 for(int j=removeHead[hash84(b)];j;j=removeNext[j-1])if(same(&b,removed+j-1))return;

 Record r={b,total,kind==4?4:1};
 CHECK(fwrite(&r,sizeof r,1,buckets[hash84(b)%BUCKETS])==1);written++;
}
static void edge91(int layer,int id,int white,int blackMove,int limit){
 Parent *p=&parents[layer][id];
 if(!p->valid)return;
 edges91++;
 if(internal[layer][id][white])return;
 Board z=p->board,b;
 put(&z,1,white);put(&z,0,blackMove);
 canonical84(z,&b);
 for(int j=head91[hash84(b)];j;j=next91[j-1]){
  Target *t=targets+j-1;
  if(!same(&t->board,&b))continue;
  CHECK(t->cap<=limit);
  uses[j-1]++;identified++;
  return;
 }
 send91(b,limit,1);
}
static void index91(void){
 for(int i=0;i<COUNT;i++){
  int h=hash84(targets[i].board);
  next91[i]=head91[h];head91[h]=i+1;
 }
 char link[512],*cols[24];
 FILE *links=openfile(IN "links.csv","r");CHECK(fgets(link,sizeof link,links));
 while(fgets(link,sizeof link,links)){
  CHECK(fields76(link,cols)==8);
  internal[atoi(cols[0])][atoi(cols[1])][point(cols[2])]=1;
 }
 done(links);


 for(int part=0;part<=13;part++){
  char name[180],line[65536],*v[24];
  int layer=part>1?2:part;
  if(part<2)sprintf(name,IN "wl_v88_reselected_v90_%s.csv",part?"first":"base");
  else sprintf(name,IN "wl_v88_reselected_v90_second_%02d.csv",part-1);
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
     edge91(layer,id,w,m,d);
    }
   }
  }done(f);printf("part %d edges %d matched %d\n",part,edges91,identified);
 }

 CHECK(edges91==30683266&&identified==335047);
 for(int i=0;i<COUNT;i++)CHECK(uses[i]==targets[i].refs);
}

static void readThird(void){
 char line[65536],name[180],*v[24];
 for(int part=0;part<=16;part++){
  int start=part?20+(part-1)*20000:0;
  sprintf(name,OUT "wl_v90_reselected_wb3_%06d.csv",start);
  FILE *f=openfile(name,"r");CHECK(fgets(line,sizeof line,f));
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==14);int id=atoi(v[0]);CHECK(id>=0&&id<COUNT&&!admitted[id]++);
   Target *t=targets+id;Board views[8];for(int j=0;j<8;j++)views[j]=turn(&t->board,j);
   int def=point(v[11]),cnt=0,mx=0;U checked[N]={0};
   for(int ex=0;ex<2;ex++){
    const char *s=v[12+ex];
    while(*s&&*s!='\r'&&*s!='\n'){
     int w=token76(&s),m=def;CHECK(*s++==':');
     if(ex){m=token76(&s);CHECK(*s++==':'&&m!=def);}
     int d=0;while(isdigit(*s))d=10*d+*s++-'0';CHECK(*s++==':');
     int kind=*s++-'0';if(*s==' ')s++;
     CHECK(w!=m&&m<N&&free_at(&t->board,w)&&free_at(&t->board,m)&&!checked[w]++);
     CHECK(d<=t->cap&&d>=t->ply+2&&d%2&&kind>=1&&kind<=4);
     Board best;
     for(int j=0;j<8;j++){
      Board z=views[j];int a=rot[j][w],b=rot[j][m];
      z.a[1][a/64]|=(Q)1<<(a%64);z.a[0][b/64]|=(Q)1<<(b%64);
      if(!j||memcmp(&z,&best,sizeof z)<0)best=z;
     }
     send91(best,d,kind==4?4:2);cnt++;if(d>mx)mx=d;
    }
   }
   CHECK(cnt==N-t->ply&&mx==atoi(v[8]));
  }done(f);printf("third part=%d paths=%lld\n",part,written);
 }
 for(int id=0;id<COUNT;id++)if(!admitted[id])send91(targets[id].board,rootVerified[id]?answers[id].total:targets[id].cap,rootVerified[id]?1:4);
}
typedef struct {long long all,strict,newCount,newStrict,old,shared;} Count91;
static Count91 stats[BUCKETS];
static volatile LONG nextBucket=-1;
static unsigned __stdcall reduce91(void *arg){
 for(;;){
  int i=InterlockedIncrement(&nextBucket);if(i>=BUCKETS)break;
  char path[160];path91(path,i);FILE *f=openfile(path,"rb");CHECK(!fseek(f,0,SEEK_END));
  int n=ftell(f)/sizeof(Record);rewind(f);Record *r=malloc(n*sizeof *r);CHECK(r&&fread(r,sizeof *r,n,f)==n);done(f);
  int size=1;while(size<2*n)size*=2;int *slot=calloc(size,sizeof(int));CHECK(slot);
  Count91 *s=stats+i;
  for(int j=0;j<n;j++){
   Q h=0;for(int c=0;c<2;c++)for(int a=0;a<4;a++)h=(h^r[j].b.a[c][a])*1099511628211ULL;
   int k=(h^(h>>32))&(size-1);
   while(slot[k]&&!same(&r[j].b,&r[slot[k]-1].b))k=(k+1)&(size-1);
   if(!slot[k])slot[k]=j+1;
   else{
    Record *p=r+slot[k]-1;
    if(r[j].total<p->total){p->total=r[j].total;p->kind=(p->kind&24)|r[j].kind;}
    else if(r[j].total==p->total)p->kind|=r[j].kind;
    if(r[j].kind!=1)p->kind|=8;
   }
   r[slot[k]-1].kind|=r[j].kind==1?16:8;
  }
  char pending[128];sprintf(pending,OUT "tmp_pending_%03d.csv",i);
  FILE *out=openfile(pending,"wb");
  for(int k=0;k<size;k++)if(slot[k]){
   Record *p=r+slot[k]-1;s->all++;s->strict+=!!(p->kind&3);
   if(!(p->kind&3)){
    fprintf(out,"%d,",p->total);
    for(int c=0;c<2;c++){
     for(int m=0;m<N;m++)if(has(&p->b,c,m))fputs(coord[m],out);
     fputc(c?10:44,out);
    }
   }
   s->old+=!!(p->kind&16);if(p->kind&8){s->newCount++;s->newStrict+=!!(p->kind&2);s->shared+=!!(p->kind&16);}
  }
  done(out);free(slot);free(r);CHECK(DeleteFileA(path));
 }return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();load_targets();load_root_results();load_removed();
 for(int i=0;i<BUCKETS;i++){char path[160];path91(path,i);buckets[i]=openfile(path,"wb");setvbuf(buckets[i],NULL,_IOFBF,131072);}
 index91();readThird();
 for(int i=0;i<BUCKETS;i++)done(buckets[i]);
 printf("retained strict paths=%lld\n",written);return 0;
}

