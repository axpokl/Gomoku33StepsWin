#include "jobs.h"
#define main grow78_main
#include "../v78/grow.c"
#undef main
static int score79[MAXTASK],bestTotal[MAXTASK],bestMove[MAXTASK],approved[MAXTASK],primary79[MAXTASK];
static int alt79[MAXTASK],target79[MAXTASK],used79[MAXTASK];
static int scoreNode(Branch78 *b,int *high){
 State77 *s=&b->s;int cost=1;
 for(int j=0;j<s->used;j++){
  Answer a=s->edge[j];
  if(a.type==CHILD){cost+=scoreNode(b->child[j],high);continue;}
  CHECK(a.type==DONE5||a.type==CERT);
  cost++;int d=a.type==DONE5?s->depth+2:s->pkt[a.ref].d;
  if(*high<d)*high=d;
 }
 return cost;
}

static void consider79(int k,Branch78 *b,int m){
 if(!b)return;
 int d=0,cost=scoreNode(b,&d);
 if(solution[k]&&(cost>score79[k]||(cost==score79[k]&&d>=bestTotal[k]))){discard78(b);return;}
 discard78(solution[k]);solution[k]=b;score79[k]=cost;bestTotal[k]=d;bestMove[k]=m;
}
typedef struct {int worker,left,key,seq;} Guide;
typedef struct {int n,ply,m,report,ms;Board pos;} Hint;
static Hint log80[3000][10];static int jobs80[MAXTASK];
static volatile LONG asked80;
static Analysis ask80(Guide *ctx,Board z,int ply){
 Engine *e=engines+ctx->worker;int id=ctx->worker;CHECK(ctx->left>0);ctx->left--;
 tasks[id]=(Job73){z,0,0,0,ply,33,{0}};
 Sleep(3);fprintf(e->in,"INFO MAX_MOVES 33\n");CHECK(!fflush(e->in));
 Analysis a=solve_engine(e,id);int slot=ctx->seq++;
 CHECK(slot<10&&ctx->key<3000);
 log80[ctx->key][slot]=(Hint){1,ply,a.move,a.mate>0?ply+a.mate:0,a.ms,z};
 InterlockedIncrement(&asked80);return a;
}
static Branch78 *try80(Guide *ctx,Thread78 *c,Board b,int depth,int cap,int remaining){
 if(!remaining||depth+2>cap||c->left<=0)return NULL;
 c->tried++;c->left--;
 Search *q=c->q,*nil=c->nil[remaining];
 int def=NONE,scale=cap-depth<=12?45000:cap-depth<=16?16000:5400;
 int nd=tactical78(c,nil,b,depth+1,cap,NONE,&def,scale);
 if(!nd)def=NONE;
 Branch78 *out=calloc(1,sizeof *out);CHECK(out);out->height=out->nodes=1;
 State77 *s=&out->s;s->board=b;s->depth=depth;s->limit=cap;s->def=def;s->used=N-depth;
 s->edge=calloc(s->used,sizeof *s->edge);s->pkt=calloc(N,sizeof *s->pkt);CHECK(s->edge&&s->pkt);
 int ix[N],order[N],n=0,packet=-1,at=0;
 for(int w=0;w<N;w++)if(free_at(&b,w)){ix[w]=n;s->edge[n++].w=w;}
 CHECK(n==s->used);
 /* Check the point that takes away the default first. */
 if(nd)order[at++]=def;
 for(int w=0;w<N;w++)if(free_at(&b,w)&&w!=def)order[at++]=w;
 CHECK(at==n);
 for(int t=0;t<n;t++){
  int w=order[t],j=ix[w];Answer *a=s->edge+j;a->limit=cap;
  Board z=b;put(&z,1,w);c->scanned++;
  if(five(&z,1,w))goto fail;
  if(nd&&w!=def){
   Board y=z;put(&y,0,def);
   if(five(&y,0,def)){a->b=def;a->type=DONE5;continue;}
   if(nd>depth+2&&replay_win(&nil->tr,&y,1,nil->vct,nd-depth-2)){
    if(packet<0)packet=pack77(s,nil,nd);
    a->b=def;a->type=CERT;a->ref=packet;continue;
   }
  }
  int m=NONE,d=tactical78(c,q,z,depth+1,cap,def,&m,scale);
  if(d){
   a->b=m;
   if(d==depth+2)a->type=DONE5;
   else{a->type=CERT;a->ref=pack77(s,q,d);}
   continue;
  }
  if(depth+4>cap||!c->left)goto fail;
  int hint=NONE;
  if(ctx->left){
   Analysis a0=ask80(ctx,z,depth+1);
   hint=a0.move;
   d=use_move(q,z,depth+1,cap,hint,62000);
   if(d){
    a->b=hint;
    if(d==depth+2)a->type=DONE5;
    else{a->type=CERT;a->ref=pack77(s,q,d);}
    continue;
   }
  }
  if(remaining<=1)goto fail;
  Option opts[N];int count=choices(&z,opts,4);
  for(int k=-2;k<count&&c->left;k++){
   m=k==-2?hint:k==-1?def:opts[k].m;
   if(m>=N||m==w||(k>=0&&m==def)||(k>=-1&&m==hint))continue;
   Board y=z;put(&y,0,m);
   if(five(&y,0,m)){a->type=DONE5;a->b=m;break;}
   Branch78 *sub=NULL;
   if(k==-2)sub=try80(ctx,c,y,depth+2,cap,remaining-1);
   else sub=attempt78(c,y,depth+2,cap,1);
   if(!sub)continue;
   a->type=CHILD;a->b=m;out->child[j]=sub;out->nodes+=sub->nodes;
   if(out->height<=sub->height)out->height=sub->height+1;
   break;
  }
  if(a->type==GAP)goto fail;
 }
 return out;
fail:
 discard78(out);return NULL;
}

