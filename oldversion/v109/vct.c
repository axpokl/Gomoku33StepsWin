#include "../v92/timed.h"
#include <mmsystem.h>
#define OUT9 "map/v109/"
#define MAX9 1600000
#define WORKERS 20
typedef struct{Board b;int id,ply,lim;U m[N],d[N],code[N];int link[N];int local,bound;} Position9;
static Position9 *rows9;static int nr9,at9[MAX9],version9;
static volatile LONG cursor9=-1,done9,miss9;
static long long start9;
typedef struct{long long work,us,wins,slow,miss,retries,hist[8];int peak;} Bench9;
static Bench9 log9[WORKERS];
static int tree_size(Trace *tr,int head){int n=0;for(int k=head;k;k=tr->v[k].next)n+=1+tree_size(tr,tr->v[k].child);return n;}
static int elapsed_us(long long start){return (int)((ticks()-start)*1000000/hz);}
static int explicit_vct(Search *q,const Board *b,int ply,int cap){
 setup(q,b);q->vct=1;q->used=q->cut=0;q->left=100000000;
 if(q->len[30]||q->len[24]||cap-ply<2)return 0;
 int scores[N]={0},moves[N],cnt=0;Set s={{0}};
 holes(q,18,&s);int m;while((m=pop(&s))>=0)scores[m]+=100000;
 for(int c=2;c<=4;c++)for(int i=0;i<q->len[c];i++){U *a=gap(q,c,i);for(int j=0;j<5-c;j++)scores[a[j]]+=c==4?10000:c==3?100:10;}
 for(int j=0;j<N;j++)if(free_at(b,j))moves[cnt++]=j;
 int head=0,worst=0;
 for(int i=0;i<cnt;i++){
  int j=i;for(int k=i+1;k<cnt;k++)if(scores[moves[k]]>scores[moves[j]])j=k;
  m=moves[j];moves[j]=moves[i];moves[i]=m;
  change(q,m,6);int d=black(q,cap-ply-1,NULL);change(q,m,-6);
  if(d<0)return 0;
  head=link_step(&q->tr,m,q->tr.last,head);if(worst<d+1)worst=d+1;
  if(ticks()>=q->deadline)return 0;
 }
 q->tr.last=head;CHECK(worst&&worst<=cap-ply&&replay_win(&q->tr,b,1,1,worst));return ply+worst;
}

