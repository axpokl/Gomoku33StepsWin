#define ALL5
#include "finish.c"
typedef struct {Board b;int i;U w,d,k,fresh;} Path5;
typedef struct {int rep,proof;U cap,local,ncap,nlocal;} Group5;
static FILE *bk[B5];
static volatile LONG bucket5=-1;
static int summary5[B5][8];
static U missingEdge[K5][N],isLate[NG];
static int loose5[NG];
static unsigned bin5(Board b){
 Q h=17;for(int a=0;a<2;a++)for(int i=0;i<4;i++)h=(h^b.a[a][i])*1099511628211ULL;
 h^=h>>33;h*=0xff51afd7ed558ccdULL;h^=h>>33;h*=0xc4ceb9fe1a85ec53ULL;h^=h>>33;return (unsigned)h;
}
static void split5(void){
 char fn[128];for(int i=0;i<B5;i++){sprintf(fn,F5 "scratch_b%03d.bin",i);bk[i]=openfile(fn,"wb");setvbuf(bk[i],NULL,_IOFBF,65536);}
 long long rows=0;
 for(int i=0;i<NG;i++)if(live5[i]){
  Vertex *p=g+i;Board views[8];for(int t=0;t<8;t++)views[t]=turn(&p->b,t);
  for(int w=0;w<N;w++)if(p->d[w]&&!p->to[w]){
   Board best;for(int t=0;t<8;t++){
    Board b=views[t];int x=rot[t][p->m[w]],y=rot[t][w];b.a[0][x>>6]|=(Q)1<<(x&63);b.a[1][y>>6]|=(Q)1<<(y&63);
    if(!t||memcmp(&b,&best,sizeof b)<0)best=b;
   }
   Path5 r={best,i,w,p->d[w],p->kind[w],i>=G};CHECK(fwrite(&r,sizeof r,1,bk[bin5(best)&255])==1);rows++;
  }
 }
 for(int i=0;i<B5;i++)done(bk[i]);printf("bucket rows=%lld\n",rows);
}
static unsigned __stdcall distinct5(void *arg){
 for(;;){
  int bid=InterlockedIncrement(&bucket5);if(bid>=B5)break;
  char fn[128],part[128];sprintf(fn,F5 "scratch_b%03d.bin",bid);FILE *f=openfile(fn,"rb");
  CHECK(!fseek(f,0,SEEK_END));long n=ftell(f)/sizeof(Path5);rewind(f);
  Path5 *p=malloc(n*sizeof *p);CHECK(p&&fread(p,sizeof *p,n,f)==n&&fgetc(f)==EOF);done(f);
  int size=1;while(size<n*2)size*=2;
  Group5 *z=calloc(size,sizeof *z);int *ref=calloc(n,4);CHECK(z&&ref);
  for(int i=0;i<n;i++){
   Path5 *r=p+i;unsigned hash=bin5(r->b);CHECK((hash&255)==bid);int h=(hash>>8)&(size-1);
   while(z[h].rep&&!same(&p[z[h].rep-1].b,&r->b))h=(h+1)&(size-1);
   Group5 *q=z+h;ref[i]=h;
   if(!q->rep)*q=(Group5){i+1,0,99,99,99,99};
   if(r->d<q->cap)q->cap=r->d;
   if(r->k!=4&&r->d<q->local){q->local=r->d;q->proof=i+1;}
   if(r->fresh){
    if(r->d<q->ncap)q->ncap=r->d;
    if(r->k!=4&&r->d<q->nlocal)q->nlocal=r->d;
   }
  }
  int *a=summary5[bid];sprintf(part,F5 "piece_%03d.csv",bid);f=openfile(part,"wb");
  for(int i=0;i<size;i++)if(z[i].rep){
   Group5 q=z[i];a[0]++;if(q.ncap<99){a[2]++;a[3]+=q.nlocal>q.ncap;}
   if(q.local>q.cap){a[1]++;a[4]+=q.ncap==99;fprintf(f,"%d,",q.cap);board96(f,p[q.rep-1].b);fputc(10,f);}
  }done(f);
  sprintf(part,F5 "piece_ref%03d.csv",bid);f=openfile(part,"wb");
  for(int i=0;i<n;i++)if(p[i].k==4){
   Path5 r=p[i];Group5 q=z[ref[i]];
   if(q.local>r.d){if(r.fresh)missingEdge[r.i-G][r.w]=1;InterlockedExchange((volatile LONG*)&loose5[r.i],1);a[5]++;}
   else{
    Path5 u=p[q.proof-1];CHECK(u.k!=4&&u.d<=r.d&&same(&r.b,&u.b));
    fprintf(f,"%d,%s,%d,%s,%d\n",r.i,coord[r.w],u.i,coord[u.w],u.d);a[6]++;
   }
   a[7]++;
  }
  done(f);free(p);free(z);free(ref);CHECK(DeleteFileA(fn));
 }
 return 0;
}
static void count5(void){
 split5();HANDLE th[8];for(int j=0;j<8;j++){
  th[j]=(HANDLE)_beginthreadex(NULL,0,distinct5,NULL,CREATE_SUSPENDED,NULL);CHECK(th[j]&&SetThreadAffinityMask(th[j],masks[j*2]));ResumeThread(th[j]);}
 CHECK(WaitForMultipleObjects(8,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 FILE *f=openfile(F5 "pending_unique.csv","wb"),*r=openfile(F5 "shared_proofs.csv","wb");
 fputs("limit,black,white\n",f);fputs("parent,white,source,source_white,proof_bound\n",r);int a[8]={0};
 for(int i=0;i<B5;i++){
  for(int k=0;k<8;k++)a[k]+=summary5[i][k];
  for(int k=0;k<2;k++){
   char fn[128],line[512];sprintf(fn,k?F5 "piece_ref%03d.csv":F5 "piece_%03d.csv",i);FILE *p=openfile(fn,"rb");
   while(fgets(line,sizeof line,p))fputs(line,k?r:f);
   done(p);CHECK(DeleteFileA(fn));
  }
 }
 done(f);done(r);
 printf("total=%d pending=%d fifth leaves=%d pending=%d old only pending=%d AI edges pending=%d shared strict=%d all AI=%d\n",a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
 f=openfile(F5 "unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[0],a[0]-a[1],a[1]);done(f);
 f=openfile(F5 "new_unique.csv","wb");fprintf(f,"all,strict,pending\n%d,%d,%d\n",a[2],a[2]-a[3],a[3]);done(f);
}
static void save5(void){
 FILE *f=NULL,*par=openfile(F5 "parents.csv","wb");char buffer[8192];fputs("id,ply,initial,upper,reachable,local_only,default_move,default_count,win,vcf,vct,inherited,rapfi,links,pending_direct\n",par);
 int clean=0,n=0,ok=0,all=0,active=0,num[9]={0},def=0,pend5=0,hard5=0;
 for(int ply=33;ply>=1;ply-=2)for(int i=0;i<NG;i++)if(live5[i]&&g[i].ply==ply){
  Vertex *p=g+i;needs5[i]=!!loose5[i];
  for(int w=0;w<N;w++)if(p->to[w])needs5[i]|=needs5[p->to[w]];
  n++;clean+=!needs5[i];
 }
 for(int id=0;id<K5;id++){
  if(!(id%10000)){
   if(f)done(f);char name[128];sprintf(name,F5 "wl_v102_wb5_%05d.csv",id);f=openfile(name,"wb");
   fputs("id,ply,limit,total,black,white,default,normal,exceptions\n",f);
  }
  int i=id+G;Vertex *p=g+i;
  if(!live5[i]){fprintf(par,"%d,%d,%d,,0,,,,,,,,,,\n",id,p->ply,oldmx[i]);printf("unreachable=%d\n",id);continue;}
  int freq[N]={0},kinds[9]={0},pending=0,dm=NONE,best=0;
  for(int w=0;w<N;w++)if(p->d[w]){
   int m=p->m[w],kind=p->to[w]?8:p->kind[w];CHECK(kind==8||kind==6||(kind>=1&&kind<=4));freq[m]++;num[kind]++;kinds[kind]++;all++;
   pending+=missingEdge[id][w];
  }
  for(int m=0;m<N;m++)if(freq[m]>best){best=freq[m];dm=m;}CHECK(best&&dm<N&&free_at(&p->b,dm));def+=best;
  active++;ok+=!needs5[i];pend5+=pending;hard5+=pending>=100;
  fprintf(par,"%d,%d,%d,%d,1,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d\n",id,p->ply,oldmx[i],p->mx,!needs5[i],coord[dm],best,kinds[1],kinds[2],kinds[3],kinds[6],kinds[4],kinds[8],pending);
  fprintf(f,"%d,%d,%d,%d,",id,p->ply,oldmx[i],p->mx);board96(f,p->b);fprintf(f,",%s",coord[dm]);
  char *s=buffer;
  for(int ex=0;ex<2;ex++){
   *s++=',';int wrote=0;
   for(int w=0;w<N;w++)if(p->d[w]&&((p->m[w]!=dm)==ex)){
    if(wrote++)*s++=' ';for(int v=0;v<=ex;v++){char *c=coord[v?p->m[w]:w];while(*c)*s++=*c++;*s++=':';}
    int d=p->d[w];if(d>=10)*s++='0'+d/10;*s++='0'+d%10;*s++=':';*s++='0'+(p->to[w]?8:p->kind[w]);
   }
  }*s++=10;CHECK(s-buffer<sizeof buffer&&fwrite(buffer,1,s-buffer,f)==s-buffer);
 }done(par);done(f);
 printf("all parents=%d local=%d fifth=%d local=%d paths=%d default=%d hard=%d pending_direct=%d\n",n,clean,active,ok,all,def,hard5,pend5);
 printf("win=%d vcf=%d vct=%d inherited=%d rapfi=%d links=%d\n",num[1],num[2],num[3],num[6],num[4],num[8]);
 f=openfile(F5 "summary.csv","wb");fputs("parents,strict_parents,fifth,strict_fifth,paths,default,win,vcf,vct,inherited,rapfi,links,pending_direct,H8\n",f);
 fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",n,clean,active,ok,all,def,num[1],num[2],num[3],num[6],num[4],num[8],pend5,g[0].mx);done(f);
}
int main(void){input5();merge5();grow5();check5();count5();save5();return 0;}

