#include <windows.h>
#include <process.h>
/* G33 v62. All coordinates in edges belong to the parent board. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"check failed, line %d: %s\n",__LINE__,#x);exit(2);}}while(0)
#define N 225
#define NONE 255
#define RAW "rapfi_with_depth"
#define BASE "01_prune/h8_33"
#define PACK "02_pack/h8_33_pack"
typedef unsigned char U;
typedef uint64_t Q;
typedef struct {Q a[2][4];} Board;
static U rot[8][N],inv[8],compose[8][8];
static char coord[N+1][5];
static int has(const Board *b,int k,int m){return (int)(b->a[k][m>>6]>>(m&63))&1;}
static int free_at(const Board *b,int m){return !has(b,0,m)&&!has(b,1,m);}
static void put(Board *b,int k,int m){CHECK(m>=0&&m<N&&free_at(b,m)); b->a[k][m>>6]|=(Q)1<<(m&63);}
static Board turn(const Board *b,int t){
 Board c={0};
 for(int k=0;k<2;k++)for(int i=0;i<4;i++){
  Q a=b->a[k][i];while(a){int j=i*64+__builtin_ctzll(a);CHECK(j<N);put(&c,k,rot[t][j]);a&=a-1;}
 }return c;
}
static int same(const Board *a,const Board *b){return !memcmp(a,b,sizeof *a);}
static int five(const Board *b,int k,int m){
 int dx[]={1,0,1,1},dy[]={0,1,1,-1};
 for(int d=0;d<4;d++){int count=1;
  for(int s=-1;s<=1;s+=2)for(int i=1;i<5;i++){
   int x=m%15+dx[d]*i*s,y=m/15+dy[d]*i*s;
   if(x<0||x>=15||y<0||y>=15||!has(b,k,x+15*y))break;
   count++;
  }if(count>=5)return 1;
 }return 0;
}
static FILE *openfile(const char *name,const char *mode){FILE *f=fopen(name,mode);if(!f)perror(name);CHECK(f);return f;}
static void done(FILE *f){CHECK(!ferror(f));CHECK(!fclose(f));}
static Q seed[2][N];
static void init(void){
 Q u=17;
 for(int i=0;i<N;i++){
  sprintf(coord[i],"%c%d",'a'+i%15,1+i/15);
  for(int k=0;k<2;k++){u^=u<<13;u^=u>>7;u^=u<<17;seed[k][i]=u;}
  for(int t=0;t<8;t++){
   int x=t&1?i/15:i%15,y=t&1?i%15:i/15;
   rot[t][i]=(t&2?14-x:x)+15*(t&4?14-y:y);
  }
 }
 for(int t=0;t<8;t++)for(int r=0;r<8;r++)for(int s=0;s<8;s++)
  if(rot[s][17]==rot[t][rot[r][17]]){compose[t][r]=s;if(!s)inv[t]=r;}
}
typedef struct{Q h[8];} Hash;
static Hash add(Hash a,int k,int i){for(int t=0;t<8;t++)a.h[t]^=seed[k][rot[t][i]];return a;}
static int smallest(Hash a){int s=0;for(int t=1;t<8;t++)if(a.h[t]<a.h[s])s=t;return s;}
/* Hashes select buckets only. Equality always checks both complete bitboards. */
#define BUCKETS (1<<20)
static int heads[BUCKETS];
/* One state per position after a black move. Pair edges store BOTH moves.
   All free points outside these edges are explicit solver tasks via the mask. */
typedef struct{int child;U w,b,t,estimate;} Edge;
typedef struct{Board board;int first,n,row;U ply,total,win,def; Board tags;} State;
/* tags.a[0] marks L leaves, tags.a[1] marks recorded defenses outside the 33-ply filter. */
static int wleaf_node(const State *s){
 if(s->n||s->win)return 0;
 for(int i=0;i<4;i++)if(s->tags.a[0][i])return 0;
 return 1;
}
typedef struct{State *s;Edge *e;int ns,ne,cs,ce;} Graph;
static Graph base,pack;
static int append(Graph *g,State s,Edge *e){
 if(g->ns>=g->cs){g->cs+=8192;g->s=realloc(g->s,sizeof(State)*g->cs);CHECK(g->s);}
 if(g->ne+s.n>=g->ce){g->ce+=8192;g->e=realloc(g->e,sizeof(Edge)*g->ce);CHECK(g->e);}
 s.first=g->ne;memcpy(g->e+g->ne,e,sizeof(Edge)*s.n);g->ne+=s.n;g->s[g->ns]=s;return g->ns++;
}
static int reply(State *s,Edge x){return x.b==NONE?s->def:x.b;}
static Edge *at(Graph *g,State *s,int w){
 for(int k=0;k<s->n;k++){Edge *e=g->e+s->first+k;if(e->w==w)return e;}return NULL;
}
/* A packed rule stores a single reply followed by its list of
   (white, continuation, transform, hint) tuples. No unrestricted wildcard. */
