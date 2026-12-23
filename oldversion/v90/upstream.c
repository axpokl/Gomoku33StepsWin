#include "graph.h"
typedef struct {int p,w,t,d;} RefUp;
typedef struct {Board b;int node,cap,ply,old,blocked,n;RefUp ref[512];int m,d,kind,us,tree,work;} Up;
static Up u[32];static int un;
static U *patched,*explicitEdge;
static void inputUp(void){
 char line[65536],*v[24];FILE *f=openfile(D90 "variant/pending.csv","r");CHECK(fgets(line,sizeof line,f));
 patched=calloc((size_t)p89*N,1);explicitEdge=calloc((size_t)p89*N,1);CHECK(patched&&explicitEdge);
 FILE *patch=openfile(D90 "variant/replacements.csv","r");CHECK(fgets(line,sizeof line,patch));
 while(fgets(line,sizeof line,patch)){CHECK(split89(line,v)==9);int i=atoi(v[0])?extMap[atoi(v[1])]-1:atoi(v[1]);int w=point(v[2]);patched[(size_t)i*N+w]=1;}done(patch);
 FILE *old=openfile(SRC89 "wl_v87_reselected.csv","r");CHECK(fgets(line,sizeof line,old));
 for(int i=0;i<BASE_COUNT;i++){CHECK(fgets(line,sizeof line,old)&&split89(line,v)==13);const char *s=v[12];while(*s){int w=token76(&s);explicitEdge[(size_t)i*N+w]=1;char *p=strchr(s,' ');if(!p)break;s=p+1;}}done(old);
 int target[32],num=0;
 while(fgets(line,sizeof line,f)){CHECK(split89(line,v)==8);int node=atoi(v[2]);CHECK(node>=1&&node<=n89&&num<32);target[num++]=node;}
 done(f);
 for(int z=0;z<num;z++){
  GraphNode *n=nodes89+target[z];GraphParent *p=parents89+n->sample;
  if(patched[(size_t)n->sample*N+n->w])continue;
  Board b=p->board;put(&b,1,n->w);int t;b=canonical(b,&t);int j;
  for(j=0;j<un;j++)if(same(&u[j].b,&b))break;
  if(j==un){CHECK(un<32);Up *a=u+un++;a->b=b;a->node=target[z];a->cap=n->required;a->ply=p->ply+1;a->old=rot[t][n->b];}
 }
 for(int i=0;i<un;i++){
  Up *a=u+i;
  for(int w=0;w<N;w++)if(has(&a->b,1,w)){
   Board pre=a->b;pre.a[1][w>>6]^=(Q)1<<(w&63);int t;Board can=canonical(pre,&t);int k=findNode(can,0);if(!k)continue;GraphNode *n=nodes89+k;
   if(n->need&&(!n->kind||n->us>100000)&&!n->terminal)a->blocked=1;
   if(!n->parent)continue;int pi=n->parent-1;GraphParent *p=parents89+pi;
   for(int s=0;s<8;s++){
    Board x=turn(&pre,s);if(!same(&x,&p->board))continue;
    int v=rot[s][w];CHECK(p->limit[v]);if(rot[inv[s]][p->move[v]]!=a->old)continue;
    int seen=0;for(int j=0;j<a->n;j++)if(a->ref[j].p==pi&&a->ref[j].w==v)seen=1;if(seen)continue;
    if(patched[(size_t)pi*N+v]||explicitEdge[(size_t)pi*N+v])a->blocked=1;
    CHECK(a->n<512);a->ref[a->n++]=(RefUp){pi,v,s,p->limit[v]};if(p->limit[v]<a->cap)a->cap=p->limit[v];
   }
  }
  printf("up node=%d refs=%d cap=%d blocked=%d ply=%d\n",a->node,a->n,a->cap,a->blocked,a->ply);
 }
}
static unsigned __stdcall solveUp(void *arg){
 int id=(int)(intptr_t)arg;char file[128];sprintf(file,D90 "upstream_%02d.proof",id);FILE *f=openfile(file,"wb");
 Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=un)break;Up *a=u+i;if(a->blocked||!a->n)continue;
  Option opt[N];int size=choices(&a->b,opt,N);U tried[N]={0};
  for(int j=0;j<size+N;j++){
   int m=j<size?opt[j].m:j-size;if(tried[m]||!free_at(&a->b,m)||m==a->old)continue;tried[m]=1;
   Board b=a->b;put(&b,0,m);long long start=ticks();q->deadline=start+hz/10-hz/1000;
   int d=prove(q,&b,a->ply+1,a->cap,32000,NULL);if(!d||micro90(start)>100000)continue;
   int kind=d==a->ply+1?1:q->vct?3:2,tree=kind==1?1:1+tree90(&q->tr,q->tr.last);int us=(int)micro90(start);if(us>100000)continue;
   a->m=m;a->d=d;a->kind=kind;a->us=us;a->tree=tree;a->work=q->used;
   if(kind>1){int k=i+1;CHECK(fwrite(&k,4,1,f)==1);encode83(f,&q->tr,q->tr.last);}
   printf("up node=%d solved move=%s d=%d us=%d\n",a->node,coord[m],d,us);break;
  }
  if(!a->d)printf("up node=%d no fast alternative\n",a->node);
 }
 release(q);int zero=0;CHECK(fwrite(&zero,4,1,f)==1);done(f);return 0;
}
int main(void){
 setbuf(stdout,NULL);graph89();getPrevious();inputUp();
 vcf_limit=5000;if(un)pool90(smaller(un,16),solveUp);
 FILE *f=openfile(D90 "upstream_candidates.csv","wb");fputs("node,layer,parent,white,old_black,new_black,old_limit,total,kind,us,tree,work\n",f);
 for(int i=0;i<un;i++)if(u[i].d){Up *a=u+i;
  for(int j=0;j<a->n;j++){RefUp *r=a->ref+j;GraphParent *p=parents89+r->p;
   fprintf(f,"%d,%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%d\n",a->node,r->p>=BASE_COUNT,p->number,coord[r->w],coord[p->move[r->w]],coord[rot[r->t][a->m]],r->d,a->d,a->kind,a->us,a->tree,a->work);}
 }
 done(f);return 0;
}