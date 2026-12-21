#include "core.h"
typedef struct Branch78 Branch78;
struct Branch78 { State77 s; Branch78 *child[N]; int nid,height,nodes; };
typedef struct {Search *q,*nil[5];int left,tried,scanned,calls78;} Thread78;
static int phase,prior_max,limit78[MAXTASK],chosen78[MAXTASK],list78[MAXTASK],number78;
static Branch78 *solution[MAXTASK];
static volatile LONG completed,visited,calls78,white78;
static void discard78(Branch78 *b){
 if(!b)return;
 State77 *s=&b->s;
 for(int j=0;j<s->used;j++)if(b->child[j])discard78(b->child[j]);
 for(int j=0;j<s->nt;j++)free(s->pkt[j].p);
 free(s->pkt);free(s->edge);free(b);
}
static int tactical78(Thread78 *c,Search *q,Board b,int ply,int cap,int hint,int *move,int scale){
 int m=NONE,nd=prove(q,&b,ply,cap,scale,&m);c->calls78++;
 if(!nd&&hint<N&&free_at(&b,hint)){m=hint;nd=use_move(q,b,ply,cap,m,scale);c->calls78++;}
 if(!nd){
  Option v[N];int n=choices(&b,v,cap-ply<=11?16:9);
  for(int k=0;k<n&&!nd;k++){
   m=v[k].m;if(m==hint)continue;
   nd=use_move(q,b,ply,cap,m,scale/4);c->calls78++;
  }
 }
 *move=m;return nd;
}
/* b has just received the selected black move. The pass supplies only a
   proposed plan. Every actual white placement must independently pass. */
