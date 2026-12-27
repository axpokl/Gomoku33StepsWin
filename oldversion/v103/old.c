#include "base.h"
#include "schema.h"
static int blk[1<<20];
static int bf5(Board b){Q h=0;for(int i=0;i<4;i++)h=(h*73)^b.a[0][i];h*=11400714819323198485ull;return h>>44;}
static void parent5(void){
 FILE *f=openfile("map/v102/pending_unique.csv","r");char line[512],*v[24];CHECK(fgets(line,sizeof line,f));
 int n=0;while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;CHECK(fields76(line,v)==3&&n<K5);
  Target *t=&targets[n++];t->cap=atoi(v[0]);t->board=parse_board(v+1);t->ply=stones(t->board);
 }done(f);CHECK(n==K5);
}
#ifndef SNAP5
int main(void){
 SetProcessAffinityMask(GetCurrentProcess(),65535);load102();parent5();routes5();
 table=calloc(4194304,sizeof(Cell));CHECK(table);
 for(int j=0;j<JOBS;j++)if(route[j].limit&&route[j].old<N){
  Board b=targets[j/N].board,key;blk[bf5(b)]=1;put(&b,1,j%N);int t=canonical84(b,&key);
  Cell *s=audit_lookup(key,1);CHECK(!s->listed&&t==route[j].frame);s->listed=1+j;
 }
 FILE *out=openfile(F5 "intersections.csv","wb");
 fputs("job,parent,w,old,projected,total,upper,to,kind,transform,conflict\n",out);
 int rows=0,dupes=0;FILE *snapshot=openfile(F5 "scratch_base.bin","wb");
 for(int i=0;i<G;i++)if(g[i].active){
  Vertex *p=g+i;
  CHECK(fwrite(&i,4,1,snapshot)==1&&fwrite(p,sizeof(Vertex),1,snapshot)==1&&fwrite(p->to,4,N,snapshot)==N);
  if(p->ply<11)continue;Board key;canonical84(p->b,&key);if(!blk[bf5(key)])continue;
  for(int w=0;w<N;w++)if(p->d[w]){
   Board b=p->b;put(&b,1,w);int t=canonical84(b,&key);Cell *s=audit_lookup(key,0);if(!s)continue;
   int j=s->listed-1,trans=compose[inv[route[j].frame]][t],m=rot[trans][p->m[w]];
   fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",j,i,w,p->m[w],m,p->d[w],p->mx,p->to[w],p->kind[w],trans,route[j].conflict);
   rows++;dupes+=m!=route[j].old;
  }
 }
 done(snapshot);done(out);printf("overlap refs=%d different=%d\n",rows,dupes);
}
#endif

