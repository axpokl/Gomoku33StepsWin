#define main oldmain
#include "load.h"
#undef main
#define DEST "map/v113/"
#define R rows9
#define P Position9
static int oldn,ns,ti[1000000],ids10[1000000],src10[590000],fast[590000],num10[590000];
static unsigned (*tm)[N];
static Hash hh(Board b){
 Hash h={0};for(int c=0;c<2;c++)for(int j=0;j<4;j++){
 Q x=b.a[c][j];while(x){h=add(h,c,64*j+__builtin_ctzll(x));x&=x-1;}
 }return h;
}
static int orient(Board*a,Board*b){
 for(int t=0;t<8;t++){Board z=turn(a,t);if(same(&z,b))return t;}return -1;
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

static U **sub, *frame,zero;
static U*skip10(U*s){int n=*s++;while(n--)s=skip10(s+2);return s;}
static void emit10(Pack9*z,U*s,int t){
 int n=*s++;add9(z,n);while(n--){add9(z,*s==255?255:rot[t][*s]);add9(z,rot[t][s[1]]);emit10(z,s+2,t);s=skip10(s+2);}
}
static void read10(){
 sub=calloc(590000*N,sizeof(U*));frame=calloc(590000*N,1);CHECK(sub&&frame);
 for(int h=0;h<20;h++){char file[128];sprintf(file,OUT9 "proof112_%02d.dat",h);FILE*f=openfile(file,"rb");int i,n;
 while(fread(&i,4,1,f)){CHECK(fread(&n,4,1,f));U*s=malloc(n+1),*end=s+n;CHECK(fread(s,1,n,f)==n);
 for(int w=0;w<N;w++)if(R[i].d[w]&&R[i].link[w]<14400000){
 if(R[i].link[w])continue;
 U c=R[i].code[w]=*s++;CHECK(c);if(c>=64){sub[i*N+w]=s;s=skip10(s);}
 }else if(R[i].link[w]>=14400000){U c=R[i].code[w]=*s++;CHECK(c>=64);sub[i*N+w]=s;s=skip10(s);}
 CHECK(s==end);}done(f);}
}
static void extend10(){
 Search*q=workspace();int terminal=0,implicit=0;
 for(int i=oldn;i<nr9;i++){
 P*p=R+i;memset(p->d,0,N);int k=src10[i],t=compose[inv[R[k/N].link[k%N]%8]][frame[k]],c=R[k/N].code[k%N];CHECK((c&63)<=p->lim);
 U*s=sub[k],*match[256]={0};int n=*s++;while(n--){match[*s==255?255:rot[t][*s]]=s+1;s=skip10(s+2);}
 for(int w=0;w<N;w++)if(free_at(&p->b,w)){
 int e=i*N+w;U*a=match[w]?match[w]:match[255];Board b=p->b;put(&b,1,w);int m,d;
 if(a){m=rot[t][*a];sub[e]=a+1;frame[e]=t;d=c;}
 else{setup(q,&b);if(q->len[4]){m=gap(q,4,0)[0];d=p->ply+2;}
 else{CHECK(!q->len[24]);U mate[N];m=fork_now(q,-1,mate);CHECK(m>=0);d=64+p->ply+4;sub[e]=&zero;implicit++;}}
 CHECK(free_at(&b,m));put(&b,0,m);if(five(&b,0,m)){d=p->ply+2;terminal++;}
 p->m[w]=m;p->code[w]=d;p->d[w]=d&63;CHECK(p->d[w]<=p->lim);
 }
 }release(q);printf("new terminal=%d implicit=%d\n",terminal,implicit);
}
static int *ix;static U *tag;
#define MASK10 ((1u<<27)-1)
static int lookup10(int i,int w,Hash h,int leaf,int *t){
 P*p=R+i;h=add(h,1,w);if(leaf)h=add(h,0,p->m[w]);Q k=h.h[smallest(h)];
 unsigned x=(k^(k>>32))&MASK10;
 for(;;x=(x+1)&MASK10){
 if(!ix[x]){ix[x]=i*N+w+1;tag[x]=k>>56;return -1;}
 if(tag[x]!=(k>>56))continue;int rec=ix[x]-1,j=rec/N,y=rec%N;P*r=R+j;if(r->ply!=p->ply)continue;
 Board raw=r->b,b=p->b;put(&raw,1,y);put(&b,1,w);if(leaf){put(&raw,0,r->m[y]);put(&b,0,p->m[w]);}
 *t=orient(&raw,&b);if(*t>=0)return rec;
 }}

static void copy10(int e,int k,int t){
 P*p=R+e/N,*r=R+k/N;int w=e%N,y=k%N;
 CHECK(!p->link[w]);p->m[w]=rot[t][r->m[y]];p->d[w]=r->link[y]?r->d[y]:r->code[y]&63;p->code[w]=r->code[y];sub[e]=sub[k];frame[e]=compose[t][frame[k]];
 if(r->link[y])p->link[w]=r->link[y]/8*8+compose[t][r->link[y]%8];
}
static int row10(int id){return at9[id]-1;}
static void save10(){
 for(int d=31;d>=1;d-=2)for(int i=0;i<nr9;i++)if(R[i].ply==d){P*p=R+i;int hi=0;for(int w=0;w<N;w++){
 if(p->link[w]){int v=R[row10(p->link[w]/8)].lim;CHECK(v<=p->d[w]);p->d[w]=v;}if(hi<p->d[w])hi=p->d[w];}CHECK(hi<=p->lim);p->lim=hi;}
 FILE*f=openfile(DEST "play_00.csv","wb"),*c=openfile(DEST "cap113.bin","wb"),*pr[20];Pack9 z={0};
 for(int j=0;j<20;j++){char name[128];sprintf(name,DEST "proof113_%02d.dat",j);pr[j]=openfile(name,"wb");}
 fputs("parent,ply,limit,black,white,default,exceptions,links\n",f);
 memset(ix,0,4ull*(MASK10+1));int all=0,uniq=0,links=0,term=0;
 for(int i=0;i<nr9;i++){P*p=R+i;Hash h=hh(p->b);z.n=0;fprintf(f,"%d,%d,%d,",p->id,p->ply,p->lim);
 for(int j=0;j<2;j++){for(int w=0;w<N;w++)if(has(&p->b,j,w))fputs(coord[w],f);fputc(',',f);}
 int cnt[N]={0},dm=0;for(int w=0;w<N;w++)if(p->d[w]){int m=p->m[w];cnt[m]++;if(cnt[m]>cnt[dm])dm=m;}
 fprintf(f,"%s,",coord[dm]);int sp=0;
 for(int w=0;w<N;w++)if(p->d[w]){
 if(p->m[w]!=dm)fprintf(f,"%s%s:%s",sp++?" ":"",coord[w],coord[p->m[w]]);
 if(p->link[w]){links++;continue;}int t;all++;uniq+=lookup10(i,w,h,1,&t)<0;
 U v=p->code[w];CHECK(v);add9(&z,v);if(v>=64)emit10(&z,sub[i*N+w],frame[i*N+w]);else term++;
 }
 sp=0;fputc(',',f);for(int w=0;w<N;w++)if(p->link[w])fprintf(f,"%s%s:%d:%d",sp++?" ":"",coord[w],p->link[w]/8,p->link[w]%8);fputc('\n',f);
 CHECK(fwrite(p->d,1,N,c)==N);FILE*g=pr[i%20];fwrite(&i,4,1,g);fwrite(&z.n,4,1,g);CHECK(fwrite(z.a,1,z.n,g)==z.n);
 if(i+1==nr9)printf("stage=%d parents=%d leaves=%d distinct=%d terminal=%d links=%d\n",fast[i],i+1,all,uniq,term,links);
 }done(f);done(c);for(int j=0;j<20;j++)done(pr[j]);
}

static int *tasks,nt;static U *alt,**ap,*ac;
static unsigned __stdcall test(void*arg){
 Search*q=workspace();Pack9 z={0};for(;;){
 int j=InterlockedIncrement(&cursor9);if(j>=nt)break;
 int k=tasks[j],i=k/N,w=k%N;P*p=R+i;int ply=p->ply+2;
 Board a=p->b;put(&a,1,w);put(&a,0,p->m[w]);
 q->deadline=ticks()+hz/100;q->quick=0;
 int d=prove(q,&a,ply,ply+12,10000000,NULL);
 if(!d){
 Board b=p->b;put(&b,1,w);q->deadline=ticks()+hz/250;int m=-1;int t=prove(q,&b,ply-1,ply+12,10000000,&m);
 if(t){z.n=0;pack9(&z,&q->tr,q->tr.last,0);ap[j]=malloc(z.n);memcpy(ap[j],z.a,z.n);alt[j]=m;ac[j]=t+(q->vct?128:64);InterlockedIncrement(&miss9);}
 q->deadline=ticks()+hz/100;
 for(int l=14;l<(p->code[w]&63)-ply;l+=2){d=prove(q,&a,ply,ply+l,10000000,NULL);if(d||q->cut)break;}
 }
 if(d){z.n=0;pack9(&z,&q->tr,q->tr.last,0);sub[k]=malloc(z.n);memcpy(sub[k],z.a,z.n);frame[k]=0;p->code[w]=d+(q->vct?128:64);p->d[w]=d;if(d<=ply+12)InterlockedIncrement(&done9);}
 }release(q);return 0;}
static void batch11(){
 HANDLE th[WORKERS];cursor9=-1;done9=miss9=0;start9=ticks();
 for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);for(int h=0;h<WORKERS;h++)CloseHandle(th[h]);
}