static Branch78 *attempt78(Thread78 *c,Board b,int depth,int cap,int remaining){
 if(!remaining||depth+2>cap||c->left<=0)return NULL;
 c->tried++;c->left--;
 Search *q=c->q,*nil=c->nil[remaining];
 int def=NONE,scale=cap-depth<=12?18000:cap-depth<=16?4200:900;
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
  if(remaining<=1||depth+4>cap||!c->left)goto fail;
  Option opts[N];int count=choices(&z,opts,remaining==2?7:5);
  for(int k=-1;k<count&&c->left;k++){
   m=k<0?def:opts[k].m;
   if(m>=N||m==w||(k>=0&&m==def))continue;
   Board y=z;put(&y,0,m);
   if(five(&y,0,m)){a->type=DONE5;a->b=m;break;}
   Branch78 *sub=attempt78(c,y,depth+2,cap,remaining-1);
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
static unsigned __stdcall worker78(void *arg){
 (void)arg;Thread78 c={0};c.q=workspace();
 for(int k=1;k<=phase;k++)c.nil[k]=workspace();
 for(;;){
  int pos=InterlockedIncrement(&cur);if(pos>=number78)break;
  int id=list78[pos];Task77 *p=work+id;
  int ply=p->ply,cap=p->cap,remain=cap-ply;
  c.left=phase==2?(remain<=11?5:2):phase==3?16:36;
  Option opts[N];int count=choices(&p->b,opts,6);U seen[N]={0};
  int ontime=p->aid>0&&p->aid<=cap;
  for(int k=-2;k<count&&c.left;k++){
   int m=k==-2?p->ai:k==-1?p->first:opts[k].m;
   if(m>=N||seen[m]++||!free_at(&p->b,m))continue;
   if(k==-2&&!ontime&&p->aid>0)continue;
   Board z=p->b;put(&z,0,m);if(five(&z,0,m))continue;
   if(phase==2&&p->ai==m){
    int d=prove(c.q,&z,ply+1,cap,remain<=13?40000:2000,NULL);
    if(d){
     p->solved=d;chosen78[id]=m;p->pack.mode=c.q->vct;p->pack.d=d;
     encode77(&p->pack,&c.q->tr,c.q->tr.last);InterlockedIncrement(&successful);break;
    }
   }
   Branch78 *ok=attempt78(&c,z,ply+1,cap,phase-1);
   if(ok){solution[id]=ok;chosen78[id]=m;InterlockedIncrement(&successful);break;}
   if(phase>=3&&ontime&&remain>=15)break;
  }
  if(InterlockedIncrement(&completed)%1000==0)printf("tested %ld success %ld\n",completed,successful);
 }
 InterlockedExchangeAdd(&visited,c.tried);InterlockedExchangeAdd(&white78,c.scanned);InterlockedExchangeAdd(&calls78,c.calls78);
 for(int k=1;k<=phase;k++)release(c.nil[k]);
 release(c.q);return 0;
}
static int nextid;
static int assign78(Branch78 *node){
 if(node->nid)return node->nid;
 int i=nextid++;CHECK(i<MAXID&&!state[i]);node->nid=i;
 State77 *s=state[i]=&node->s;
 for(int j=0;j<s->used;j++)if(node->child[j])s->edge[j].ref=assign78(node->child[j]);
 return i;
}
static void read78(void){
 base78();
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];for(int j=0;j<s->nt;j++)free(s->pkt[j].p);
  free(s->pkt);free(s->edge);free(s);state[i]=NULL;
 }
 char file[128];snprintf(file,sizeof file,V78 "_r%d.proof",phase-1);load77(file);
 for(int i=0;i<MAXID;i++)if(state[i])prior_max=i;
 nextid=prior_max+1;
 FILE *f=openfile(V78 "_ai.csv","r");char buf[256];CHECK(fgets(buf,sizeof buf,f));
 int hints=0;
 while(fgets(buf,sizeof buf,f)){
  int i,l,c,d;char m[6];CHECK(sscanf(buf,"%d,%d,%d,%5[^,],%*[^,],%d",&i,&l,&c,m,&d)==5&&i>0&&i<=amount);
  Task77 *p=work+i;CHECK(l==p->ply&&c==p->cap&&focus78(i)&&p->ai==NONE);p->ai=pt77(m);p->aid=d;
  CHECK(p->ai<N&&free_at(&p->b,p->ai));hints++;
 }
 done(f);CHECK(hints==10795);
 for(int i=0;i<=prior_max;i++)if(state[i]){
  State77 *s=state[i];
  for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP){
   CHECK(todo[i]);Gap77 g=todo[i][j];CHECK(g.key>0);
   Task77 *p=work+g.key;CHECK(p->cap==s->edge[j].limit);
   if(p->selected)continue;
   int n=p->cap-p->ply,on=p->aid&&p->aid<=p->cap;
   int take=phase==2?(focus78(g.key)||n<=9):phase==3?(n<=11||(on&&n<=17)||(p->hard<=2&&on)):(on&&(n<=19||p->hard<=2));
   if(!take)continue;
   p->selected=1;list78[number78++]=g.key;
  }
 }
}
static void commit78(void){
 int added=0,skip=0,miss=0,by[5]={0};char file[128];
 snprintf(file,sizeof file,V78 "_r%d_changes.csv",phase);FILE *f=openfile(file,"wb");
 fputs("parent,white_stored,old_move,new_move,cap,task,height,child_id\n",f);
 for(int i=0;i<=prior_max;i++)if(state[i]){
  State77 *s=state[i];
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP)continue;
   miss++;
   Gap77 g=todo[i][j];Task77 *p=work+g.key;Branch78 *node=solution[g.key];
   if(!node&&!p->solved)continue;
   int m=rot[inv[g.t]][chosen78[g.key]],cap=smaller(binding(i,a->w,m),a->limit);
   if((node&&cap<p->cap)||p->solved>cap){skip++;continue;}
   if(node&&!node->nid&&nextid+node->nodes>MAXID){skip++;continue;}
   int oldm=a->b;a->b=m;a->limit=cap;
   if(node){a->ref=assign78(node);a->type=CHILD;a->tr=g.t;}
   else{
    CHECK(s->nt<N);a->type=CERT;a->ref=s->nt++;
    Bytes *x=s->pkt+a->ref;x->d=p->pack.d;x->mode=p->pack.mode;p->pack.at=0;
    transform77(x,&p->pack,inv[g.t]);CHECK(p->pack.at==p->pack.n);
   }
   int height=node?node->height:0;by[height]++;added++;
   fprintf(f,"%d,%s,%s,%s,%d,%d,%d,%d\n",i,coord[a->w],coord[oldm],coord[m],cap,g.key,height,node?node->nid:-1);
  }
 }
 done(f);snprintf(file,sizeof file,V78 "_r%d.proof",phase);save77(file);
 printf("round=%d pending %d -> %d, closed edges=%d, added groups=%d, skipped=%d, heights %d %d %d %d\n",phase,miss,miss-added,added,nextid-prior_max-1,skip,by[0],by[1],by[2],by[3]);
}
int main(int argc,char **argv){
 CHECK(argc==2);phase=atoi(argv[1]);CHECK(phase>=2&&phase<=4);
 read78();vcf_limit=512;
 DWORD start=GetTickCount();printf("round %d tasks %d\n",phase,number78);
 pool(12,worker78);commit78();
 printf("positions %ld checked_white %ld tactical_calls %ld seconds %.2f\n",visited,white78,calls78,(GetTickCount()-start)/1000.);
 return 0;
}

