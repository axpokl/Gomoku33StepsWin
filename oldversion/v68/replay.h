/* Independent strategy replay. Never reads the attack generator, its
   defense masks, transposition table, Zobrist key, or database scores.
   A positive trace is a linked list of moves with subproofs. The NONE
   edge at the root is a default plan, checked against EVERY omitted
   actual white move, without ever passing on the board. */
typedef struct {int child,next; U move;} Step;
typedef struct {Step *v;int n,cap,active,last;} Trace;
static int link_step(Trace *tr,int move,int child,int next){
 if(!tr->active)return 0;
 if(++tr->n>=tr->cap){
  tr->cap=tr->cap?tr->cap*2:512;
  CHECK(tr->cap<=1<<26);
  tr->v=realloc(tr->v,(size_t)tr->cap*sizeof(Step));CHECK(tr->v);
 }
 tr->v[tr->n]=(Step){child,next,move};return tr->n;
}
typedef struct {U b[N];Trace *tr;int vct;} Replay;
static int check_black(Replay *,int,int);
static int check_child(Replay *b,int w,int child,int left){
 if(!child||left<2||b->b[w])return 0;
 b->b[w]=2;int ok=check_black(b,child,left-1);b->b[w]=0;return ok;
}
/* If b is the next black attack, individual empty neighbours n represent
   lines where playing b then n makes five. Three distinct neighbours
   suffice, because a single white stone can occupy at most one. */
typedef struct {U n,a[3];} Ends;
static void add_end(Ends *f,int v){
 for(int i=0;i<f->n;i++)if(f->a[i]==v)return;
 if(f->n<3)f->a[f->n++]=v;
}
static int check_white(Replay *p,int head,int left,int root_turn){
 int first=-1,many=0,danger=0;U counter[N]={0};Ends ends[N]={{0}};
 int fork[N],n=0;int reply[N+1]={0};
 for(int k=head;k;k=p->tr->v[k].next){
  Step s=p->tr->v[k];int w=s.move==NONE?N:s.move;
  if(w>N||reply[w]||!s.child||(w==N&&!root_turn))return 0;
  reply[w]=s.child;
 }
 /* Scan raw five-cell lines from scratch. Never depend on incremental
    counts or the order in which the search stored its proof edges. */
 for(int i=0;i<LINES;i++){
  int b=0,w=0,a[5],empty=0;
  for(int j=0;j<5;j++){
   int u=line5[i].cell[j];
   if(!p->b[u])a[empty++]=u;
   else if(p->b[u]==1)b++;else w++;
  }
  if(b==5)return 1;
  if(w==5)return 0;
  if(!b&&w==4)danger=1;
  if(!b&&w==3)counter[a[0]]=counter[a[1]]=1;
  if(!w&&b==4){
   if(first>=0&&first!=a[0])many=1;
   first=a[0];
  }
  if(!w&&b==3){
   for(int j=0;j<2;j++){
    int u=a[j],prev=ends[u].n;add_end(&ends[u],a[1-j]);
    if(prev==1&&ends[u].n==2)fork[n++]=u;
   }
  }
 }
 if(danger||left<2)return 0;
 if(many)return 1;
 if(first>=0)return check_child(p,first,reply[first],left);
 if(!p->vct||left<4||(!n&&!root_turn))return 0;
 for(int m=0;m<N;m++)if(!p->b[m]){
  if(reply[m]||reply[N]){
   if(!check_child(p,m,reply[m]?reply[m]:reply[N],left))return 0;
   continue;
  }
  /* No child was recorded. Require an immediate fork after this exact
     defense and rule out any white four before using that fork. */
  if(counter[m])return 0;
  int valid=0;
  for(int j=0;j<n&&!valid;j++){
   int x=fork[j];if(x==m)continue;
   Ends *e=&ends[x];int free_count=e->n;
   for(int k=0;k<e->n;k++)free_count-=e->a[k]==m;
   valid=free_count>=2;
  }
  if(!valid)return 0;
 }
 return 1;
}
/* Verify the actual new stone, not a surviving threat elsewhere.
   Check every direction independently of line5/after5. */
static int forcing(const Replay *b,int m){
 const int dx[4]={1,0,1,1},dy[4]={0,1,1,-1};
 for(int d=0;d<4;d++)for(int j=0;j<5;j++){
  int x=m%15-j*dx[d],y=m/15-j*dy[d];
  if(x<0||x+4*dx[d]>=15||y<0||y>=15||y+4*dy[d]<0||y+4*dy[d]>=15)continue;
  int first=y*15+x,step=dx[d]+15*dy[d],stones=0;
  for(int i=0;i<5;i++){
   int v=b->b[first+step*i];if(v==2){stones=-1;break;}
   stones+=v;
  }
  if(stones>=4)return 1;
  if(b->vct&&stones==3&&!b->b[first]&&x+5*dx[d]<15&&
     y+5*dy[d]>=0&&y+5*dy[d]<15&&!b->b[first+5*step])return 1;
 }
 return 0;
}
static int check_black(Replay *b,int head,int left){
 if(!head||left<1)return 0;
 Step s=b->tr->v[head];int m=s.move;
 if(m>=N||b->b[m]||s.next)return 0;
 b->b[m]=1;
 int ok=forcing(b,m)&&check_white(b,s.child,left-1,0);
 b->b[m]=0;return ok;
}
static int replay_win(Trace *tr,const Board *pos,int white_turn,int vct,int depth){
 Replay b={{0},tr,vct};
 for(int i=0;i<N;i++){
  if(has(pos,0,i))b.b[i]=1;
  if(has(pos,1,i))b.b[i]=2;
 }
 return white_turn?check_white(&b,tr->last,depth,1):check_black(&b,tr->last,depth);
}