static int rule_count;
static void group_write(FILE *f,Graph *g){
 FILE *rules=openfile(PACK "_rules.csv","wb");
 fprintf(rules,"parent,kind,black,covered_count,white_moves\n");
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;int counts[N]={0};
  for(int j=0;j<s->n;j++)counts[reply(s,g->e[s->first+j])]++;
  for(int m=0;m<N;m++)if(counts[m]){
   rule_count++;
   fprintf(rules,"%d,%s,%s,%d,",i,m==s->def?"default":"exception",coord[m],counts[m]);
   fputc(m==s->def?NONE:m,f);fputc(counts[m],f);
   for(int j=0;j<s->n;j++){
    Edge x=g->e[s->first+j];if(reply(s,x)!=m)continue;
    fputs(coord[x.w],rules);fputc(x.w,f);fputc(x.t,f);fputc(x.estimate,f);
    CHECK(x.child<16777216);
    for(int k=0;k<3;k++)fputc((x.child>>(8*k))&255,f);
   }fputc('\n',rules);
  }
 }done(rules);
}
static int byte_in(FILE *f){int c=fgetc(f);CHECK(c!=EOF);return c;}
static void group_read(FILE *f,Graph *g){
 int off=0;
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;CHECK(s->first==off&&s->n>=0&&s->n<N&&s->n<=g->ne-off);
  int end=off+s->n;
  while(off<end){
   int b=byte_in(f),n=byte_in(f);CHECK(n&&n<=end-off);
   for(int j=0;j<n;j++){
    Edge *x=g->e+off++;x->w=byte_in(f);x->b=b;x->t=byte_in(f);x->estimate=byte_in(f);
    x->child=0;for(int k=0;k<3;k++)x->child|=byte_in(f)<<(8*k);
   }
  }
 }CHECK(off==g->ne);
}
static void write_graph(Graph *g,const char *name,int root){
 char path[160];sprintf(path,"%s.tree",name);FILE *f=openfile(path,"wb");
 int header[]={g->ns,g->ne,root};CHECK(fwrite(g==&pack?"G33V62PK":"G33V62BK",1,8,f)==8);
 CHECK(fwrite(header,4,3,f)==3);
 CHECK(fwrite(g->s,sizeof(State),g->ns,f)==(size_t)g->ns);
 if(g==&pack)group_write(f,g);else CHECK(fwrite(g->e,sizeof(Edge),g->ne,f)==(size_t)g->ne);
 done(f);
}
static int read_graph(Graph *g,const char *name){
 char path[160],sig[8];sprintf(path,"%s.tree",name);FILE *f=openfile(path,"rb");
 int h[3];CHECK(fread(sig,1,8,f)==8&&!memcmp(sig,g==&pack?"G33V62PK":"G33V62BK",8)&&fread(h,4,3,f)==3);
 CHECK(h[0]>0&&h[0]<2000000&&h[1]>=0&&h[1]<8000000&&h[2]>=0&&h[2]<h[0]);
 g->ns=h[0];g->ne=h[1];g->s=calloc(g->ns,sizeof(State));g->e=calloc(g->ne+1,sizeof(Edge));CHECK(g->s&&g->e);
 CHECK(fread(g->s,sizeof(State),g->ns,f)==(size_t)g->ns);
 if(g==&pack)group_read(f,g);else CHECK(fread(g->e,sizeof(Edge),g->ne,f)==(size_t)g->ne);
 CHECK(fgetc(f)==EOF);done(f);
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;CHECK(s->n>=0&&s->n<N&&s->first>=0&&s->first<=g->ne-s->n);
  CHECK(s->ply>=1&&s->ply<=33&&s->total>=s->ply&&s->total<=33);
  U seen[N]={0};
  for(int w=0;w<N;w++)if(!free_at(&s->tags,w))CHECK(free_at(&s->board,w)&&!s->win&&!at(g,s,w));
  for(int j=0;j<s->n;j++){
   Edge e=g->e[s->first+j];int b=reply(s,e);
   CHECK(e.w<N&&!seen[e.w]++&&b<N&&e.t<8&&e.child>=0&&e.child<g->ns);
   Board c=s->board;put(&c,1,e.w);CHECK(!five(&c,1,e.w));put(&c,0,b);
   State *r=g->s+e.child;Board d=turn(&c,e.t);
   CHECK(r->ply==s->ply+2&&same(&d,&r->board)&&five(&c,0,b)==r->win);
  }
 }return h[2];
}
static const char *co(int m){return m==NONE?"":coord[m];}
static void export_graph(Graph *g,const char *name,int root){
 char path[160];sprintf(path,"%s.csv",name);FILE *f=openfile(path,"wb");
 sprintf(path,"%s_edges.csv",name);FILE *a=openfile(path,"wb");
 sprintf(path,"%s_frontier.csv",name);FILE *l=openfile(path,"wb");
 fprintf(f,"id,root,ply,raw_index,total_hint,black,white,terminal,book_pairs,default_black,unresolved_inputs\n");
 fprintf(a,"parent,white,black,child,to_child,white_total_hint\n");
 fprintf(l,"parent,ply,remaining_after_white,white_moves_to_solve\n");
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;
  fprintf(f,"%d,%d,%d,%d,%d,",i,i==root,s->ply,s->row,s->total);
  for(int k=0;k<2;k++){for(int j=0;j<N;j++)if(has(&s->board,k,j))fputs(coord[j],f);fputc(',',f);}
  int left=s->win?0:N-s->ply-s->n;
  fprintf(f,"%d,%d,%s,%d\n",s->win,s->n,co(s->def),left);
  U known[N]={0};
  for(int j=0;j<s->n;j++){
   Edge x=g->e[s->first+j];known[x.w]=1;
   fprintf(a,"%d,%s,%s,%d,%d,%d\n",i,co(x.w),x.b==NONE?"*":co(x.b),x.child,x.t,x.estimate);
  }
  if(left){
   fprintf(l,"%d,%d,%d,",i,s->ply,32-s->ply);
   for(int j=0;j<N;j++)if(free_at(&s->board,j)&&!known[j])fputs(coord[j],l);
   fputc('\n',l);
  }
 }done(f);done(a);done(l);
}

