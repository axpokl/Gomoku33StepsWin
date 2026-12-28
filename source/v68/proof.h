/* Proofs are position-bound. No search values are evidence. A white
   node is a count byte and (move, black node) pairs. Black nodes
   specify one move followed by the resulting white node. */
typedef struct {U *p;int n,cap,at;} Packet;
static Packet *packets;
static int build_proofs,verify_proofs;
static void append(Packet *p,int x){
 if(p->n==p->cap){
  p->cap=p->cap?2*p->cap:128;CHECK(p->cap<=1<<26);
  p->p=realloc(p->p,p->cap);CHECK(p->p);
 }
 CHECK(x>=0&&x<=255);p->p[p->n++]=(U)x;
}
static void encode(Packet *p,Trace *t,int head){
 int count=0;for(int k=head;k;k=t->v[k].next)count++;
 append(p,count);
 for(int k=head;k;k=t->v[k].next){
  Step w=t->v[k];CHECK(w.child);Step b=t->v[w.child];
  CHECK(!b.next&&b.move<N);
  append(p,w.move);append(p,b.move);encode(p,t,b.child);
 }
}
static int take(Packet *p){CHECK(p->at<p->n);return p->p[p->at++];}
static int decode(Packet *p,Trace *t,int left,int root){
 int n=take(p),head=0;U seen[256]={0};
 CHECK(n<=N+1&&(!n||left>=2));
 while(n--){
  int w=take(p),b=take(p);
  CHECK((w<N||(root&&w==NONE))&&!seen[w]&&b<N);seen[w]=1;
  int child=decode(p,t,left-2,0);
  int black_move=link_step(t,b,child,0);
  head=link_step(t,w,black_move,head);
 }
 return head;
}
static void bundle(int reading){
 FILE *f=file(SAME,EXT ".proof",reading?"rb":"wb");
 unsigned head[2]={0x38364356u,(unsigned)job_count},pair[2];
 if(reading){CHECK(fread(pair,sizeof pair,1,f)==1&&!memcmp(pair,head,sizeof head));}
 else CHECK(fwrite(head,sizeof head,1,f)==1);
 for(int j=0;j<job_count;j++){
  Work w=jobs[j];Cache *c=cache+w.key;Packet *p=packets+j;Result r=c->result;
  CHECK(queue[j]==w.key&&(c->ply&1));
  unsigned row[6]={w.id,db[w.key].raw,c->ply,r.status,r.depth,p->n};
  if(reading){
   unsigned meta[6];Board pos;
   CHECK(fread(meta,sizeof meta,1,f)==1&&!memcmp(row,meta,5*sizeof(unsigned)));
   CHECK(fread(&pos,sizeof pos,1,f)==1&&same(&pos,&c->b));
   CHECK(meta[5]<=1<<26);p->n=meta[5];
   if(p->n){p->p=malloc(p->n);CHECK(p->p&&fread(p->p,1,p->n,f)==(size_t)p->n);}
  }else{
   CHECK(fwrite(row,sizeof row,1,f)==1&&fwrite(&c->b,sizeof c->b,1,f)==1);
   if(p->n)CHECK(fwrite(p->p,1,p->n,f)==(size_t)p->n);
  }
  CHECK((r.status==THREAT||r.status==FORCE)==(p->n!=0));
 }
 if(reading)CHECK(fgetc(f)==EOF);
 done(f);
}
static void verify_packet(Search *q,Cache *c,Packet *p){
 Result r=c->result;
 setup(q,&c->b);CHECK(!q->len[30]);
 if(r.status==FIVE){CHECK(q->len[5]&&!r.depth);return;}
 CHECK(!q->len[5]);
 if(!won(r)){CHECK(!r.depth);return;}
 CHECK(r.depth>=2&&r.depth<=33&&!(r.depth&1));
 q->tr.active=1;
 q->tr.last=decode(p,&q->tr,r.depth,1);
 CHECK(p->at==p->n&&replay_win(&q->tr,&c->b,1,r.status==THREAT,r.depth));
}
/* Extend only unresolved or over-horizon searches. Keep the shortest
   valid witness. 'work' includes every attempted search. */
static Result build_packet(Search *q,Cache *c,Packet *p){
 int limits[]={20000,200000,2000000,8000000};
 Result best={UNSET,0,0};unsigned total=0;
 q->tr.active=1;
 for(int k=0;k<4;k++){
  Result r=evaluate_leaf(q,&c->b,c->ply,vcf_limit,limits[k]);
  total+=r.work;
  if(!won(best)||(won(r)&&r.depth<best.depth)){
   best=r;p->n=0;
   if(r.status==THREAT||r.status==FORCE)encode(p,&q->tr,q->tr.last);
  }
  if((won(best)&&c->ply+best.depth<=33)||r.status==UNKNOWN||r.status==REFUTED)break;
 }
 best.work=total;return best;
}
