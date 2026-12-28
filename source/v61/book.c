#include <windows.h>
#include <process.h>
/* G33 v61. All coordinates in edges belong to the parent board. */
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
#define BASE RAW "_h8_33"
#define PACK BASE "_pack"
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
typedef struct{Board b;Q key;int next,row,total;} Hint;
static Hint *db;static int dn,dmax;
static int bucket(Q x){return (int)x&(BUCKETS-1);}
static int lookup(const Board *b,Hash a,int row,int total){
 int t=smallest(a);Q h=a.h[t];int j=bucket(h);
 for(int i=heads[j];i;i=db[i].next)if(db[i].key==h){
  Board c=turn(b,t);
  if(same(&c,&db[i].b)){
   if(row>=0&&total<db[i].total){db[i].total=total;db[i].row=row;}
   return i;
  }
 }
 if(row<0)return 0;
 if(++dn>=dmax){dmax+=32768;db=realloc(db,sizeof *db*dmax);CHECK(db);}
 db[dn]=(Hint){turn(b,t),h,heads[j],row,total};heads[j]=dn;return dn;
}
static int rows,usable;
static void load_db(void){
 static char line[1<<20];FILE *f=openfile(RAW ".csv","rb");
 CHECK(fgets(line,sizeof line,f)&&!strncmp(line,"index,key,label,value,",22));
 while(fgets(line,sizeof line,f)){
  /* Free text can contain embedded NULs/newlines. Validate sequential record indices. */
  char *p;long idx=strtol(line,&p,10);
  if(p==line||*p!=','||strncmp(p+1,"f-15-15-",8))continue;
  CHECK(idx==rows);int row=rows++;
  if(strncmp(++p,"f-15-15-",8))continue;
  p+=8;char *end=strchr(p,',');CHECK(end&&end>p);
  char *v=strchr(end+1,',');CHECK(v);int value=atoi(v+1);
  if(!((end[-1]=='w'&&value<=-29968)||(end[-1]=='b'&&value>=29968)))continue;
  Board b={0};Hash h={0};int count[2]={0};
  for(int k=0;k<2;k++){
   while(p<end&&*p!='-'){
    int x=*p++-'a',y=0;while(isdigit((unsigned char)*p))y=y*10+*p++-'0';
    CHECK(x>=0&&x<15&&y>=1&&y<=15);
    int m=x+15*(y-1);put(&b,k,m);h=add(h,k,m);count[k]++;
   }CHECK(*p=='-');p++;
  }
  int ply=count[0]+count[1],total=ply+30000-abs(value);
  if(count[0]-count[1]!=(end[-1]=='w')||!has(&b,0,112)||total>33||total<ply)continue;
  usable++;lookup(&b,h,row,total);
 }done(f);CHECK(rows==3265798);printf("rows=%d eligible=%d unique_hints=%d\n",rows,usable,dn);
}
/* One state per position after a black move. Pair edges store BOTH moves.
   All free points outside these edges are explicit solver tasks via the mask. */
typedef struct{int child;U w,b,t,estimate;} Edge;
typedef struct{Board board;int first,n,row;U ply,total,win,def;} State;
typedef struct{State *s;Edge *e;int ns,ne,cs,ce;} Graph;
static Graph base,pack;
static int append(Graph *g,State s,Edge *e){
 if(g->ns>=g->cs){g->cs+=8192;g->s=realloc(g->s,sizeof(State)*g->cs);CHECK(g->s);}
 if(g->ne+s.n>=g->ce){g->ce+=8192;g->e=realloc(g->e,sizeof(Edge)*g->ce);CHECK(g->e);}
 s.first=g->ne;memcpy(g->e+g->ne,e,sizeof(Edge)*s.n);g->ne+=s.n;g->s[g->ns]=s;return g->ns++;
}
static int build(Board b,Hash h,int hint,int ply,int last){
 Edge e[N];int n=0,win=five(&b,0,last);
 State s={b,0,0,db[hint].row,ply,db[hint].total,win,NONE};
 int id=append(&base,s,e),orient=smallest(h);
 if(!win&&ply<33)for(int w=0;w<N;w++)if(free_at(&b,w)){
  Board c=b;put(&c,1,w);Hash a=add(h,1,w);int l=lookup(&c,a,-1,0);
  if(!l||five(&c,1,w))continue;
  int best=0,m=-1;
  for(int j=0;j<N;j++)if(free_at(&c,j)){
   Board d=c;put(&d,0,j);int f=lookup(&d,add(a,0,j),-1,0);
   if(f&&(!best||db[f].total<db[best].total||
    (db[f].total==db[best].total&&rot[orient][j]<rot[orient][m]))){best=f;m=j;}
  }
  if(best){put(&c,0,m);int child=build(c,add(a,0,m),best,ply+2,m);
   e[n++]=(Edge){child,w,m,0,db[l].total};}
 }
 base.s[id].n=n;base.s[id].first=base.ne;
 if(base.ne+n>=base.ce){base.ce+=8192;base.e=realloc(base.e,sizeof(Edge)*base.ce);CHECK(base.e);}
 memcpy(base.e+base.ne,e,n*sizeof(Edge));base.ne+=n;return id;
}

