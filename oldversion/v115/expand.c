#define main oldmain
#include "load.h"
#undef main
#define DEST "map/v115/"
#define R rows9
#define P Position9
static int oldn,ns,ti[1000000],ids10[1000000],src10[690000],fast[690000],num10[690000];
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
 sub=calloc(690000*N,sizeof(U*));frame=calloc(690000*N,1);CHECK(sub&&frame);
 for(int h=0;h<20;h++){char file[128];sprintf(file,OUT9 "proof114_%02d.dat",h);FILE*f=openfile(file,"rb");int i,n;
 while(fread(&i,4,1,f)){CHECK(fread(&n,4,1,f));U*s=malloc(n+1),*end=s+n;CHECK(fread(s,1,n,f)==n);
 for(int w=0;w<N;w++)if(R[i].d[w]&&R[i].link[w]<18000000){
 if(R[i].link[w])continue;
 U c=R[i].code[w]=*s++;CHECK(c);if(c>=64){sub[i*N+w]=s;s=skip10(s);}
 }else if(R[i].link[w]>=18000000){U c=R[i].code[w]=*s++;CHECK(c>=64);sub[i*N+w]=s;s=skip10(s);}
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
 if(p->d[w]&&!p->link[w]){int v=p->code[w]&63;CHECK(v<=p->d[w]&&v<=p->ply+14);p->d[w]=v;}if(p->link[w]){int v=R[row10(p->link[w]/8)].lim;CHECK(v<=p->d[w]);p->d[w]=v;}if(hi<p->d[w])hi=p->d[w];}CHECK(hi<=p->lim);p->lim=hi;}
 FILE*f=openfile(DEST "play_00.csv","wb"),*c=openfile(DEST "cap115.bin","wb"),*pr[20];Pack9 z={0};
 for(int j=0;j<20;j++){char name[128];sprintf(name,DEST "proof115_%02d.dat",j);pr[j]=openfile(name,"wb");}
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

static int *tasks,nt;static unsigned *work14;
static unsigned __stdcall test(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;
 for(;;){
 int a9=InterlockedIncrement(&cursor9);if(a9>=nt)break;int k=tasks[a9]/N,w=tasks[a9]%N;Position9*p=rows9+k;
  Board a=p->b;put(&a,1,w);CHECK(!five(&a,1,w)&&free_at(&a,p->m[w]));put(&a,0,p->m[w]);int ply=p->ply+2,cap=p->d[w];
 if(p->link[w]){CHECK(!five(&a,0,p->m[w]));continue;}
 q->white_desc=q->visits[0]=q->visits[1]=0;long long st=ticks();int code=0,frame=0;
 if(five(&a,0,p->m[w])){CHECK(cap==ply);code=ply;}
 else{
 CHECK(cap>ply);int cut=0;
 for(int j=0;j<14;j++){
 if(j==4&&!cut&&version9==107)break;
 q->quick=(j==0||j==2||j==4||j==6||j==8||j==10||j==12)?0:2;
 frame=j<2||j==4||j==5?0:j<4?3:(j-5)&7;
 Board b=frame?turn(&a,frame):a;
 int ms=j<4?96:j<8?1300:3500;
 q->deadline=ticks()+hz*ms/1000;q->cut=0;q->used=0;
 int d=prove(q,&b,ply,cap,100000000,NULL);r->work+=q->used;cut|=q->cut;
 if(!d&&ticks()<q->deadline){d=explicit_vct(q,&b,ply,cap);r->work+=q->used;cut|=q->cut;}
 if(d){CHECK(d>ply&&d<=cap&&(d&1));code=d+(q->vct?128:64);break;}
 r->retries++;if(j>=4&&!cut)break;
 }
 }

 int us=elapsed_us(st);tm[k][w]=code?us:9999999;work14[a9]=q->white_desc+q->visits[0]+q->visits[1];
 if(!code)InterlockedIncrement(&miss9);else CHECK((code&63)-ply<=12);
 if(!(InterlockedIncrement(&done9)%1000000))printf("done=%ld missing=%ld wall=%.1f\n",done9,miss9,(ticks()-start9)/(double)hz);
 }release(q);return 0;
}
static void batch11(){
 HANDLE th[WORKERS];cursor9=-1;done9=miss9=0;start9=ticks();
 for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,test,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);for(int h=0;h<WORKERS;h++)CloseHandle(th[h]);
}

static void init13(){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;version9=108;load9();CHECK(nr9==534650);read10();tasks=calloc(40000000,4);CHECK(tasks);
}