static int one9(Search*q,Board b,int ply,int cap,Bench9*r,int frame){
 if(frame)b=turn(&b,frame);
 long long st=ticks();q->quick=2;q->deadline=st+hz*97/1000;q->cut=0;q->used=0;
 int d=prove(q,&b,ply,cap,100000000,NULL),work=q->used;
 if(!d&&elapsed_us(st)<74000){d=explicit_vct(q,&b,ply,cap);work+=q->used;}
 int us=elapsed_us(st);r->work+=work;r->us+=us;
 if(!d||us>100000){if(us>100000)r->slow++;return 0;}
 CHECK(d>ply&&d<=cap&&d%2);if(us>r->peak)r->peak=us;
 r->hist[us<10?0:us<50?1:us<100?2:us<500?3:us<1000?4:us<10000?5:6]++;
 r->wins++;return d+(q->vct?128:64);
}
static unsigned __stdcall run9(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();Bench9*r=log9+h;
 for(;;){
 int k=InterlockedIncrement(&cursor9);if(k>=nr9)break;Position9*p=rows9+k;
 for(int w=0;w<N;w++)if(p->d[w]){
 Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w)&&free_at(&b,p->m[w]));put(&b,0,p->m[w]);int ply=p->ply+2,cap=p->d[w];
 if(p->link[w]){CHECK(!five(&b,0,p->m[w]));continue;}
 if(five(&b,0,p->m[w])){CHECK(cap==ply);p->code[w]=ply;continue;}
 CHECK(cap>ply);
 int a=0;for(int j=0;j<8&&!a;j++){if(j)r->retries++;a=one9(q,b,ply,cap,r,j);}
 if(!a){r->miss++;InterlockedIncrement(&miss9);}p->code[w]=a;
 }
 if(!(InterlockedIncrement(&done9)%10000))printf("parents=%ld/%d missed=%ld wall=%.1f\n",done9,nr9,miss9,(ticks()-start9)/(double)hz);
 }
 release(q);return 0;
}
static void load9(void){
 rows9=calloc(340000,sizeof(Position9));CHECK(rows9);char file[256],s[32768],*v[32];
 FILE*f=openfile(version9==108?"map/v108/play_00.csv":"map/v107/extended/play_00.csv","rb");
 sprintf(file,OUT9 "cap%d.bin",version9);FILE*cap=openfile(file,"rb");
 CHECK(fgets(s,sizeof s,f));while(fgets(s,sizeof s,f)){
 s[strcspn(s,"\r\n")]=0;CHECK(fields76(s,v)==8&&nr9<340000);
 Position9*p=rows9+nr9++;int i=p->id=atoi(v[0]);CHECK(i>=0&&i<MAX9&&!at9[i]);at9[i]=nr9;p->ply=atoi(v[1]);p->lim=atoi(v[2]);CHECK(p->lim<=33&&p->ply%2&&p->ply<=31);
 for(int c=0;c<2;c++){const char*u=v[c+3];int n=0;while(*u){int m=token76(&u);CHECK(m<N&&free_at(&p->b,m));put(&p->b,c,m);CHECK(!five(&p->b,c,m));n++;}CHECK(n==(p->ply+1-c)/2);}
 CHECK(has(&p->b,0,112));const char*u=v[5];int dm=token76(&u);CHECK(!*u&&dm<N);memset(p->m,dm,N);
 u=v[6];while(*u){int w=token76(&u);CHECK(w<N&&free_at(&p->b,w)&&p->m[w]==dm&&*u++==':');int m=token76(&u);CHECK(m<N&&m!=dm);p->m[w]=m;if(*u)CHECK(*u++==' ');}
 u=v[7];while(*u){int w=token76(&u),j=0;CHECK(w<N&&free_at(&p->b,w)&&!p->link[w]&&*u++==':');while(isdigit(*u))j=j*10+*u++-'0';CHECK(j>0&&j<MAX9&&*u++==':');int t=*u++-'0';CHECK(t>=0&&t<8);p->link[w]=8*j+t;if(*u)CHECK(*u++==' ');}
 CHECK(fread(p->d,1,N,cap)==N);int mx=0;for(int w=0;w<N;w++){int d=p->d[w];CHECK(!!d==free_at(&p->b,w));if(d){CHECK(d%2&&d>=p->ply+2&&d<=p->lim);if(d>mx)mx=d;}}CHECK(mx==p->lim);
 }CHECK(feof(f)&&fgetc(cap)==EOF&&nr9==(version9==108?333705:252520));done(f);done(cap);
 U*seen=calloc(nr9,1);CHECK(seen&&at9[0]&&rows9[at9[0]-1].ply==1);seen[at9[0]-1]=1;
 int links=0;for(int i=0;i<nr9;i++){Position9*p=rows9+i;for(int w=0;w<N;w++)if(p->link[w]){
 int j=at9[p->link[w]/8]-1;CHECK(j>=0);Position9*c=rows9+j;Board b=p->b;put(&b,1,w);put(&b,0,p->m[w]);Board z=turn(&c->b,p->link[w]%8);
 CHECK(c->ply==p->ply+2&&c->lim==p->d[w]&&same(&b,&z));seen[j]=1;links++;}}
 for(int i=0;i<nr9;i++)CHECK(seen[i]);free(seen);printf("parents=%d links=%d full_structure=1\n",nr9,links);
}
#ifndef RESULT9
#define RESULT9 "baseline"
#define HIST9 1
#endif
static void summarize9(void){
 char name[256];sprintf(name,OUT9 RESULT9 "%d.bin",version9);FILE*o=openfile(name,"wb");
 sprintf(name,OUT9 RESULT9 "%d.csv",version9);FILE*f=openfile(name,"wb");fputs("parent,ply,white,black,cap\n",f);
 int cnt[4]={0},missing=0,nfull=0,edges=0;
 for(int i=0;i<nr9;i++)CHECK(fwrite(rows9[i].code,1,N,o)==N);done(o);
 for(int d=31;d>=1;d-=2)for(int i=0;i<nr9;i++)if(rows9[i].ply==d){
 Position9*p=rows9+i;p->local=1;for(int w=0;w<N;w++)if(p->d[w]){
 edges++;int b=0;if(p->link[w]){Position9*c=rows9+at9[p->link[w]/8]-1;b=c->bound;p->local&=c->local;}
 else{int a=p->code[w];if(!a){fprintf(f,"%d,%d,%s,%s,%d\n",p->id,d,coord[w],coord[p->m[w]],p->d[w]);p->local=0;missing++;continue;}
 cnt[a>>6]++;b=a&63;CHECK(b>=d+2&&b%2);}
 CHECK(b<=p->d[w]);if(p->bound<b)p->bound=b;
 }nfull+=p->local;}done(f);
 Bench9 total={0};for(int i=0;i<WORKERS;i++){Bench9 a=log9[i];total.work+=a.work;total.us+=a.us;total.slow+=a.slow;total.retries+=a.retries;if(total.peak<a.peak)total.peak=a.peak;for(int j=0;j<7;j++)total.hist[j]+=a.hist[j];}
 if(HIST9)for(int j=0;j<7;j++)printf("bin%d=%lld ",j,total.hist[j]);
 Position9 root=rows9[at9[0]-1];printf("\nversion=%d edges=%d five=%d vcf=%d vct=%d missing=%d full_parents=%d root_ok=%d H8=%d\n",version9,edges,cnt[0],cnt[1],cnt[2],missing,nfull,root.local,root.local?root.bound:0);
 printf("peak_us=%d retries=%lld overtime_attempts=%lld last_phase_work=%lld sum_us=%lld wall=%.3f\n",total.peak,total.retries,total.slow,total.work,total.us,(ticks()-start9)/(double)hz);
}
int main(int argc,char**argv){
 setbuf(stdout,NULL);CHECK(argc==2);version9=atoi(argv[1]);CHECK(version9==108||version9==107);
 init();init_lines();timeBeginPeriod(1);LARGE_INTEGER f;QueryPerformanceFrequency(&f);hz=f.QuadPart;vcf_limit=30000;load9();
 HANDLE th[WORKERS];start9=ticks();for(int h=0;h<WORKERS;h++){th[h]=(HANDLE)_beginthreadex(NULL,0,run9,(void*)(intptr_t)h,CREATE_SUSPENDED,NULL);CHECK(th[h]&&SetThreadAffinityMask(th[h],(DWORD_PTR)1<<h));ResumeThread(th[h]);}
 CHECK(WaitForMultipleObjects(WORKERS,th,TRUE,INFINITE)==WAIT_OBJECT_0);summarize9();return 0;
}
