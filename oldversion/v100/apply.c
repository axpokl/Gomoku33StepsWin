#define LIB96
#include "search.c"
#define EXTRA 1130000
typedef struct {int m,d,k,us,tree,source,tid,dest,ok,old;} Offer;
static Offer offer[600000];
static int live[G],was[G],mx96[G],chosen[G],jobnext[600000],firstjob[G],nbranch;
static int plys96(int i){return i>=EXTRA?layer96(tasks[chosen[i]].j):layer96(i);}
static void proof96(FILE *f,Trace *tr,Board b,int id,int w,int d,int k,int us,int tree){
 int ply=stones(b);CHECK(k>=1&&k<=3&&d%2==1&&d<=33&&d>=ply&&us>=0&&us<=100000);
 if(k==1){CHECK(d==ply);return;}
 int j;CHECK(fread(&j,4,1,f)==1&&j==id&&get83(f)==w&&get83(f)==k&&get83(f)==d);
 tr->n=0;tr->last=decode83(f,tr,d-ply,1);CHECK(tree==1+tree_size(tr,tr->last)&&replay_win(tr,&b,1,k-2,d-ply));
}
static int stage97;static volatile LONG newrow=EXTRA-1;
static unsigned __stdcall replay96(void *arg){
 int h=(int)(intptr_t)arg;Trace tr={0};tr.active=1;
 for(int deep=stage97;deep==stage97;deep++){
  char path[128],line[512],*v[24];sprintf(path,DIR "%s_%02d.csv",deep?"deep":"search",h);FILE *f=openfile(path,"r");
  sprintf(path,DIR "%s_%02d.proof",deep?"deep":"search",h);FILE *pf=openfile(path,"rb");
  Answer branch[N]={{0}};int child=-1;
  while(fgets(line,sizeof line,f)){
   int n=fields76(line,v);int t=atoi(v[deep]);CHECK(t>=0&&t<ntask);Work96 a=tasks[t];int i=a.i,w=a.w;
   if(deep&&v[0][0]=='C'){
    int u=atoi(v[2]);CHECK(n==8&&(child<0||child==t)&&!branch[u].kind);child=t;
    branch[u]=(Answer){atoi(v[3]),atoi(v[4]),atoi(v[5]),0,atoi(v[7]),atoi(v[6]),0};continue;
   }
   int c=deep?2:10;Offer z={atoi(v[c]),atoi(v[c+1]),atoi(v[c+2]),atoi(v[c+3]),atoi(v[c+4]),deep,h,0,1,g[i].m[w]};
   if(!deep){
    CHECK(n==16&&atoi(v[1])==i&&atoi(v[2])==w&&atoi(v[3])==z.old&&atoi(v[4])==a.j);
    if(!z.d&&atoi(v[7])){
     z.m=atoi(v[8]);z.dest=atoi(v[7]);z.k=7;z.d=g[z.dest].mx;
     CHECK(g[z.dest].cost<a.weight&&layer96(z.dest)>=layer96(a.j));
    }
   }
   if(!z.d)continue;Board b=after(i,w,z.m);CHECK(!five(&b,1,w));
   if(z.k==7){
    Board key,key2;canonical84(b,&key);canonical84(g[z.dest].b,&key2);CHECK(same(&key,&key2));
   }else if(z.k==6){
    CHECK(child==t);int j=EXTRA+t;CHECK(j<G);z.dest=j;
    Vertex *p=g+j;p->active=1;p->b=b;p->ply=stones(b);chosen[j]=t;
    int mx=0;
    for(int u=0;u<N;u++)if(free_at(&b,u)){
     Answer x=branch[u];Board y=after(j,u,x.move);CHECK(!five(&y,1,u)&&!!five(&y,0,x.move)==(x.kind==1));
     p->m[u]=x.move;p->d[u]=x.total;p->kind[u]=x.kind;if(mx<x.total)mx=x.total;
    }
    U visited[N]={0};for(int u=0;u<N;u++)if(p->kind[u]>1){
      int cid;long pos=ftell(pf);CHECK(fread(&cid,4,1,pf)==1&&cid==t);int v0=get83(pf);CHECK(v0<N&&!visited[v0]++&&p->kind[v0]>1);CHECK(!fseek(pf,pos,SEEK_SET));
      Answer x=branch[v0];Board y=after(j,v0,x.move);proof96(pf,&tr,y,t,v0,x.total,x.kind,x.us,x.tree);
    }
    CHECK(mx==z.d);p->mx=mx;memset(branch,0,sizeof branch);child=-1;
   }else{CHECK(!!five(&b,0,z.m)==(z.k==1));proof96(pf,&tr,b,t,w,z.d,z.k,z.us,z.tree);}
   if(!offer[t].d||offer[t].k==7)offer[t]=z;
  }CHECK(child<0&&fgetc(pf)==EOF);done(f);done(pf);
 }
 free(tr.v);return 0;
}
/* Group the white-to-black positions by exact dihedral equivalence. */
static U probe[1<<24];static int seen96[600000],wanted96[600000],multi96[600000];
static unsigned sig(Board b){Q h=17;for(int a=0;a<2;a++)for(int k=0;k<4;k++)h=(h^b.a[a][k])*1099511628211ULL;return (h^(h>>32))&16777215;}
static U modified97[G];static void gate(void){
 for(int t=0;t<ntask;t++)if(offer[t].d){
  Work96 a=tasks[t];Board b=g[a.i].b,key;put(&b,1,a.w);canonical84(b,&key);
  Cell *p=audit_lookup(key,1);if(p->local==99)p->local=-t-1;
  int r=-p->local-1;wanted96[r]++;multi96[t]=r;
  for(int k=0;k<8;k++)probe[sig(turn(&b,k))]=1;
  Board ca,cb;canonical84(after(a.i,a.w,offer[t].m),&ca);canonical84(after(tasks[r].i,tasks[r].w,offer[r].m),&cb);
  if(!same(&ca,&cb))offer[r].ok=0;
  if(offer[t].k!=7){
   Cell *q=audit_lookup(ca,0);
   if(q&&q->listed&&q->listed-1!=a.j)offer[r].ok=0;
  }
 }
 for(int i=0;i<EXTRA;i++)if(g[i].active){
  for(int w=0;w<N;w++)if(g[i].d[w]){
   Board b=g[i].b;b.a[1][w/64]|=(Q)1<<(w%64);
   if(!probe[sig(b)])continue;Board key;canonical84(b,&key);Cell *p=audit_lookup(key,0);if(p&&p->local<0)seen96[-p->local-1]++;
  }
 }
 int accepted=0;
 for(int t=0;t<ntask;t++)if(offer[t].d){
  int r=multi96[t];if(seen96[r]!=wanted96[r]||!offer[r].ok)continue;
  Work96 a=tasks[t];Offer z=offer[t];int i=a.i,w=a.w;
  if(z.k==7&&wanted96[r]>1){
   if(offer[r].k!=7)continue;
   Board a1=g[i].b,a2=g[tasks[r].i].b,key;put(&a1,1,w);put(&a2,1,tasks[r].w);
   int t1=canonical84(a1,&key),t2=canonical84(a2,&key);z.m=rot[inv[t1]][rot[t2][offer[r].m]];z.dest=offer[r].dest;
   if(layer96(z.dest)<layer96(a.j)||g[z.dest].cost>=a.weight)continue;offer[t]=z;
  }
  if(z.k==6&&wanted96[r]>1&&offer[r].k==6)z.dest=offer[r].dest;
  modified97[i]=1;g[i].to[w]=z.dest;g[i].m[w]=z.m;g[i].d[w]=z.d;g[i].kind[w]=z.k;
  jobnext[t]=firstjob[i];firstjob[i]=t+1;accepted++;
 }
 printf("accepted before reachability %d\n",accepted);
}
static int trans96(int i,int w,int j){
 Board b=after(i,w,g[i].m[w]);for(int t=0;t<8;t++){Board z=turn(&b,t);if(same(&z,&g[j].b))return t;}CHECK(0);return -1;
}

