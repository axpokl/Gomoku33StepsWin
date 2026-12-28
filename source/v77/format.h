/* Little endian fields; a packet describes a strategy from White to move. */
#define PREFIX "map/wl_v74_h8_33_mono_fast_few_sym_same_v75"
#define V77 "map/h8_v77"
#ifndef MAXID
#define MAXID 40000
#endif
#define MAGIC 0x37374847
enum { GAP, CHILD, DONE5, CERT, LOST };
typedef struct { U w,b,limit,type,tr; int ref; } Answer;
typedef struct { U *p; int n,alloc,at,mode,d; } Bytes;
typedef struct {
 Board board; int depth,limit,def,used,nt; Answer *edge; Bytes *pkt;
} State77;
static State77 *state[MAXID];
static int pt77(const char *s){for(int j=0;j<N;j++)if(!strcmp(coord[j],s))return j;return NONE;}
static void add77(Bytes *p,int x){
 if(p->n==p->alloc){p->alloc=p->alloc?2*p->alloc:64;CHECK(p->alloc<1<<26);p->p=realloc(p->p,p->alloc);CHECK(p->p);}
 CHECK(x>=0&&x<256);p->p[p->n++]=(U)x;
}
static void put32(FILE *f,int x){
 CHECK(x>=0);
 for(int i=0;i<4;i++)CHECK(fputc((x>>(8*i))&255,f)!=EOF);
}
static void save77(const char *dest){
 FILE *f=openfile(dest,"wb");int count=0;
 for(int i=0;i<MAXID;i++)count+=!!state[i];
 put32(f,MAGIC);put32(f,count);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *v=state[i];put32(f,i);
  fputc(v->depth,f);fputc(v->limit,f);fputc(v->def,f);fputc(v->used,f);fputc(v->nt,f);
  for(int j=0;j<v->nt;j++){
   Bytes *p=v->pkt+j;fputc(p->mode,f);fputc(p->d,f);put32(f,p->n);
   CHECK(fwrite(p->p,1,p->n,f)==(size_t)p->n);
  }
  for(int j=0;j<v->used;j++){
   Answer a=v->edge[j];fputc(a.w,f);fputc(a.b,f);fputc(a.limit,f);fputc(a.type,f);fputc(a.tr,f);put32(f,a.ref);
  }
 }
 done(f);
}