static int *next11;static FILE*changes,*targets;
static unsigned bucket(Hash h){Q k=h.h[smallest(h)];return (k^(k>>32))&MASK10;}
static void index11(int i,int w,Hash h){
 unsigned x=bucket(add(h,1,w));int e=i*N+w;next11[e]=ix[x];ix[x]=e+1;
}
static int rotate11(int k,Board*b){
 Board a=R[k/N].b;put(&a,1,k%N);return orient(&a,b);
}
static U *dirty;static int conflicts;
static void align11(int i,int w,Hash h,Search*q){
 P*p=R+i;int e=i*N+w,head=ix[bucket(add(h,1,w))],best=-1,low=99,link=0,t0=0;
 Board b=p->b;put(&b,1,w);
 for(int a=head;a;a=next11[a-1]){
 int k=a-1,j=k/N,y=k%N;P*r=R+j;if(p->ply!=r->ply)continue;
 int t=rotate11(k,&b);if(t<0)continue;
 if(rot[t][r->m[y]]==p->m[w])return;
 int d=r->link[y]?r->d[y]:r->code[y]&63;
 if(d<low){low=d;best=k;t0=t;}
 link+=!!r->link[y];
 }
 if(best<0)return;
 if(low<=p->lim){copy10(e,best,t0);return;}
 if(link){
 int m=rot[t0][R[best/N].m[best%N]];Board a=b;put(&a,0,m);
 for(int t=0;t<8;t++){
 Board z=turn(&a,t);q->deadline=ticks()+hz/2;q->quick=t%2?2:0;
 int d=prove(q,&z,p->ply+2,p->lim,100000000,NULL);
 if(!d&&ticks()<q->deadline)d=explicit_vct(q,&z,p->ply+2,p->lim);
 if(d){Pack9 pack={0};pack9(&pack,&q->tr,q->tr.last,t);sub[e]=pack.a;frame[e]=0;p->m[w]=m;p->code[w]=d+(q->vct?128:64);p->d[w]=d;return;}
 }
 conflicts++;
 }
 for(int a=head;a;a=next11[a-1]){
 int k=a-1,j=k/N,y=k%N;P*r=R+j;if(p->ply!=r->ply)continue;
 int t=rotate11(k,&b);if(t<0)continue;
 CHECK(r->d[y]>=p->d[w]);r->link[y]=0;fprintf(changes,"%d,%s,%s,%s,%d,%d\n",r->id,coord[y],coord[r->m[y]],coord[rot[inv[t]][p->m[w]]],r->d[y],p->d[w]);
 copy10(k,e,inv[t]);if(j<oldn)dirty[k]=1;
 }}
static void append11(int k,int round){
 int i=k/N,w=k%N;P*p=R+i;if(p->link[w]||!tm[i][w])return;
 Board z=p->b;put(&z,1,w);put(&z,0,p->m[w]);if(five(&z,0,p->m[w])){fprintf(targets,"%d,%d,%s,%s,%d,0,0\n",round,p->id,coord[w],coord[p->m[w]],p->d[w]);tm[i][w]=0;return;}CHECK(sub[k]);Hash h=hh(z);int x=h.h[smallest(h)]%1000000,t;
 while(ti[x]&&(t=orient(&R[ti[x]].b,&z))<0)x=(x+1)%1000000;
 if(!ti[x]){CHECK(nr9<690000);ti[x]=nr9++;P*q=R+ti[x];q->b=z;q->ply=p->ply+2;q->lim=99;q->id=2250000+ti[x]-534650;at9[q->id]=nr9;t=0;}
 int j=ti[x];if((p->code[w]&63)<R[j].lim){src10[j]=k;R[j].lim=p->code[w]&63;}
 p->link[w]=R[j].id*8+t;ns++;fprintf(targets,"%d,%d,%s,%s,%d,%d,%d\n",round,p->id,coord[w],coord[p->m[w]],p->d[w],R[j].id,t);
}
static U live[690000];
static void visit(int i){if(live[i])return;live[i]=1;for(int w=0;w<N;w++)if(R[i].link[w])visit(row10(R[i].link[w]/8));}
static void compact13(){
 memset(live,0,nr9);visit(at9[0]-1);int j=0;FILE*gone=openfile(DEST "removed.csv","wb");fprintf(gone,"parent,ply,old\n");
 for(int i=0;i<nr9;i++)if(live[i]){if(j!=i){R[j]=R[i];memmove(sub+j*N,sub+i*N,N*sizeof(U*));memmove(frame+j*N,frame+i*N,N);}
 at9[R[j].id]=j+1;j++;}else fprintf(gone,"%d,%d,%d\n",R[i].id,R[i].ply,i<534650);done(gone);
 printf("unreachable_removed=%d\n",nr9-j);nr9=j;
}
static int total13(){
 memset(live,0,nr9);visit(at9[0]-1);
 int count=0;for(int i=0;i<nr9;i++)if(live[i]){P*p=R+i;count+=N-p->ply;for(int w=0;w<N;w++)count-=!!p->link[w];}return count;
}