typedef struct {int i,w,oldm,oldd,oldto,oldk,j,u,t;} Join96;
static Join96 join96[250000];static int joined,jhead[G],jnext[250000];
static void sync96(void){
 int reach[G/32+1]={0};reach[0]=1;
 memset(probe,0,sizeof probe);
 for(int d=1;d<=33;d+=2){
 int added=0;
 for(int i=EXTRA;i<G;i++)if(g[i].ply==d&&reach[i/32]&(1u<<(i%32)))for(int w=0;w<N;w++)if(g[i].d[w]){
  added=1;Board b=g[i].b,key;put(&b,1,w);canonical84(b,&key);Cell *c=audit_lookup(key,1);
  if(c->rap>0||g[-c->rap].d[c->local]>g[i].d[w]){c->rap=-i;c->local=w;}
  for(int t=0;t<8;t++)probe[sig(turn(&b,t))]=1;
 }
 if(added)for(int i=0;i<G;i++)if(g[i].ply==d&&reach[i/32]&(1u<<(i%32)))for(int w=0;w<N;w++)if(g[i].d[w]){
  Board b=g[i].b,key;put(&b,1,w);if(!probe[sig(b)])continue;
  int t=canonical84(b,&key);Cell *c=audit_lookup(key,0);if(!c||c->rap>=0)continue;
  int j=-c->rap,u=c->local;Board y=g[j].b,k;put(&y,1,u);int r=canonical84(y,&k);CHECK(same(&k,&key));int tr=compose[inv[r]][t];
  int m=rot[inv[tr]][g[j].m[u]];if(m==g[i].m[w])continue;
  Board source=after(j,u,g[j].m[u]);Board dest=after(i,w,m);dest=turn(&dest,tr);CHECK(same(&source,&dest));
  CHECK(++joined<250000);join96[joined]=(Join96){i,w,g[i].m[w],g[i].d[w],g[i].to[w],g[i].kind[w],j,u,tr};jnext[joined]=jhead[i];jhead[i]=joined;
  g[i].m[w]=m;g[i].d[w]=g[j].d[u];g[i].kind[w]=g[j].kind[u];if(g[i].to!=blank96)g[i].to[w]=0;
 }
 for(int i=0;i<G;i++)if(g[i].active&&g[i].ply==d&&(reach[i/32]&(1u<<(i%32)))){
  for(int w=0;w<N;w++){int j=g[i].to[w];if(j>0)reach[j/32]|=1u<<(j%32);}
 }
 }
 printf("aligned %d\n",joined);
}
static void export96(void){
 FILE *f=openfile(DIR "aligned.csv","wb");fputs("node,white,old_black,new_black,total,kind,source,source_white,transform,task,part\n",f);
 for(int h=1;h<=joined;h++){
  Join96 a=join96[h];int i=a.i,w=a.w,j=a.j;if(!live[i])continue;CHECK(live[j]);
  fprintf(f,"%d,%s,%s,%s,%d,%d,%d,%s,%d,%d,%d\n",i,coord[w],coord[a.oldm],coord[g[i].m[w]],g[i].d[w],g[i].kind[w],j,coord[a.u],a.t,chosen[j],offer[chosen[j]].tid);
 }done(f);
}
static void emit96(void){
 FILE *f=openfile(DIR "replace.csv","wb"),*p=openfile(DIR "parents.csv","wb"),*links=openfile(DIR "links.csv","wb"),*added=openfile(DIR "new.csv","wb"),*lost=openfile(DIR "removed.csv","wb");
 fputs("task,layer,parent,white,old_black,old_layer,old_id,new_black,total,kind,source,part,old_paths\n",f);
 fputs("node,old_max,new_max\n",p);fputs("node,white,black,target,transform,total\n",links);fputs("node,task,ply,black,white,default_black,edges\n",added);fputs("layer,id\n",lost);
 live[0]=1;int dead=0,plus=0,moves=0,prior=0,post=0;
 for(int d=1;d<=33;d+=2)for(int i=0;i<G;i++)if(live[i]&&g[i].ply==d){
  Vertex *a=g+i;int n=0;
  for(int w=0;w<N;w++)if(a->d[w]){
   CHECK(free_at(&a->b,w)&&a->m[w]!=w&&free_at(&a->b,a->m[w]));n++;
   int j=a->to[w];if(j>0){CHECK(g[j].active&&g[j].ply==d+2);live[j]=1;}
  }CHECK(n==N-d);
 }
 for(int d=33;d>=1;d-=2)for(int i=0;i<G;i++)if(live[i]&&g[i].ply==d){
  Vertex *a=g+i;int mx=0,freq[N]={0},def=0;
  for(int w=0;w<N;w++)if(a->d[w]){
   int j=a->to[w],m=a->m[w];freq[m]++;if(freq[m]>freq[def])def=m;
   if(j>0){
    CHECK(mx96[j]);a->d[w]=mx96[j];fprintf(links,"%d,%s,%s,%d,%d,%d\n",i,coord[w],coord[m],j,trans96(i,w,j),mx96[j]);
   }
   CHECK(a->d[w]<=33&&a->d[w]%2&&a->d[w]>=d+2);if(a->d[w]>mx)mx=a->d[w];
  }
  mx96[i]=mx;if(a->mx!=mx)fprintf(p,"%d,%d,%d\n",i,a->mx,mx);
  if(i>=EXTRA){
   plus++;fprintf(added,"%d,%d,%d,",i,chosen[i],d);board96(added,a->b);fprintf(added,",%s,",coord[def]);
   for(int w=0;w<N;w++)if(a->d[w])fprintf(added,"%s:%s:%d:%d ",coord[w],coord[a->m[w]],a->d[w],a->kind[w]);fputc(10,added);
  }
  for(int k=firstjob[i];k;k=jobnext[k-1]){
   Work96 b=tasks[k-1];Offer z=offer[k-1];moves++;
   fprintf(f,"%d,%d,%d,%s,%s,%d,%d,%s,%d,%d,%s,%d,%d\n",k-1,layer96(i),sub(i),coord[b.w],coord[z.old],layer96(b.j),sub(b.j),coord[z.m],a->d[b.w],z.k,z.source?"deep":"search",z.tid,b.weight);
  }
 }
 for(int i=0;i<G;i++)if(g[i].active){
  if(i<EXTRA&&!live[i]){dead++;fprintf(lost,"%d,%d\n",layer96(i),sub(i));}
  if(i<EXTRA)prior++;if(live[i])post++;
 }
 done(f);done(p);done(links);done(added);done(lost);printf("moves %d removed %d added %d old %d new %d root %d\n",moves,dead,plus,prior,post,mx96[0]);
}
static void apply96(void){
 load99();index96();CHECK(ntask<=G-EXTRA);for(stage97=0;stage97<=1;stage97++)workers96(replay96);printf("certificates verified\n");gate();sync96();emit96();export96();
}
#ifndef COUNT96
int main(void){apply96();return 0;}
#endif
