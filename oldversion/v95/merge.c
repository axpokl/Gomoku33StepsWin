#define main original_search
#include "../v92/search.c"
#define DST "map/v95/"
#undef main
#define BUCKETS 192
typedef struct {Board b; U total,kind;} Record;
static FILE *buckets[BUCKETS];
static int head91[HSIZE],next91[COUNT],uses[COUNT];
static U internal[3][130000][N],admitted[COUNT];
static int edges91,identified;
static long long written;
static void path91(char *s,int i){sprintf(s,DST "count_tmp_%03d.bin",i);}
static void send91(Board b,int total,int kind){
 Record r={b,total,kind};
 CHECK(fwrite(&r,sizeof r,1,buckets[hash84(b)%BUCKETS])==1);
 written++;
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
static U stopped[COUNT];
static void add93(void){
 FILE *f=openfile(DST "replace.csv","r");char line[1024],*v[24];CHECK(fgets(line,sizeof line,f));
 typedef struct {int parent,w,m,d;} Patch;
 typedef struct {int parent,w,m,d,refs,weight,cap,prev,def;Board before;} Job93;
 FILE *bin=openfile("map/v94/tasks.bin","rb");Job93 *jobs=calloc(COUNT,sizeof(Job93));CHECK(jobs&&fread(jobs,sizeof(Job93),COUNT,bin)==COUNT);done(bin);
 while(fgets(line,sizeof line,f)){
  CHECK(fields76(line,v)==14);int id=atoi(v[0]);CHECK(id>=0&&id<COUNT&&!stopped[id]++);
  Job93 *j=jobs+id;CHECK(j->parent==atoi(v[1])&&j->w==point(v[2])&&j->m==point(v[3])&&j->refs==1);
  Board b=j->before,k;put(&b,0,j->m);canonical84(b,&k);CHECK(same(&k,&targets[id].board));
  b=j->before;put(&b,0,point(v[4]));canonical84(b,&k);
  CHECK(atoi(v[6])<=atoi(v[12])&&atoi(v[12])<=33);send91(k,atoi(v[6]),2);
 }done(f);free(jobs);
}
typedef struct {int next,w,old,orig,m,d,k;} Mod;
static Mod edit[20000];static int heads95[COUNT],nedit,found95;
static void readThird(void){
 FILE *changes=openfile(DST "fourth.csv","r");char row[1024],*a[24];CHECK(fgets(row,sizeof row,changes));
 while(fgets(row,sizeof row,changes)){
  CHECK(fields76(row,a)==15);int id=atoi(a[1]);CHECK(!stopped[id]&&nedit<19999);
  edit[++nedit]=(Mod){heads95[id],point(a[2]),point(a[3]),atoi(a[5]),point(a[4]),atoi(a[6]),atoi(a[7])};
  heads95[id]=nedit;
 }done(changes);
 char line[65536],name[180],*v[24];
 for(int part=0;part<=17;part++){
  int start=part?20+(part-1)*20000:0;
  sprintf(name,OUT "wl_v91_wb4_%06d.csv",start);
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
     int orig=d;
     for(int e=heads95[id];e;e=edit[e].next)if(edit[e].w==w){
      Mod z=edit[e];CHECK(m==z.old&&d==z.orig&&kind==4);found95++;m=z.m;d=z.d;kind=z.k;
      CHECK(m<N&&m!=w&&free_at(&t->board,m)&&d%2&&d>=t->ply+2&&d<=33&&kind>=1&&kind<=3);break;
     }
     Board best;
     for(int j=0;j<8;j++){
      Board z=views[j];int a=rot[j][w],b=rot[j][m];
      z.a[1][a/64]|=(Q)1<<(a%64);z.a[0][b/64]|=(Q)1<<(b%64);
      if(!j||memcmp(&z,&best,sizeof z)<0)best=z;
     }
     if(!stopped[id])send91(best,d,kind==4?4:2);cnt++;if(orig>mx)mx=orig;
    }
   }
   CHECK(cnt==N-t->ply&&mx==atoi(v[8]));
  }done(f);printf("third part=%d paths=%lld\n",part,written);
 }
 for(int id=0;id<COUNT;id++)if(!admitted[id]){CHECK(rootVerified[id]&&!stopped[id]);send91(targets[id].board,rootVerified[id]?answers[id].total:targets[id].cap,rootVerified[id]?1:4);}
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
  char pending[128];sprintf(pending,DST "tmp_pending_%03d.csv",i);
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
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();load_targets();load_root_results();
 for(int i=0;i<BUCKETS;i++){
  char path[160];path91(path,i);buckets[i]=openfile(path,"wb");setvbuf(buckets[i],NULL,_IOFBF,131072);
 }
 add93();readThird();CHECK(found95==nedit);
 for(int i=0;i<BUCKETS;i++){
  char path[160];sprintf(path,OUT "old_tmp_%03d.bin",i);FILE *f=openfile(path,"rb");Record buf[1024];size_t n;
  while((n=fread(buf,sizeof(Record),1024,f))>0)CHECK(fwrite(buf,sizeof(Record),n,buckets[i])==n);
  CHECK(!ferror(f));done(f);CHECK(DeleteFileA(path));done(buckets[i]);
 }

 start_cpu();HANDLE th[20];int n=smaller(cpuN,20);
 for(int i=0;i<n;i++){
  th[i]=(HANDLE)_beginthreadex(NULL,0,reduce91,NULL,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],masks[i]));ResumeThread(th[i]);
 }
 CHECK(WaitForMultipleObjects(n,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE *pending=openfile(DST "pending_unique.csv","wb");fputs("limit,black,white\n",pending);
 Count91 a={0};
 for(int i=0;i<BUCKETS;i++){
  char tmp[128],line[512];sprintf(tmp,DST "tmp_pending_%03d.csv",i);
  FILE *part=openfile(tmp,"rb");while(fgets(line,sizeof line,part))fputs(line,pending);
  done(part);CHECK(DeleteFileA(tmp));
  Count91 s=stats[i];a.all+=s.all;a.strict+=s.strict;a.newCount+=s.newCount;a.newStrict+=s.newStrict;a.old+=s.old;a.shared+=s.shared;
 }
 done(pending);
 FILE *f=openfile(DST "unique.csv","wb");
 fprintf(f,"all,strict,pending,new_unique,new_strict,old,shared\n%lld,%lld,%lld,%lld,%lld,%lld,%lld\n",a.all,a.strict,a.all-a.strict,a.newCount,a.newStrict,a.old,a.shared);done(f);
 return 0;
}





