#define COUNT96
#include "apply.c"
#define BINS 256
typedef struct{Board b;U od,ok,nd,nk;} Leaf96;
static FILE *bins[BINS];
static int binsums96[BINS][6],changed[G];
static long long paths96;
static int old97(int i,int w){
 if(i>=EXTRA)return 0;
 if(modified97[i])for(int q=firstjob[i];q;q=jobnext[q-1])if(tasks[q-1].w==w)return 0;
 return 1;
}
static void split96(void){
 char name[128];
 for(int r=0;r<BINS;r++){sprintf(name,DIR "scratch_%03d.bin",r);bins[r]=openfile(name,"wb");setvbuf(bins[r],NULL,_IOFBF,65536);}
 for(int i=0;i<G;i++)if(g[i].active){
  if(i>=EXTRA&&!live[i])continue;
  if(!(i%100000))printf("node %d paths=%lld\n",i,paths96);
  Vertex *p=g+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->b,t);
  for(int h=jhead[i];h;h=jnext[h]){
   Join96 a=join96[h];int w=a.w;
   if(p->to[w]>0&&a.oldto<=0&&old97(i,w)){
    Board before=after(i,w,a.oldm),key;canonical84(before,&key);Leaf96 z={key,a.oldd,a.oldto<0?4:1,255,0};
    CHECK(fwrite(&z,sizeof z,1,bins[hash84(key)%BINS])==1);
   }
  }
  for(int w=0;w<N;w++)if(p->d[w]&&p->to[w]<=0){
   int m=p->m[w],old=old97(i,w);
   if(jhead[i])for(int h=jhead[i];h;h=jnext[h])if(join96[h].w==w){
    Join96 a=join96[h];old=0;
    if(a.oldto<=0&&old97(i,w)){
     Board before=after(i,w,a.oldm),key;canonical84(before,&key);Leaf96 z={key,a.oldd,a.oldto<0?4:1,255,0};
     CHECK(fwrite(&z,sizeof z,1,bins[hash84(key)%BINS])==1);
    }
   }
   Board best;for(int t=0;t<8;t++){
    int x=rot[t][m],y=rot[t][w];Board b=views[t];b.a[0][x/64]|=(Q)1<<(x%64);b.a[1][y/64]|=(Q)1<<(y%64);
    if(!t||memcmp(&b,&best,sizeof b)<0)best=b;
   }
   int d=p->d[w],k=p->to[w]<0?4:1;
   Leaf96 r={best,old?d:255,old?k:0,live[i]?d:255,live[i]?k:0};
   CHECK(fwrite(&r,sizeof r,1,bins[hash84(best)%BINS])==1);paths96++;
  }
 }
 for(int r=0;r<BINS;r++)done(bins[r]);
}
static volatile LONG bucket96=-1;
static unsigned __stdcall dedup96(void *arg){
 for(;;){
  int id=InterlockedIncrement(&bucket96);if(id>=BINS)break;
  char name[128],path[128];sprintf(name,DIR "scratch_%03d.bin",id);FILE *f=openfile(name,"rb");CHECK(!fseek(f,0,SEEK_END));int n=ftell(f)/sizeof(Leaf96);rewind(f);
  Leaf96 *p=malloc(n*sizeof *p);CHECK(p&&fread(p,sizeof *p,n,f)==n);done(f);
  int size=1;while(size<n*2)size*=2;int *slots=calloc(size,4);CHECK(slots);
  for(int i=0;i<n;i++){
   Leaf96 *r=p+i;Q h=17;for(int a=0;a<2;a++)for(int t=0;t<4;t++)h=(h^r->b.a[a][t])*1099511628211ULL;
   int k=(h^(h>>32))&(size-1);while(slots[k]&&!same(&r->b,&p[slots[k]-1].b))k=(k+1)&(size-1);
   if(!slots[k])slots[k]=i+1;
   else{
    Leaf96 *z=p+slots[k]-1;
    if(z->od>r->od){z->od=r->od;z->ok=r->ok;}else if(z->od==r->od)z->ok|=r->ok;
    if(z->nd>r->nd){z->nd=r->nd;z->nk=r->nk;}else if(z->nd==r->nd)z->nk|=r->nk;
   }
  }
  int *a=binsums96[id];sprintf(path,DIR "piece_%03d.csv",id);f=openfile(path,"wb");
  for(int k=0;k<size;k++)if(slots[k]){
   Leaf96 *r=p+slots[k]-1;a[0]+=!!r->ok;a[1]+=r->ok==4;a[2]+=!!r->nk;a[3]+=r->nk==4;
   if(r->ok&&audit_lookup(r->b,0))a[5]++;if(r->nk==4){if(r->ok!=4)a[4]++;fprintf(f,"%d,",r->nd);board96(f,r->b);fputc(10,f);}
  }
  done(f);free(p);free(slots);CHECK(DeleteFileA(name));
 }return 0;
}
int main(void){
 apply96();free(table);table=calloc(4194304,sizeof(Cell));CHECK(table);
 FILE *index=openfile("map/v100/pending_unique.csv","r");char buf96[512],*v[24];CHECK(fgets(buf96,sizeof buf96,index));
 while(fgets(buf96,sizeof buf96,index)){buf96[strcspn(buf96,"\r\n")]=0;CHECK(fields76(buf96,v)==3);audit_lookup(parse_board(v+1),1)->listed=1;}done(index);
 split96();
 HANDLE th[10];for(int i=0;i<10;i++){
  th[i]=(HANDLE)_beginthreadex(NULL,0,dedup96,NULL,CREATE_SUSPENDED,NULL);CHECK(th[i]&&SetThreadAffinityMask(th[i],masks[i]));ResumeThread(th[i]);
 }
 CHECK(WaitForMultipleObjects(10,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE *f=openfile(DIR "pending_unique.csv","wb");fputs("limit,black,white\n",f);int all[6]={0};
 for(int i=0;i<BINS;i++){
  for(int j=0;j<6;j++)all[j]+=binsums96[i][j];char path[128],line[512];sprintf(path,DIR "piece_%03d.csv",i);
  FILE *p=openfile(path,"rb");while(fgets(line,sizeof line,p))fputs(line,f);done(p);CHECK(DeleteFileA(path));
 }
 done(f);printf("prior pending located %d\n",all[5]);printf("old=%d pending=%d new=%d pending=%d fresh=%d\n",all[0],all[1],all[2],all[3],all[4]);
 f=openfile(DIR "unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",all[2],all[2]-all[3],all[3]);done(f);return 0;
}
