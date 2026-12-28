#include "timed.h"
static int tree88(Trace *tr,int k){
 int n=0;for(;k;k=tr->v[k].next)n+=1+tree88(tr,tr->v[k].child);return n;
}

static void reload88(int replay){
 read88();FILE *f=openfile(D "leaves.csv","r");char line[512];CHECK(fgets(line,sizeof line,f));long long sum=0,nodes=0,proof=0;int err=0,missing=0,slow=0,alias=0,max=0,idx=0;
 for(int k=1;k<=COUNT83;k++)if(leaf[k].cap<rows83[k-1].cap)alias++;
 for(int k=COUNT83+1;k<=count;k++){
  Leaf *a=leaf+k;int id,i,w,m,t,p,c,o;
  CHECK(fgets(line,sizeof line,f)&&sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%lld,%d,%d",&id,&i,&w,&m,&t,&p,&c,&o,&a->kind,&a->won,&a->tree,&a->us,&a->work,&a->timeout)==14);
  CHECK(id==k&&a->parent==i&&a->w==w&&a->m==m&&a->t==t&&a->ply==p&&a->cap==c&&a->occ==o);
  if(!a->won){CHECK(!a->tree&&!a->kind);missing++;err+=a->occ;slow+=a->timeout;}
  else{CHECK(a->won<=c&&a->won>=p&&a->won%2&&a->tree>0&&a->us<=1000000);
   if(a->kind==1)CHECK(a->won==p&&a->tree==1&&five(&a->b,0,rot[t][m]));else CHECK(a->won>p&&(a->kind==2||a->kind==3));}
  sum+=a->us;nodes+=a->work;proof+=a->tree;if(a->us>max){max=a->us;idx=k;}
 }
 CHECK(!fgets(line,sizeof line,f));done(f);
 printf("missing=%d edges=%d timeout=%d tighterOld=%d us=%lld max=%d at=%d search=%lld proof=%lld\n",missing,err,slow,alias,sum,max,idx,nodes,proof);
 if(!replay)return;
 f=openfile(D "leaves.proof","rb");U *seen=calloc(count+1,1);Trace q={0};q.active=1;int k;
 while(1){CHECK(fread(&k,4,1,f)==1);if(!k)break;CHECK(k>COUNT83&&k<=count&&!seen[k]++);Leaf *a=leaf+k;
  CHECK(a->kind>=2);q.n=0;q.last=decode83(f,&q,a->won-a->ply,1);CHECK(1+tree88(&q,q.last)==a->tree&&replay_win(&q,&a->b,1,a->kind-2,a->won-a->ply));}
 CHECK(fgetc(f)==EOF&&!ferror(f));done(f);for(k=COUNT83+1;k<=count;k++)CHECK(seen[k]==(leaf[k].kind>=2));free(seen);free(q.v);puts("leaf replay ok");
}

typedef struct {int k;U t;} Link88;
typedef struct {Board b;int next,i,w,t,ply,cap,m,d,lock,how,spent,prior,prev;} Task;
typedef struct {int id; Link88 links[N];int def,d;} Parent;
static Task *tasks88;static Parent *pars;static int nn,np,na,fixed88,clash;
static void build88(int check){
 reload88(check);memset(heads,0,sizeof heads);
 for(int id=COUNT83+1;id<=count;id++)if(!leaf[id].won)np++;
 pars=calloc(np+1,sizeof(Parent));CHECK(pars);np=0;
 for(int id=COUNT83+1;id<=count;id++)if(!leaf[id].won){pars[++np].id=id;na+=N-leaf[id].ply;}
 tasks88=calloc(na+1,sizeof(Task));CHECK(tasks88);
 for(int i=1;i<=np;i++){
  Parent *p=pars+i;Leaf *a=leaf+p->id;
  for(int w=0;w<N;w++)if(free_at(&a->b,w)){
   Board z=a->b,v;put(&z,1,w);CHECK(!five(&z,1,w));int t=canonical84(z,&v),h=hash84(v),k=heads[h];
   while(k&&!same(&tasks88[k].b,&v))k=tasks88[k].next;
   if(!k){k=++nn;tasks88[k]=(Task){v,heads[h],i,w,t,a->ply+1,a->cap,NONE,0,0,0,0,NONE,NONE};heads[h]=k;}
   Task *r=tasks88+k;r->cap=smaller(a->cap,r->cap);p->links[w]=(Link88){k,t};
  }
 }
 for(int i=0;i<COUNT83;i++)for(int w=0;w<N;w++)if(bound88[i][w]){
  Board z=rows83[i].b,v;put(&z,1,w);int t=canonical84(z,&v),k=heads[hash84(v)];
  while(k&&!same(&tasks88[k].b,&v))k=tasks88[k].next;
  if(k){
   Task *r=tasks88+k;int m=rot[t][mv88[i][w]];
   if(r->lock&&r->m!=m){int j;for(j=0;j<8;j++){Board u=turn(&z,j);if(same(&v,&u)&&rot[j][mv88[i][w]]==r->m)break;}CHECK(j<8);m=r->m;}
   if(!r->lock)fixed88++;
   r->lock=1;r->m=r->prior=m;
   if(bound88[i][w]<=r->cap&&(!r->d||r->d>bound88[i][w])){r->d=bound88[i][w];r->how=1;r->prev=i*N+w;}
  }
 }
 printf("expand=%d white=%d tasks=%d fixed=%d\n",np,na,nn,fixed88);
}
static FILE *out88;
static void save88(int k,Trace *q){
 EnterCriticalSection(&lock83);CHECK(fwrite(&k,4,1,out88)==1);encode83(out88,q,q->last);LeaveCriticalSection(&lock83);
}
static int after88(Task *a,int m,int d,int kind,Trace *tr,int t){
 Board b=a->b;put(&b,0,m);if(t)b=turn(&b,inv[t]);return replay_win(tr,&b,1,kind,d-a->ply-1);
}
static volatile LONG solved;
static unsigned __stdcall local88(void *arg){
 Search *q=workspace(),*z=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur)+1;if(i>np)break;
  Parent *p=pars+i;Leaf *a=leaf+p->id;int def=NONE,ds=prove(q,&a->b,a->ply+1,a->cap,28000,&def),saved=0;p->def=def;p->d=ds;
  for(int w=0;w<N;w++){
   int k=p->links[w].k;if(!k)continue;Task *r=tasks88+k;
   if(r->i!=i||r->w!=w)continue;
   if(r->d){InterlockedIncrement(&solved);continue;}
   int dm=ds&&w!=def?rot[r->t][def]:NONE;
   if(!r->lock&&dm!=NONE)r->prior=dm;
   if(dm!=NONE&&(!r->lock||r->m==dm)&&ds<=r->cap&&after88(r,dm,ds,q->vct,&q->tr,r->t)){
    if(!saved){save88(-i,&q->tr);saved=1;}r->m=dm;r->d=ds;r->how=2+q->vct;
   }else{
    int m=r->prior,d=0;
    if(m<N)d=use_move(z,r->b,r->ply,r->cap,m,1200);
    if(!d&&!r->lock)d=prove(z,&r->b,r->ply,r->cap,1300,&m);
    if(d){r->m=m;r->d=d;r->how=4+z->vct;CHECK(after88(r,m,d,z->vct,&z->tr,0));save88(k,&z->tr);}
   }
   if(r->d)InterlockedIncrement(&solved);
  }
  if(!(InterlockedIncrement(&finished)%2000))printf("parents %ld success %ld\n",finished,solved);
 }
 release(q);release(z);return 0;
}
static void runlocal(void){
 InitializeCriticalSection(&lock83);out88=openfile(D "extra.proof","wb");vcf_limit=1200;pool(16,local88);int end=0;CHECK(fwrite(&end,4,1,out88)==1);done(out88);
 FILE *f=openfile(D "extra.csv","wb");fputs("key,move,total,method,hint\n",f);
 for(int k=1;k<=nn;k++){Task *r=tasks88+k;fprintf(f,"%d,%d,%d,%d,%d\n",k,r->m,r->d,r->how,r->prior);}
 done(f);printf("local=%ld left=%ld\n",solved,nn-solved);
}