static int dist13(int i,int w){return (R[i].code[w]&63)-R[i].ply-2;}
static void list13(){
 int a[40]={0},b[40]={0},c[40]={0},d[40]={0};nt=0;
 for(int i=0;i<nr9;i++){P*p=R+i;int seen[40]={0};for(int w=0;w<N;w++)if(p->d[w]&&!p->link[w]){
 int l=dist13(i,w);if(l<=12)continue;
 tasks[nt++]=i*N+w;a[l]++;b[l]+=p->code[w]>=128;c[l]+=!seen[l]++;d[l]+=p->code[w]>=64&&*sub[i*N+w]&&sub[i*N+w][1]==255;
 }}
 printf("long=%d\n",nt);for(int l=32;l>12;l-=2)if(a[l])printf("l=%d n=%d vct=%d parents=%d default=%d\n",l,a[l],b[l],c[l],d[l]);
}
static void init13(){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();CHECK(nr9==396985);read10();tasks=calloc(40000000,4);CHECK(tasks);
}

int main(){
 init13();list13();alt=calloc(nt,1);ap=calloc(nt,sizeof(U*));ac=calloc(nt,1);batch11();
 printf("fixed=%ld alternatives=%ld\n",done9,miss9);
 FILE*f=openfile(DEST "short.tmp","wb");for(int j=0;j<nt;j++){
 int k=tasks[j];U v=R[k/N].code[k%N];fwrite(&k,4,1,f);fputc(v,f);fwrite(sub[k],1,skip10(sub[k])-sub[k],f);
 fputc(ac[j],f);if(ac[j]){fputc(alt[j],f);fwrite(ap[j],1,skip10(ap[j])-ap[j],f);}
 }done(f);list13();}

