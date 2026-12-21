#define REFINE77
#include "build.c"
#include "read.h"
#define MAXTASK 200000
typedef struct {int key,t;} Gap77;
typedef struct {Board b;int cap,ply,next,hard,selected,count,first,solved,ai,aid;Bytes pack;} Task77;
static Task77 work[MAXTASK];
static Gap77 *todo[MAXID];
static int start77[1<<19],amount,schedule77[MAXTASK],nj,local77[MAXID];
static void reconstruct(int i,Board b){
 State77 *s=state[i];if(todo[i]){CHECK(same(&s->board,&b));return;}
 s->board=b;todo[i]=calloc(s->used,sizeof(Gap77));CHECK(todo[i]);
 for(int j=0;j<s->used;j++)local77[i]+=s->edge[j].type==GAP;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];Board c=b;put(&c,1,a.w);
  if(a.type==CHILD){
   put(&c,0,a.b);reconstruct(a.ref,turn(&c,a.tr));continue;
  }
  if(a.type!=GAP)continue;
  Board canon=c;int t=0;
  for(int k=1;k<8;k++){Board v=turn(&c,k);if(memcmp(&v,&canon,sizeof c)<0){canon=v;t=k;}}
  Q h=a.limit;
  for(int k=0;k<2;k++)for(int v=0;v<4;v++){h^=canon.a[k][v];h*=1099511628211ULL;h^=h>>27;}
  int slot=h&((1<<19)-1),q=start77[slot];
  while(q&&!(work[q].cap==a.limit&&same(&work[q].b,&canon)))q=work[q].next;
  if(!q){
   q=++amount;CHECK(q<MAXTASK);Task77 *p=work+q;p->b=canon;p->cap=a.limit;p->ply=s->depth+1;
   p->next=start77[slot];start77[slot]=q;p->first=rot[t][a.b];p->hard=local77[i];
  }
  work[q].count++;if(local77[i]<work[q].hard)work[q].hard=local77[i];
  todo[i][j]=(Gap77){q,t};
 }
}
static int phase77;
static unsigned __stdcall resolve77(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int r=InterlockedIncrement(&cur);if(r>=nj)break;
  int key=schedule77[r];Task77 *p=work+key;
  if(p->solved)continue;
  int c=p->cap,ply=p->ply,m=NONE,d=0;
  if(phase77){
   m=p->ai;if(m<N)d=use_move(q,p->b,ply,c,m,240000);
   if(!d)continue;
  }else{
   d=prove(q,&p->b,ply,c,140000,&m);
   if(!d){m=p->first;d=use_move(q,p->b,ply,c,m,120000);}
   if(!d){
    Option opts[N];int k=choices(&p->b,opts,9);
    for(int z=0;z<k&&!d;z++){
     m=opts[z].m;if(m==p->first)continue;
     d=use_move(q,p->b,ply,c,m,8000);
    }
   }
  }
  if(d){
   CHECK(m<N&&free_at(&p->b,m)&&d<=c);p->solved=d;p->selected=m;
   if(d>ply+1){p->pack.mode=q->vct;p->pack.d=d;encode77(&p->pack,&q->tr,q->tr.last);}
   InterlockedIncrement(&successful);
  }
 }
 release(q);return 0;
}
static unsigned __stdcall ai77(void *arg){
 Engine *e=engines+(intptr_t)arg;
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=ntasks)break;
  Job73 *job=tasks+j;
  Sleep(10);fprintf(e->in,"INFO MAX_MOVES %d\n",job->cap);fflush(e->in);
  job->a=solve_engine(e,j);
 }
 return 0;
}
static void hints77(int cached){
 for(int j=0;j<nj;j++){
  int i=schedule77[j];Task77 *p=work+i;
  if(!p->solved)tasks[ntasks++]=(Job73){p->b,i,0,0,p->ply,p->cap,{0}};
 }
 printf("AI jobs=%d\n",ntasks);
 if(!cached&&ntasks){
  int threads77=8;budget=18000;group=CreateJobObjectA(NULL,NULL);CHECK(group);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
  for(int j=0;j<threads77;j++)launch(engines+j);
  pool(threads77,ai77);
  for(int j=0;j<threads77;j++){fputs("END\n",engines[j].in);fclose(engines[j].in);}
  for(int j=0;j<threads77;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
  CloseHandle(group);
 }
 FILE *f=openfile(V77 "_ai.csv",cached?"r":"wb");char buf[256];
 if(cached){CHECK(fgets(buf,sizeof buf,f));}else fputs("task,ply,cap,canonical_move,ev,reported_total\n",f);
 for(int j=0;j<ntasks;j++){
  int i=tasks[j].k;Task77 *p=work+i;Analysis a=tasks[j].a;
  if(!cached){
   p->ai=a.move;p->aid=a.mate>0?p->ply+a.mate:0;
   fprintf(f,"%d,%d,%d,%s,%s,%d\n",i,p->ply,p->cap,coord[p->ai],a.ev,p->aid);
  }else{
   int k,l,c;char m[6];CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&k,&l,&c,m,&p->aid)==5);
   CHECK(i==k&&l==p->ply&&c==p->cap);p->ai=pt77(m);
  }
  CHECK(p->ai<N&&free_at(&p->b,p->ai));
 }
 done(f);
}
static void transform77(Bytes *dest,Bytes *source,int t){
 CHECK(source->at<source->n);int count=source->p[source->at++];add77(dest,count);
 for(int j=0;j<count;j++){
  CHECK(source->at+1<source->n);
  int w=source->p[source->at++],b=source->p[source->at++];add77(dest,w==NONE?NONE:rot[t][w]);add77(dest,rot[t][b]);transform77(dest,source,t);
 }
}
static void finish77(void){
 int count=0,before=0,after=0,notused=0;
 FILE *f=openfile(V77 "_changes.csv","wb");
 fputs("parent_id,white_stored,previous_black,new_black,cap,total,task,source\n",f);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];int miss=local77[i];before+=miss;
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP)continue;
   Gap77 g=todo[i][j];Task77 *p=work+g.key;
   if(!p->solved)continue;
   int t=inv[g.t],m=rot[t][p->selected];
   if(p->solved>binding(i,a->w,m)){notused++;continue;}
   fprintf(f,"%d,%s,%s,%s,%d,%d,%d,%s\n",i,coord[a->w],coord[a->b],coord[m],a->limit,p->solved,g.key,p->ai<N?"AI_THEN_VCT":"VCT");
   a->b=m;a->limit=smaller(a->limit,binding(i,a->w,m));
   if(p->solved==s->depth+2)a->type=DONE5;
   else{
    CHECK(s->nt<N);
    a->type=CERT;a->ref=s->nt++;
    Bytes *d=s->pkt+a->ref;d->mode=p->pack.mode;d->d=p->solved;p->pack.at=0;
    transform77(d,&p->pack,t);CHECK(p->pack.at==p->pack.n);
   }
   count++;miss--;
  }
  after+=miss;
 }
 done(f);printf("gaps %d -> %d; new certificates=%d excluded tight=%d\n",before,after,count,notused);
 save77(V77 "_refined.proof");
}
#ifndef EXTEND77
int main(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();read75();load77(V77 ".proof");Board b={0};put(&b,0,112);reconstruct(0,b);
 for(int j=1;j<=amount;j++){work[j].ai=NONE;if(work[j].hard<=2)schedule77[nj++]=j;}
 printf("unique=%d focused=%d\n",amount,nj);vcf_limit=1024;
 pool(12,resolve77);printf("local success %ld\n",successful);
 CHECK(argc==1||(argc==2&&!strcmp(argv[1],"engine")));
 hints77(argc==1);phase77=1;pool(12,resolve77);
 printf("total success %ld\n",successful);finish77();return 0;
}

#endif
