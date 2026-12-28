#define main oldmain
#include "../v109/vct.c"
#undef main
#define DEST "map/v110/"
#define R rows9
#define P Position9
static int oldn,ns,ti[1000000],ids10[1000000],src10[500000],fast[500000],num10[500000];
static unsigned (*tm)[N];
static Hash hh(Board b){
 Hash h={0};for(int c=0;c<2;c++)for(int j=0;j<4;j++){
 Q x=b.a[c][j];while(x){h=add(h,c,64*j+__builtin_ctzll(x));x&=x-1;}
 }return h;
}
static int orient(Board*a,Board*b){
 for(int t=0;t<8;t++){Board z=turn(a,t);if(same(&z,b))return t;}return -1;
}
static void plan10(){
 setbuf(stdout,NULL);init();init_lines();version9=108;load9();oldn=nr9;
 R=realloc(R,500000*sizeof(P));CHECK(R);memset(R+oldn,0,(500000-oldn)*sizeof(P));
 tm=calloc(oldn,sizeof(*tm));FILE*f=openfile(OUT9 "time108.bin","rb");CHECK(fread(tm,sizeof(*tm),oldn,f)==oldn);done(f);
 char line[256];f=openfile(DEST "retest.csv","rb");CHECK(fgets(line,256,f));int i,j,w,a,b,d;
 while(fgets(line,256,f)){CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d",&i,&j,&w,&a,&b,&d)==6&&R[i].id==j&&tm[i][w]==a&&d);if(b>a)tm[i][w]=b;}done(f);
 int thresholds[]={100,50,25,20,15,12,10},addn=0;
 f=openfile(DEST "targets.csv","wb");fprintf(f,"parent,white,black,us,child,rotation\n");
 for(int u=0;u<7;u++){
 for(i=0;i<oldn;i++)for(w=0;w<N;w++)if(tm[i][w]>1000*thresholds[u]&&(!u||tm[i][w]<=1000*thresholds[u-1])){
 P*p=R+i;CHECK(!p->link[w]);Board z=p->b;put(&z,1,w);put(&z,0,p->m[w]);CHECK(!five(&z,0,p->m[w]));
 Hash h=hh(z);int x=h.h[smallest(h)]%1000000,t;
 while(ti[x]&&(t=orient(&R[ti[x]].b,&z))<0)x=(x+1)%1000000;
 if(!ti[x]){ti[x]=nr9++;P*q=R+ti[x];q->b=z;q->ply=p->ply+2;q->lim=99;q->id=1600000+ti[x]-oldn;t=0;addn+=N-q->ply;fast[ti[x]]=thresholds[u];}
 j=ti[x];num10[j]++;if(p->d[w]<R[j].lim){src10[j]=i*N+w;R[j].lim=p->d[w];}
 p->link[w]=R[j].id*8+t;ns++;fprintf(f,"%d,%s,%s,%u,%d,%d\n",p->id,coord[w],coord[p->m[w]],tm[i][w],R[j].id,t);
 }
 printf("ms=%d edges=%d extra_parents=%d extra_leaves=%d growth=%.3f%%\n",thresholds[u],ns,nr9-oldn,addn-ns,(addn-ns)/699660.86);
 }done(f);
}
typedef struct{U *a;int n,cap;} Pack9;
static void add9(Pack9*b,int v){
 if(b->n>=b->cap){b->cap=b->cap?b->cap*2:65536;b->a=realloc(b->a,b->cap);CHECK(b->a);}
 b->a[b->n++]=v;
}
static void pack9(Pack9*b,Trace*t,int k,int frame){
 int ix=b->n;add9(b,0);int n=0;
 for(;k;k=t->v[k].next){
 Step w=t->v[k];CHECK(w.child);Step m=t->v[w.child];CHECK(!m.next&&m.move<N);
 add9(b,w.move==NONE?NONE:rot[inv[frame]][w.move]);add9(b,rot[inv[frame]][m.move]);pack9(b,t,m.child,frame);n++;
 }CHECK(n<=226);b->a[ix]=n;
}

