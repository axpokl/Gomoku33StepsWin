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

static int step80(Bytes *p,Trace *t){
 CHECK(p->at<p->n);int n=p->p[p->at++],head=0;
 for(int k=0;k<n;k++){
  CHECK(p->at+2<=p->n);int w=p->p[p->at++],b=p->p[p->at++];
  int tail=step80(p,t);
  int z=link_step(t,b,tail,0);head=link_step(t,w,z,head);
 }
 return head;
}

/* First remove a child if one of this node's other proofs covers
   the exact white move. No pending branches are ever added. */
static int squeeze80(Branch78 *b){
 State77 *s=&b->s;Trace t[N]={0};int n=1;
 for(int j=0;j<s->used;j++)if(b->child[j]){
  Answer *a=s->edge+j;
  Board z=s->board;put(&z,1,a->w);
  for(int k=0;k<s->used;k++){
   Answer x=s->edge[k];if(x.type!=CERT||a->w==x.b)continue;
   Board y=z;put(&y,0,x.b);CHECK(!five(&y,0,x.b));
   Bytes p=s->pkt[x.ref];Trace *h=t+x.ref;
   if(!h->active){h->active=1;h->last=step80(&p,h);CHECK(p.at==p.n);}
   if(!replay_win(h,&y,1,p.mode,p.d-s->depth-2))continue;
   x.w=a->w;*a=x;discard78(b->child[j]);b->child[j]=NULL;break;
  }
  if(b->child[j])n+=squeeze80(b->child[j]);
 }
 for(int j=0;j<s->nt;j++)free(t[j].v);
 b->nodes=n;return n;
}
static int postponed80[MAXTASK],openNow80[MAXID],saves80[MAXTASK];

static unsigned __stdcall solveGaps(void *arg){
 (void)arg;Thread78 c={0};c.q=workspace();
 for(int k=1;k<=4;k++)c.nil[k]=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=number78)break;
  int i=list78[j];Task77 *p=work+i;int ply=p->ply,ai=p->ai,ad=p->aid;
  Option v[N];int n=choices(&p->b,v,7),quick=0;U seen[N]={0};
  for(int k=-3;k<(quick?0:n);k++){
   int m=k==-3?ai:k==-2?p->first:k==-1?alt79[i]:v[k].m;
   if(m>=N||seen[m]++||!free_at(&p->b,m))continue;
   Board board=p->b;put(&board,0,m);
   int target=ai==m&&ad?ad:smaller(33,p->cap+4);if(target<ply+1)target=33;
   int d=prove(c.q,&board,ply+1,target,quick?900:(k<0?42000:4000),NULL);
   if(!d&&!quick&&target<33)d=prove(c.q,&board,ply+1,33,k<0?30000:2800,NULL);
   if(d){
    discard78(solution[i]);solution[i]=NULL;p->solved=d;bestMove[i]=m;
    if(d>ply+1){p->pack.d=d;p->pack.mode=c.q->vct;encode77(&p->pack,&c.q->tr,c.q->tr.last);}
    break;
   }
   if(quick)continue;
   int caps[]={33,target,cap80[i]};
   U tried[34]={0};
   for(int t=0;t<(k==-3?3:k<0?2:1);t++){
    int cap=caps[t];if(cap<ply+3||tried[cap]++)continue;
    c.left=1;consider79(i,attempt78(&c,board,ply+1,cap,1),m);
    if(solution[i]&&solution[i]->nodes==1)break;
    if(k>0)continue;
    c.left=k==-3&&ad?95:12;consider79(i,attempt78(&c,board,ply+1,cap,2),m);
    if((!solution[i]||solution[i]->nodes>4)&&k<0){
     c.left=k==-3&&ad?240:30;consider79(i,attempt78(&c,board,ply+1,cap,3),m);
    }
    if(!solution[i]&&k==-3&&ad&&t==0){
     c.left=p->hard<=3?530:180;consider79(i,attempt78(&c,board,ply+1,cap,4),m);
    }
   }
   if(solution[i]&&solution[i]->nodes==1)break;
  }
  if(solution[i]||p->solved)InterlockedIncrement(&successful);
  if(InterlockedIncrement(&completed)%200==0)printf("searched=%ld proved=%ld\n",completed,successful);
 }
 InterlockedExchangeAdd(&visited,c.tried);InterlockedExchangeAdd(&white78,c.scanned);
 for(int k=1;k<=4;k++){release(c.nil[k]);}release(c.q);return 0;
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
 jobs79();resume79(BASE79 "_best.proof");nextid=last78+1;
 for(int i=1;i<=amount;i++)work[i].count=0;
 FILE *old80=openfile(BASE79 "_selection.csv","r");char text80[512];CHECK(fgets(text80,sizeof text80,old80));
 while(fgets(text80,sizeof text80,old80)){int k,t;CHECK(sscanf(text80,"%d,%*d,%*d,%*d,%*d,%*d,%d",&k,&t)==2);postponed80[k]=!t;}
 done(old80);
 for(int d=31;d>=1;d-=2)for(int i=0;i<=last78;i++)if(state[i]&&state[i]->depth==d){
  State77 *s=state[i];for(int j=0;j<s->used;j++){
   Answer a=s->edge[j];
   if(a.type==GAP){openNow80[i]++;work[todo[i][j].key].count++;}
   if(a.type==CHILD&&openNow80[a.ref])openNow80[i]++;
  }
 }
 for(int i=0;i<=last78;i++)if(state[i]&&openNow80[i]==1&&gaps78[i]==1){
  for(int j=0;j<state[i]->used;j++)if(state[i]->edge[j].type==GAP)saves80[todo[i][j].key]++;
 }
 for(int i=1;i<=amount;i++){work[i].ai=NONE;alt79[i]=NONE;if(postponed80[i]&&work[i].count&&saves80[i])list78[number78++]=i;}
 FILE *f=openfile(BASE79 "_gaps_ai.csv","r");char buf[512];CHECK(fgets(buf,sizeof buf,f));
 for(int j=0;j<ntasks;j++){
  int i,l,c,d;char m[6];CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5);
  CHECK(i==tasks[j].k&&l==work[i].ply&&c==33);
  work[i].ai=pt77(m);work[i].aid=d;CHECK(work[i].ai<N&&free_at(&work[i].b,work[i].ai));
 }
 CHECK(fgetc(f)==EOF);done(f);
 for(int i=0;i<=last78;i++)if(state[i]&&gaps78[i]){
  State77 *s=state[i];for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   Gap77 g=todo[i][j];int m=s->def;
   if(m<N&&m!=s->edge[j].w)alt79[g.key]=rot[g.t][m];
  }
 }
 int room=size79()*3/100;printf("single-gap retries %d allowance %d\n",number78,room);
 DWORD t0=GetTickCount();vcf_limit=1200;pool(12,solveGaps);
 for(int j=0;j<number78;j++){
  int i=list78[j];if(!solution[i])continue;
  squeeze80(solution[i]);bestTotal[i]=0;score79[i]=scoreNode(solution[i],&bestTotal[i]);
 }
 qsort(list78,number78,sizeof(int),rank79);
 f=openfile(BASE79 "_close_selection.csv","wb");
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
 CHECK(attached==count79);publish79(BASE79 "_close");
 printf("added=%d omitted_for_size=%d room=%d extra_groups=%d trials=%ld checks=%ld seconds=%.3f\n",attached,declined,room,nextid-last78-1,visited,white78,(GetTickCount()-t0)/1000.);return 0;
}