static void readlist(const char*path,int n){
 FILE*f=openfile(path,"rb");char line[512],*v[20];CHECK(fgets(line,sizeof line,f));int count=0,prior=0,nodes=0,slow=0;
 while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==n);int i=at9[atoi(v[0])]-1;const char*s=v[1];int w=token76(&s);CHECK(i>=0&&w<N&&!R[i].link[w]&&R[i].d[w]&&!strcmp(coord[R[i].m[w]],v[2]));
 int u=atoi(v[3]),z=n==7?atoi(v[6]):0;CHECK(u>10000||z>5000||!atoi(v[4]));nodes+=z>5000;slow+=u>10000;count++;prior+=!!tm[i][w];tm[i][w]=1;
 }done(f);printf("read=%s count=%d overlap=%d time=%d work=%d\n",path,count,prior,slow,nodes);
}
int main(){
 init13();tm=calloc(690000,sizeof(*tm));work14=calloc(40000000,4);dirty=calloc(690000*N,1);
 ix=calloc(MASK10+1,4);next11=calloc(690000*N,4);tag=calloc(MASK10+1,1);CHECK(ix&&next11&&tag&&tm&&dirty&&work14);
 readlist("map/v114/over.csv",7);
 FILE*ex=openfile("map/v114/exceptions.csv","rb");char line[256],*vv[12];CHECK(fgets(line,256,ex));int extra=0;
 while(fgets(line,256,ex)){CHECK(fields76(line,vv)==5);if(strncmp(vv[4],"changed",7))continue;
 int i=at9[atoi(vv[0])]-1;const char*s=vv[1];int w=token76(&s);CHECK(i>=0&&w<N&&!R[i].link[w]&&R[i].d[w]&&!strcmp(coord[R[i].m[w]],vv[3]));extra+=!tm[i][w];tm[i][w]=1;}
 done(ex);printf("also_expand_changed=%d\n",extra);
 targets=openfile(DEST "targets.csv","wb");fprintf(targets,"round,parent,white,black,cap,child,t\n");changes=openfile(DEST "changes.csv","wb");fprintf(changes,"parent,white,old,new,old_cap,new_cap\n");
 for(int i=0;i<nr9;i++){Hash h=hh(R[i].b);for(int w=0;w<N;w++)if(R[i].d[w])index11(i,w,h);}
 Search*q=workspace();
 for(int round=1;;round++){
 CHECK(round<18);oldn=nr9;ns=0;memset(ti,0,sizeof ti);
 if(round==1){for(int k=0;k<oldn*N;k++)append11(k,round);}else for(int j=0;j<nt;j++)append11(tasks[j],round);
 if(!ns)break;printf("round=%d targets=%d parents_added=%d\n",round,ns,nr9-oldn);fflush(targets);nt=0;extend10();
 for(int d=1;d<=33;d+=2)for(int i=oldn;i<nr9;i++)if(R[i].lim==d){Hash h=hh(R[i].b);for(int w=0;w<N;w++)if(R[i].d[w]){align11(i,w,h,q);index11(i,w,h);}}
 int total=total13();for(int k=0;k<oldn*N;k++)if(dirty[k]){dirty[k]=0;if(live[k/N]&&!R[k/N].link[k%N])tasks[nt++]=k;}
 int mod=nt;for(int i=oldn;i<nr9;i++)if(live[i])for(int w=0;w<N;w++)if(R[i].d[w]&&!R[i].link[w]){CHECK(nt<40000000);tasks[nt++]=i*N+w;}
 printf("leaves=%d retries=%d relinked=%d\n",total,nt,conflicts);conflicts=0;batch11();int slow=0,high=0,peak=0,peakw=0,more=0;
 for(int j=0;j<nt;j++){int k=tasks[j],us=tm[k/N][k%N],v=work14[j];if(us>10000)slow++;if(v>5000)high++;if(us>peak)peak=us;if(v>peakw)peakw=v;tm[k/N][k%N]=(us>10000||v>5000);if(tm[k/N][k%N])tasks[more++]=k;}
 printf("checked=%d changed=%d over10=%d over5000=%d pending=%d peak_us=%d peak_work=%d missing=%ld wall=%.2f\n",nt,mod,slow,high,more,peak,peakw,miss9,(ticks()-start9)/(double)hz);
 nt=more;
 }
 done(targets);done(changes);compact13();save10();
}