static unsigned __stdcall walk80(void *arg){
 Thread78 c={0}; c.q=workspace(); for(int k=1;k<=4;k++)c.nil[k]=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=number78)break;
  int i=list78[j];Task77 *p=work+i;
  Guide ctx={(int)(intptr_t)arg,jobs80[i]<=2?7:3,j,0};
  int m=p->ai;CHECK(m<N&&free_at(&p->b,m));
  int d=use_move(c.q,p->b,p->ply,33,m,185000);
  if(d){
   p->solved=d;bestMove[i]=m;
   if(d>p->ply+1){p->pack.d=d;p->pack.mode=c.q->vct;encode77(&p->pack,&c.q->tr,c.q->tr.last);}
  }else{
   Board z=p->b;put(&z,0,m);
   c.left=jobs80[i]<=2?140:50;
   consider79(i,try80(&ctx,&c,z,p->ply+1,33,4),m);
  }
  if(solution[i]||p->solved)InterlockedIncrement(&successful);
  if(InterlockedIncrement(&completed)%100==0)printf("guided=%ld proved=%ld AI=%ld\n",completed,successful,asked80);
 }
 for(int k=1;k<=4;k++)release(c.nil[k]);
 release(c.q);return 0;
}

static int rank79(const void *a,const void *b){
 int i=*(const int *)a,j=*(const int *)b;
 int x=score79[i]*work[j].count,y=score79[j]*work[i].count;
 if(x!=y)return x<y?-1:1;
 if(work[i].hard!=work[j].hard)return work[i].hard-work[j].hard;
 return i-j;
}
static int size79(void){
 int size=0;
 for(int i=0;i<MAXID;i++)if(state[i])size+=1+state[i]->used-sub78[i];
 return size;
}
int main(void){
 jobs79();resume79(BASE79 "_merged.proof");nextid=last78+1;
 for(int i=1;i<=amount;i++){work[i].ai=NONE;alt79[i]=NONE;}
 FILE *f=openfile(BASE79 "_gaps_ai.csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,f));
 for(int j=0;j<ntasks;j++){
  int i,l,c,d;char m[6];CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5);
  CHECK(i==tasks[j].k&&l==work[i].ply&&c==33);
  work[i].ai=pt77(m);work[i].aid=d;CHECK(work[i].ai<N&&free_at(&work[i].b,work[i].ai));
 }
 CHECK(fgetc(f)==EOF);done(f);
 for(int i=0;i<=last78;i++)if(state[i]&&gaps78[i]){
  State77 *s=state[i];for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   Gap77 g=todo[i][j];int m=s->def;if(wanted80[g.key]&&gaps78[i]<=5&&(!jobs80[g.key]||jobs80[g.key]>gaps78[i]))jobs80[g.key]=gaps78[i];
   if(m<N&&m!=s->edge[j].w)alt79[g.key]=rot[g.t][m];
  }
 }
 int room=17750000-size79();
 DWORD t0=GetTickCount();vcf_limit=1200;for(int i=1;i<=amount;i++)if(jobs80[i]&&work[i].aid>0&&work[i].aid<=33)list78[number78++]=i;
 CHECK(number78<3000);
  int nt=10;budget=18000;cur=-1;finished=0;
 printf("guided jobs %d\n",number78);
 group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int j=0;j<nt;j++)launch(engines+j);
 HANDLE th[16];
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,walk80,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}

 for(;;){
  DWORD code=WaitForMultipleObjects(nt,th,TRUE,200);
  CHECK(code==WAIT_TIMEOUT||code==WAIT_OBJECT_0);
  for(int j=0;j<nt;j++){
   Engine *e=engines+j;
   if(InterlockedCompareExchange(&e->waiting,2,1)==2){
    DWORD written;CHECK(WriteFile(e->pipe,"ABOUT\n",6,&written,NULL)&&written==6);
   }
  }

  if(code==WAIT_OBJECT_0)break;
 }
 CHECK(completed==number78);
 for(int j=0;j<nt;j++){CloseHandle(th[j]);fputs("END\n",engines[j].in);fclose(engines[j].in);}
 for(int j=0;j<nt;j++){WaitForSingleObject(engines[j].process,3000);CloseHandle(engines[j].process);fclose(engines[j].out);}
 CloseHandle(group);

 f=openfile(BASE79 "_guided_ai.csv","wb");
 fputs("task,attempt,ply,black,white,reply,reported_total,ms\n",f);
 for(int j=0;j<number78;j++)for(int k=0;k<10&&log80[j][k].n;k++){
  Hint h=log80[j][k];fprintf(f,"%d,%d,%d",list78[j],k,h.ply);
  for(int col=0;col<2;col++){fputc(',',f);for(int m=0;m<N;m++)if(has(&h.pos,col,m))fputs(coord[m],f);}
  fprintf(f,",%s,%d,%d\n",coord[h.m],h.report,h.ms);
 }
 done(f);
 
 qsort(list78,number78,sizeof(int),rank79);
 f=openfile(BASE79 "_guided_selection.csv","wb");
 fputs("task,old_cap,proved_total,added_nodes,added_groups,covered_edges,selected\n",f);
 int declined=0,attached=0;
 for(int j=0;j<number78;j++){
  int i=list78[j];Task77 *p=work+i;Branch78 *b=solution[i];if(!b&&!p->solved)continue;
  int cost=b?score79[i]-p->count:0;
  if(cost>room){declined++;}else{
   approved[i]=1;room-=cost;
   if(b){CHECK(nextid+b->nodes<MAXID);assign78(b);}
   attached+=p->count;
  }
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",i,p->cap,b?bestTotal[i]:p->solved,cost,b?b->nodes:0,p->count,approved[i]);
 }
 done(f);
 for(int i=0;i<=last78;i++)if(state[i]&&gaps78[i]){
  State77 *s=state[i];for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP)continue;
   Gap77 g=todo[i][j];int k=g.key;if(!approved[k])continue;
   Task77 *p=work+k;Answer prev=*a;Branch78 *b=solution[k];a->b=rot[inv[g.t]][bestMove[k]];
   a->limit=b?bestTotal[k]:p->solved;
   if(b){a->type=CHILD;a->tr=g.t;a->ref=b->nid;}
   else if(p->solved==s->depth+2)a->type=DONE5;
   else{
    CHECK(s->nt<N);a->type=CERT;a->ref=s->nt++;Bytes *v=s->pkt+a->ref;
    v->mode=p->pack.mode;v->d=p->solved;p->pack.at=0;
    transform77(v,&p->pack,inv[g.t]);CHECK(p->pack.at==p->pack.n);
   }
   change79(i,prev,*a,b?b->nodes:0);
  }
 }
 CHECK(attached==count79);publish79(BASE79 "_guided");
 printf("added=%d omitted_for_size=%d room=%d extra_groups=%d trials=%ld checks=%ld seconds=%.3f\n",attached,declined,room,nextid-last78-1,visited,white78,(GetTickCount()-t0)/1000.);return 0;
}