#define __USE_MINGW_ANSI_STDIO 1
#include <windows.h>
#include <process.h>
#include "../v65/board.h"
#include "../v68/threat.h"
#define ROOT "map/v65-v68/wl_h8_blackleaf_fast_few_sym_same"
#define BOOK ROOT "_plus2"
#define REPORT BOOK "_vct70"
typedef struct {Board b; int raw,ply,view,first,n,in,parent,frame,w,m;Result fast,best;int retry;} Row;
typedef struct {int w,m,t,id;} Edge70;
static Row *row;
static Edge70 *arc;
static int nodes,arcs,base,leaves,extended,phase;
static volatile LONG cursor;
static double seconds(void){
 LARGE_INTEGER t,f;CHECK(QueryPerformanceFrequency(&f)&&QueryPerformanceCounter(&t));
 return (double)t.QuadPart/f.QuadPart;
}
static void readbook(void){
 int hd[4];FILE *f=openfile(BOOK ".tree","rb");CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x6401&&hd[1]==2);
 nodes=hd[2];arcs=hd[3];CHECK(nodes>0&&nodes<1500000&&arcs>0&&arcs<2000000);
 row=calloc(nodes,sizeof *row);arc=calloc(arcs,sizeof *arc);CHECK(row&&arc);
 int used=0;
 for(int i=0;i<nodes;i++){
  int key[4];Row *s=row+i;
  CHECK(fread(key,sizeof key,1,f)==1&&fread(&s->b,sizeof(Board),1,f)==1);
  s->raw=key[1];s->ply=key[3];s->view=fgetc(f);s->n=fgetc(f);s->first=used;
  if(s->raw<0&&!base)base=i;
  CHECK(s->raw>=0?!base:(s->raw==-i&&!s->n&&!s->view));
  CHECK(s->view>=0&&s->view<8&&s->n>=0&&s->n<N&&used+s->n<=arcs);
  CHECK(s->ply>0&&s->ply<=33&&(s->ply&1));
  if(!s->n)leaves++;
  U seen[N]={0};
  for(int j=0;j<s->n;j++){
   Edge70 *e=&arc[used++];e->w=fgetc(f);e->m=fgetc(f);e->t=fgetc(f);
   CHECK(fread(&e->id,4,1,f)==1&&e->id>0&&e->id<nodes);
   CHECK(e->w>=0&&e->w<N&&e->m>=0&&e->m<N&&e->t>=0&&e->t<8&&!seen[e->w]++);
   Row *c=row+e->id;
   if(!c->in++){c->parent=i;c->w=e->w;c->m=e->m;c->frame=e->t;}
  }
 }
 CHECK(fgetc(f)==EOF&&used==arcs&&base>0);done(f);
 Board first={0};put(&first,0,112);CHECK(same(&row[0].b,&first)&&row[0].ply==1);
 for(int i=0;i<nodes;i++){
  Row *s=row+i;CHECK(!i||s->in>0);
  if(i>=base)CHECK(s->in==1&&s->frame==0);
  if(!s->n)continue;
  int expanded=arc[s->first].id>=base;
  if(expanded){extended++;CHECK(s->n==N-s->ply);}
  for(int j=0;j<s->n;j++){
   Edge70 e=arc[s->first+j];CHECK((e.id>=base)==expanded);
   Board b=s->b;put(&b,1,e.w);CHECK(!five(&b,1,e.w));put(&b,0,e.m);
   Board child=turn(&b,e.t);
   CHECK(same(&child,&row[e.id].b)&&s->ply+2==row[e.id].ply);
  }
 }
 printf("nodes=%d arcs=%d leaves=%d base=%d extended=%d\n",nodes,arcs,leaves,base,extended);
}
static int bound(Row *s,Result r){return won(r)?s->ply+r.depth:0;}
static int ok(Row *s,Result r){return won(r)&&bound(s,r)<=33;}
static unsigned __stdcall search(void *arg){
 (void)arg;Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=1;q->quick=!phase;
 for(;;){
  int i=InterlockedIncrement(&cursor);if(i>=nodes)break;
  Row *s=row+i;if(s->n||(phase&&ok(s,s->best)))continue;
  if(phase>1&&s->best.status!=CAPPED&&!won(s->best))continue;
  Board b=i<base?turn(&s->b,s->view):s->b;
  Result r=evaluate_leaf(q,&b,s->ply,vcf_limit,vct_limit);
  if(!phase)s->fast=s->best=r;
  else{
   s->retry=vct_limit;
   if(!won(s->best)||(won(r)&&r.depth<s->best.depth))s->best=r;
  }
 }
 free(q->tr.v);free(q);return 0;
}
static void run(int limit){
 HANDLE th[20];vct_limit=limit;cursor=-1;
 for(int j=0;j<threads;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,search,NULL,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(threads,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<threads;j++)CloseHandle(th[j]);
}
static void stats(void){
 for(int g=0;g<3;g++){
  int count=0,h[7]={0},good=0;
  for(int i=0;i<nodes;i++)if(!row[i].n&&(g==2||g==(i>=base))){
   Row *s=row+i;Result r=s->best;CHECK(r.status);count++;h[r.status]++;good+=ok(s,r);
  }
  printf("%s %d: five=%d vcf=%d vct=%d refuted=%d unknown=%d limit=%d within33=%d pending=%d\n",
   g==0?"retained":g==1?"added":"all",count,h[FIVE],h[FORCE],h[THREAT],h[REFUTED],h[UNKNOWN],h[CAPPED],good,count-good);
 }
}
static void write_result(void){
 FILE *f=openfile(REPORT ".csv","wb"),*p=openfile(REPORT "_pending.csv","wb");
 FILE *u=openfile(REPORT "_unverified.csv","wb");
 setvbuf(f,NULL,_IOFBF,1<<20);
 const char *header="id,source_index,ply,fast_status,fast_total,fast_33,retry_limit,best_status,best_total,within_33";
 fprintf(f,"%s\n",header);
 for(int z=0;z<2;z++)fprintf(z?u:p,"%s,parent_id,added_white,added_black,black,white,game_path\n",header);
 for(int i=0;i<nodes;i++){
  Row *s=row+i;if(s->n)continue;
  Result a=s->fast,b=s->best;char line[300];
  sprintf(line,"%d,%d,%d,%s,%d,%d,%d,%s,%d,%d",i,s->raw,s->ply,reason[a.status],bound(s,a),ok(s,a),s->retry,reason[b.status],bound(s,b),ok(s,b));
  fprintf(f,"%s\n",line);if(ok(s,a))continue;
  for(int z=0;z<2;z++){
  if(z&&ok(s,b))continue;
  FILE *list=z?u:p;
  fprintf(list,"%s,",line);
  if(i>=base)fprintf(list,"%d,%s,%s",s->parent,coord[s->w],coord[s->m]);else fputs(",,",list);
  for(int c=0;c<2;c++){
   fputc(',',list);for(int u=0;u<N;u++)if(has(&s->b,c,u))fputs(coord[u],list);
  }
  int ids[18],k=0,t=0;for(int j=i;j;j=row[j].parent)ids[k++]=j;
  fputs(",h8",list);
  while(k){
   Row *c=row+ids[--k];fprintf(list," %s %s",coord[rot[t][c->w]],coord[rot[t][c->m]]);
   t=compose[t][inv[c->frame]];
  }
  fputc('\n',list);
 }
 }
 done(p);done(u);done(f);
}
#include "compact.h"
int main(int argc,char **argv){
 setbuf(stdout,NULL);threads=14;
 double start=seconds();init();init_lines();readbook();double load=seconds();
 if(argc==2&&!strcmp(argv[1],"compact")){compact();return 0;}
 run(32000);double fast=seconds();stats();
 printf("read+structure %.3fs fast+replay %.3fs total_to_fast %.3fs\n",load-start,fast-load,fast-start);
 if(argc==1)return 0; /* Quick timing only: leave the deep reports intact. */
 for(phase=1;phase<argc;phase++){
  int limit=atoi(argv[phase]);CHECK(limit>32000&&limit<=8000000);
  double a=seconds();run(limit);double b=seconds();stats();printf("retry %d %.3fs\n",limit,b-a);
 }
 double a=seconds();write_result();double b=seconds();
 printf("reports %.3fs end-to-end %.3fs\n",b-a,b-start);return 0;
}
