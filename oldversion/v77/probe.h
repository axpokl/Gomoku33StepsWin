/* Compare candidate defaults on the real, as yet uncovered defenses.
   No existing proved edge or child strategy is replaced. */
typedef struct {int n,before,best,move,filled,extra;} Stats77;
static Stats77 stats77[MAXID];
static int awaiting77[MAXID],nhard;
static unsigned __stdcall probe77(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int r=InterlockedIncrement(&cur);if(r>=nhard)break;
  int i=awaiting77[r];State77 *s=state[i];Stats77 *h=stats77+i;
  int ply=s->depth+2,cap=s->limit,def=s->def;
  int freq[N]={0},seen[N]={0},moves[N],nm=0;
  if(def<N)moves[nm++]=def;
  for(int j=0;j<s->used;j++)if(s->edge[j].b<N)freq[s->edge[j].b]++;
  for(int j=0;j<5;j++){
   int z=0;for(int k=1;k<N;k++)if(freq[k]>freq[z])z=k;
   if(!freq[z])break;
   moves[nm++]=z;freq[z]=0;
  }
  Option v[N];int n=choices(&s->board,v,20);
  for(int j=0;j<n;j++)moves[nm++]=v[j].m;
  int successfulMoves[N],ns=0;
  int on=NONE;
  if(prove(q,&s->board,ply-1,cap,80000,&on))moves[nm++]=on;
  h->move=NONE;
  for(int z=0;z<nm;z++){
   int m=moves[z];if(seen[m]++)continue;
   h->n++;
   int d=use_move(q,s->board,ply-1,cap,m,42000);if(!d)continue;
   int cover=0;
   for(int j=0;j<s->used;j++){
    Answer a=s->edge[j];if(a.type!=GAP||a.w==m||d>a.limit||d>binding(i,a.w,m))continue;
    Board b=s->board;put(&b,1,a.w);put(&b,0,m);
    if(replay_win(&q->tr,&b,1,q->vct,d-ply))cover++;
   }
   if(cover>0)successfulMoves[ns++]=m;
   if(cover>h->best){h->best=cover;h->move=m;}
  }
  /* First retain the best common reply, then exceptions only for
     still uncovered actual white moves. */
  if(h->best)for(int z=-1;z<ns;z++){
   int m=z<0?h->move:successfulMoves[z];if(z>=0&&m==h->move)continue;
   int d=use_move(q,s->board,ply-1,cap,m,42000);CHECK(d);
   int k=-1;
   for(int j=0;j<s->used;j++){
    Answer *a=s->edge+j;if(a->type!=GAP||a->w==m||d>a->limit||d>binding(i,a->w,m))continue;
    Board b=s->board;put(&b,1,a->w);put(&b,0,m);
    if(!replay_win(&q->tr,&b,1,q->vct,d-ply))continue;
    a->b=m;a->limit=smaller(a->limit,binding(i,a->w,m));
    if(d==ply)a->type=DONE5;
    else{if(k<0)k=pack77(s,q,d);a->type=CERT;a->ref=k;}
    if(z<0)h->filled++;else h->extra++;
   }
   if(z<0)CHECK(h->filled==h->best);
   if(z<0&&h->filled>s->used-h->before)s->def=m;
  }
 }
 release(q);return 0;
}
static void hard77(void){
 for(int i=0;i<first75;i++)if(state[i]){
  State77 *s=state[i];int n=0;
  for(int j=0;j<s->used;j++)n+=s->edge[j].type==GAP;
  if(n>=60){stats77[i].before=n;awaiting77[nhard++]=i;}
 }
 pool(12,probe77);
 int saved=0;FILE *f=openfile(V77 "_hard.csv","wb");
 fputs("parent_id,ply,cap,before,candidates,best_stored,by_best,by_exceptions,after\n",f);
 for(int j=0;j<nhard;j++){
  int i=awaiting77[j];Stats77 h=stats77[i];saved+=h.filled+h.extra;
  fprintf(f,"%d,%d,%d,%d,%d,%s,%d,%d,%d\n",i,state[i]->depth,state[i]->limit,h.before,h.n,h.move<N?coord[h.move]:"",h.filled,h.extra,h.before-h.filled-h.extra);
 }
 done(f);printf("large groups=%d additional=%d\n",nhard,saved);
}