static int *rep,*next_rep;static U *orientation;
static int reply(State *s,Edge x){return x.b==NONE?s->def:x.b;}
static Edge *at(Graph *g,State *s,int w){
 for(int k=0;k<s->n;k++){Edge *e=g->e+s->first+k;if(e->w==w)return e;}return NULL;
}
static int equivalent(State *s,State *r,int t){
 if(s->n!=r->n||s->total!=r->total||s->win!=r->win)return 0;
 Board d=turn(&s->board,t);if(!same(&d,&r->board))return 0;
 for(int j=0;j<s->n;j++){
  Edge x=base.e[s->first+j],*y=at(&pack,r,rot[t][x.w]);
  if(!y||reply(r,*y)!=rot[t][x.b]||x.estimate!=y->estimate||rep[x.child]!=y->child)return 0;
  if(pack.s[y->child].n&&compose[y->t][t]!=orientation[x.child])return 0;
 }return 1;
}
static int groups,defaults;
static void compress(void){
 memset(heads,0,sizeof heads);
 rep=calloc(base.ns,sizeof(int));orientation=calloc(base.ns,1);next_rep=calloc(base.ns,sizeof(int));CHECK(rep&&orientation&&next_rep);
 for(int i=base.ns-1;i>=0;i--){
  State s=base.s[i];Hash h={0};
  for(int k=0;k<2;k++)for(int j=0;j<N;j++)if(has(&s.board,k,j))h=add(h,k,j);
  int a=bucket(h.h[smallest(h)]);
  for(int p=heads[a];p;p=next_rep[p-1])for(int t=0;t<8;t++)
   if(equivalent(&s,pack.s+p-1,t)){rep[i]=p-1;orientation[i]=t;goto found;}
  Edge e[N];int counts[N]={0},best=1;
  for(int j=0;j<s.n;j++){
   Edge x=base.e[s.first+j];e[j]=(Edge){rep[x.child],x.w,x.b,orientation[x.child],x.estimate};
   if(++counts[x.b]>best){best=counts[x.b];s.def=x.b;}
  }
  if(s.def!=NONE){
   groups++;defaults+=best;
   for(int j=0;j<s.n;j++)if(e[j].b==s.def)e[j].b=NONE;
  }
  rep[i]=append(&pack,s,e);next_rep[rep[i]]=heads[a];heads[a]=rep[i]+1;
  found:;
 }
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
 int header[]={g->ns,g->ne,root};CHECK(fwrite(g==&pack?"G33V61PK":"G33V61BK",1,8,f)==8);
 CHECK(fwrite(header,4,3,f)==3);
 CHECK(fwrite(g->s,sizeof(State),g->ns,f)==(size_t)g->ns);
 if(g==&pack)group_write(f,g);else CHECK(fwrite(g->e,sizeof(Edge),g->ne,f)==(size_t)g->ne);
 done(f);
}
static int read_graph(Graph *g,const char *name){
 char path[160],sig[8];sprintf(path,"%s.tree",name);FILE *f=openfile(path,"rb");
 int h[3];CHECK(fread(sig,1,8,f)==8&&!memcmp(sig,g==&pack?"G33V61PK":"G33V61BK",8)&&fread(h,4,3,f)==3);
 CHECK(h[0]>0&&h[0]<2000000&&h[1]>=0&&h[1]<8000000&&h[2]>=0&&h[2]<h[0]);
 g->ns=h[0];g->ne=h[1];g->s=calloc(g->ns,sizeof(State));g->e=calloc(g->ne+1,sizeof(Edge));CHECK(g->s&&g->e);
 CHECK(fread(g->s,sizeof(State),g->ns,f)==(size_t)g->ns);
 if(g==&pack)group_read(f,g);else CHECK(fread(g->e,sizeof(Edge),g->ne,f)==(size_t)g->ne);
 CHECK(fgetc(f)==EOF);done(f);
 for(int i=0;i<g->ns;i++){
  State *s=g->s+i;CHECK(s->n>=0&&s->n<N&&s->first>=0&&s->first<=g->ne-s->n);
  CHECK(s->ply>=1&&s->ply<=33&&s->total>=s->ply&&s->total<=33);
  U seen[N]={0};
  for(int j=0;j<s->n;j++){
   Edge e=g->e[s->first+j];int b=reply(s,e);
   CHECK(e.w<N&&!seen[e.w]++&&b<N&&e.t<8&&e.child>=0&&e.child<g->ns);
   Board c=s->board;put(&c,1,e.w);CHECK(!five(&c,1,e.w));put(&c,0,b);
   State *r=g->s+e.child;Board d=turn(&c,e.t);
   CHECK(r->ply==s->ply+2&&same(&d,&r->board)&&five(&c,0,b)==r->win);
  }
 }return h[2];
}
static int reached,leaves,tasks;static U *seen,*seenpack;
static FILE *mapfile,*paths;static char pathbuf[200];
static void replay(int i,int p,int t){
 CHECK(!seen[i]++);seenpack[p]=1;
 State *s=base.s+i,*r=pack.s+p;Board d=turn(&s->board,t);
 CHECK(same(&d,&r->board)&&s->ply==r->ply&&s->win==r->win&&s->total==r->total&&s->n==r->n);
 CHECK(s->def==NONE&&(!s->win||!s->n));
 if(paths)fprintf(paths,"%d,%s\n",i,pathbuf);
 if(mapfile)fprintf(mapfile,"%d,%d,%d\n",i,p,t);
 reached++;if(!s->n&&!s->win)leaves++;
 for(int w=0;w<N&&!s->win;w++)if(free_at(&s->board,w)){
  Edge *a=at(&base,s,w),*b=at(&pack,r,rot[t][w]);
  if(!a){CHECK(!b);tasks++;continue;}
  CHECK(b&&a->b<N&&!a->t&&rot[t][a->b]==reply(r,*b)&&a->estimate==b->estimate);
  size_t len=strlen(pathbuf);CHECK(len+10<sizeof pathbuf);
  sprintf(pathbuf+len," %s %s",coord[w],coord[a->b]);
  replay(a->child,b->child,compose[b->t][t]);pathbuf[len]=0;
 }
}
static int verify(int output){
 int a=read_graph(&base,BASE),p=read_graph(&pack,PACK);
 Board b={0};put(&b,0,112);CHECK(a==0&&same(&b,&base.s[a].board)&&!base.s[a].win&&base.s[a].ply==1);
 seen=calloc(base.ns,1);seenpack=calloc(pack.ns,1);CHECK(seen&&seenpack);
 if(output)mapfile=openfile(PACK "_map.csv","wb");
 if(mapfile)fprintf(mapfile,"original,representative,to_rep\n");
 strcpy(pathbuf,"h8");
 if(output){paths=openfile(BASE "_paths.csv","wb");fprintf(paths,"id,path\n");}
 replay(a,p,0);
 if(paths)done(paths);
 CHECK(reached==base.ns);
 for(int i=0;i<pack.ns;i++)CHECK(seenpack[i]);
 if(mapfile)done(mapfile);
 printf("replayed=%d pairs=%d book_leaves=%d frontier=%d packed=%d pairs=%d\n",reached,base.ne,leaves,tasks,pack.ns,pack.ne);
 return p;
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
static void generate(void){
 load_db();Board b={0};put(&b,0,112);Hash h={0};h=add(h,0,112);
 int r=lookup(&b,h,-1,0);CHECK(r);build(b,h,r,1,112);free(db);
 printf("built %d\n",base.ns);compress();
 write_graph(&base,BASE,0);write_graph(&pack,PACK,rep[0]);
 free(base.s);free(base.e);free(pack.s);free(pack.e);
 int p=verify(1);export_graph(&base,BASE,0);export_graph(&pack,PACK,p);
 FILE *f=openfile(BASE "_audit.txt","wb");
 fprintf(f,"raw_rows=%d\neligible=%d\nunique_hints=%d\nstates=%d\npairs=%d\nuncompressed_leaves=%d\nfrontier_inputs=%d\npack_states=%d\npack_pairs=%d\ndefault_groups=%d\ndefault_replies=%d\npacked_rules=%d\nall_legal_moves_roundtrip=PASS\nstrategy=REQUIRES_SEARCH\n",rows,usable,dn,reached,base.ne,leaves,tasks,pack.ns,pack.ne,groups,defaults,rule_count);done(f);
}
/* Allows the entire second stage to be rebuilt from the first cut alone. */
static void repack(void){
 CHECK(read_graph(&base,BASE)==0);
 compress();write_graph(&pack,PACK,rep[0]);
 free(base.s);free(base.e);free(pack.s);free(pack.e);
 int p=verify(1);export_graph(&base,BASE,0);export_graph(&pack,PACK,p);
}
#include "search.h"
#include "audit.h"
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();
 if(argc==2&&!strcmp(argv[1],"build"))generate();
 else if(argc==2&&!strcmp(argv[1],"pack"))repack();
 else if(argc==2&&!strcmp(argv[1],"check"))verify(0);
 else if(argc==2&&!strcmp(argv[1],"audit"))return audit_outputs();
 else return search_main(argc,argv);
 return 0;
}

