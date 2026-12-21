#define __USE_MINGW_ANSI_STDIO 1
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <process.h>
#include "../v65/graph.h"
#include "../v65/plan.h"
#include "../v68/threat.h"
#define BASE SAME "_v73"
#define MAXO 8000
#define MAXA 1000000
typedef struct{Board b;int ply,hint,cap,raw,first,num;int prior,reported;U before,root[3],method;int visited[3];} Origin;
typedef struct{int parent;U w,m,d,kind;} Step73;
enum{NO=0,WIN=1,PROOF=2,IMMEDIATE=3,IMPOSSIBLE=4,STOP=5};
static Plan plan;
static Origin orig[MAXO];
static Step73 a1[MAXA];
static int len,level;
static volatile LONG cur,finished,successful;
static U hints[MAXO][N];
static int point(const char *s){
 for(int i=0;i<N;i++)if(!strcmp(s,coord[i]))return i;
 return NONE;
}
static int smaller(int a,int b){return a<b?a:b;}
static void input(void){
 init();init_lines();restore(FAST);plan=read_plan(2);CHECK(plan.count<MAXO);
 FILE *f=openfile(SAME ".csv","r"),*v=openfile(SAME "_vct68.csv","r"),*r=openfile(SAME "_rapfi.csv","r");
 char buf[16384];CHECK(fgets(buf,sizeof buf,f)&&fgets(buf,sizeof buf,v)&&fgets(buf,sizeof buf,r));
 for(int i=0;i<plan.count;i++){
  Place s=plan.p[i];Node *u=db+s.source;Origin *p=orig+i;
  p->b=turn(&u->b,inv[s.view]);p->raw=u->raw;p->ply=u->ply;
  int id,raw,ply,num,hint;
  CHECK(fgets(buf,sizeof buf,f));char *t=buf;
  for(int j=0;j<6;j++){t=strchr(t,',');CHECK(t);t++;}
  CHECK(sscanf(t,"%d,%d",&hint,&num)==2&&atoi(buf)==i&&s.count==num&&hint>=0);
  CHECK(sscanf(buf,"%d,%d,%d",&id,&raw,&ply)==3&&id==i&&raw==p->raw&&ply==p->ply);
  CHECK(hint==(abs(u->v)==10000?0:u->ply+30000-abs(u->v)));
  p->hint=hint;p->cap=hint?smaller(33,hint):33;
  if(num)continue;
  CHECK(fgets(buf,sizeof buf,v)&&sscanf(buf,"%d,%d,%d,%*c,%*d,%*[^,],%*d,%d",&id,&raw,&ply,&p->prior)==4);
  CHECK(id==i&&raw==p->raw&&ply==p->ply);
  CHECK(fgets(buf,sizeof buf,r)&&atoi(buf)==i);
  t=buf;for(int j=0;j<10;j++){t=strchr(t,',');CHECK(t);t++;}
  p->reported=atoi(t);
  if(p->reported){int mate;CHECK(sscanf(buf,"%*d,%*d,%*d,%*[^,],%*d,%*d,-M%d",&mate)==1&&p->reported==p->ply+mate);}
 }
 CHECK(fgetc(f)==EOF&&fgetc(v)==EOF&&fgetc(r)==EOF);done(f);done(v);done(r);
 /* Earlier recommendations are ordering hints only, never evidence. */
 memset(hints,NONE,sizeof hints);f=fopen(SAME "_plus2_checks.csv","r");
 if(f){
  CHECK(fgets(buf,sizeof buf,f));
  while(fgets(buf,sizeof buf,f)){
   int id;char w[6],b[6];
   CHECK(sscanf(buf,"%*d,%d,%5[^,],%5[^,]",&id,w,b)==3&&id>=0&&id<plan.count);
   int wm=point(w),bm=point(b);CHECK(wm<N&&bm<N);hints[id][wm]=bm;
  }done(f);
 }
}
static void pool(int nt,unsigned (__stdcall *fn)(void*)){
 HANDLE th[20];CHECK(nt>=1&&nt<=20);cur=-1;finished=0;
 for(int j=0;j<nt;j++){th[j]=(HANDLE)_beginthreadex(NULL,0,fn,(void*)(intptr_t)j,0,NULL);CHECK(th[j]);}
 CHECK(WaitForMultipleObjects(nt,th,TRUE,INFINITE)==WAIT_OBJECT_0);
 for(int j=0;j<nt;j++)CloseHandle(th[j]);
}

/* Total plies include the stones already placed. Use only the actual
   remaining horizon. Every success triggers independent geometric replay. */
static int prove(Search *q,const Board *b,int ply,int cap,int limit,int *m){
 int w=ply&1,depth=cap-ply;
 if(depth<0)return 0;
 setup(q,b);
 if(q->len[30])return 0;
 if(q->len[5])return ply;
 if(!depth)return 0;
 for(int t=0;t<2;t++){
  q->vct=t;q->cut=q->used=0;q->left=t?limit:vcf_limit;
  int d=-1;
  if(t&&depth>=13)for(int left=7-w;left<depth&&left<=29;left+=6){
   d=w?white(q,left,NULL,1):black(q,left,NULL);
   if(q->cut||d>=0)break;
  }
  if(d<0&&!q->cut)d=w?white(q,depth,NULL,1):black(q,depth,NULL);
  if(d>=0){
   CHECK(d<=depth&&((ply+d)&1)&&replay_win(&q->tr,b,w,t,d));
   if(m){
    CHECK(!w&&q->tr.last);*m=q->tr.v[q->tr.last].move;CHECK(free_at(b,*m));
    Board c=*b;put(&c,0,*m);q->tr.last=q->tr.v[q->tr.last].child;
    CHECK(replay_win(&q->tr,&c,1,t,d-1));
   }
   return ply+d;
  }
 }
 return 0;
}
static Search *workspace(void){Search *q=calloc(1,sizeof *q);CHECK(q);q->tr.active=1;return q;}
static void release(Search *q){free(q->tr.v);free(q);}
static unsigned __stdcall direct(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=plan.count)break;
  if(plan.p[i].count)continue;
  Origin *p=orig+i;
  int d=prove(q,&p->b,p->ply,p->cap,200000,NULL);
  if(d){p->before=d;p->method=WIN;}
  if(p->prior&&p->prior<=p->cap&&(!d||p->prior<d)){p->before=p->prior;p->method=PROOF;}
 }
 release(q);return 0;
}
/* Order alternatives using local five-cell windows. Every retained
   reply must be verified with the original fast budget on the real board. */
typedef struct {int m,score;} Option;
static int choices(const Board *b,Option *list,int max){
 int points[N]={0},mandatory=-1;int cnt=0;
 for(int j=0;j<LINES;j++){
  int a=0,c=0,e=0;U hole[5];
  for(int k=0;k<5;k++){
   int m=line5[j].cell[k];
   if(has(b,0,m))a++;else if(has(b,1,m))c++;else hole[e++]=m;
  }
  if(!e|| (a&&c))continue;
  if(a==4){list[0]=(Option){hole[0],1000000};return 1;}
  if(c==4)mandatory=hole[0];
  if(a>=1||c>=2)for(int k=0;k<e;k++)
   points[hole[k]]+=a==3?1100:a==2?100:c==3?60:c==2?3:1;
 }
 if(mandatory>=0){list[0]=(Option){mandatory,900000};return 1;}
 for(int m=0;m<N;m++)if(points[m]>=10){
  int k=cnt;if(cnt==max&&points[m]<=list[k-1].score)continue;
  if(cnt<max)cnt++;else k--;
  while(k&&points[m]>list[k-1].score){list[k]=list[k-1];k--;}
  list[k]=(Option){m,points[m]};
 }
 return cnt;
}

static int use_move(Search *q,Board b,int ply,int cap,int m,int budget){
 if(m>=N||!free_at(&b,m))return 0;
 put(&b,0,m);return prove(q,&b,ply+1,cap,budget,NULL);
}
static Step73 try_reply(Search *q,int i,Board b,int ply,int cap,int w,int hint,int round){
 Step73 t={i,w,NONE,0,NO};put(&b,1,w);
 if(five(&b,1,w)){t.kind=IMPOSSIBLE;return t;}
 int m=NONE,d=prove(q,&b,ply+1,cap,32000,&m);
 if(d){t.m=m;t.d=d;t.kind=WIN;return t;}
 Option list[N];int n=choices(&b,list,round==1?12:7);
 if(hint<N&&free_at(&b,hint)){
  d=use_move(q,b,ply+1,cap,hint,round==1?32000:2000);
  if(d){t.d=d;t.m=hint;t.kind=IMMEDIATE;return t;}
 }
 for(int j=0;j<n;j++){
  m=list[j].m;if(m==hint)continue;
  d=use_move(q,b,ply+1,cap,m,round==1?1400:250);
  if(d){t.d=d;t.m=m;t.kind=IMMEDIATE;return t;}
 }
 {
  if(round==1&&hint<N&&free_at(&b,hint))t.m=hint;
  else if(n)t.m=list[0].m;
  else for(int k=0;k<N;k++)if(free_at(&b,k)){t.m=k;break;}
  CHECK(t.m<N);
 }
 return t;
}
static unsigned __stdcall first(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int k=InterlockedIncrement(&cur);if(k>=len)break;
  int i=a1[k].parent,w=a1[k].w;Origin *p=orig+i;
  a1[k]=try_reply(q,i,p->b,p->ply,p->cap,w,hints[i][w],1);
  if(a1[k].d)InterlockedIncrement(&successful);
  if(InterlockedIncrement(&finished)%100000==0)printf("round 1 %ld, solved %ld\n",finished,successful);
 }
 release(q);return 0;
}
static void prepare(void){
 pool(14,direct);
 int leaf=0,pass=0,expanded=0;
 for(int i=0;i<plan.count;i++)if(!plan.p[i].count){
  Origin *p=orig+i;leaf++;
  if(p->before){pass++;continue;}
  if(p->ply+2>p->cap)continue;
  expanded++;p->first=len;
  for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   CHECK(len<MAXA);a1[len++]=(Step73){i,w,NONE,0,NO};p->num++;
  }
  CHECK(p->num==N-p->ply);
 }
 printf("original %d leaves %d direct %d expanded %d first children %d\n",plan.count,leaf,pass,expanded,len);
 pool(14,first);
 int hits=0,back=0,next=0;
 for(int i=0;i<plan.count;i++)if(orig[i].num){
  int ok=1;
  for(int k=orig[i].first;k<orig[i].first+orig[i].num;k++){
   if(!a1[k].d){ok=0;if(a1[k].m<N&&orig[i].ply+4<=orig[i].cap)next+=N-orig[i].ply-2;}
   else hits++;
  }back+=ok;
 }
 printf("before new engine suggestions: round1 solved %d missing %d complete groups %d next=%d\n",hits,len-hits,back,next);
}
static Step73 *a2;
static int *offset, *idx2, *grouplist,ng,n2;
static U *back1;
static void index2(void){
 offset=calloc(len+1,sizeof(int));grouplist=calloc(len,sizeof(int));back1=calloc(len,1);
 CHECK(offset&&grouplist&&back1);
 for(int k=0;k<len;k++){
  Step73 t=a1[k];Origin *p=orig+t.parent;
  int expand=!t.d&&t.m<N&&p->ply+4<=p->cap;
  offset[k]=n2;
  if(expand){grouplist[ng++]=k;n2+=N-p->ply-2;}
  back1[k]=t.d;
 }
 offset[len]=n2;a2=calloc(n2+1,sizeof(Step73));CHECK(a2);
 printf("second groups=%d leaves=%d\n",ng,n2);
}
static Board first_board(int k){
 Step73 t=a1[k];Board b=orig[t.parent].b;
 put(&b,1,t.w);CHECK(!five(&b,1,t.w));put(&b,0,t.m);return b;
}
static int backup(int k){
 int worst=0;
 if(offset[k]==offset[k+1])return a1[k].d;
 for(int j=offset[k];j<offset[k+1];j++){
  if(!a2[j].d)return 0;
  if(a2[j].d>worst)worst=a2[j].d;
 }
 return worst;
}
#include "hints.h"
static unsigned __stdcall second(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int n=InterlockedIncrement(&cur);if(n>=ng)break;
  int k=grouplist[n];Origin *p=orig+a1[k].parent;Board b=first_board(k);
  int j=offset[k],ply=p->ply+2;
  int hint=NONE,score[N]={0},hits=0;
  for(int w=0;w<N;w++)if(free_at(&b,w)){
   Step73 t=try_reply(q,k,b,ply,p->cap,w,hint,2);
   if(t.d){
    if(++score[t.m]>(hint==NONE?0:score[hint]))hint=t.m;
    hits++;
   }
   a2[j++]=t;
  }
  CHECK(j==offset[k+1]);
  if(hint!=NONE)for(int u=offset[k];u<j;u++)if(!a2[u].d&&a2[u].kind!=IMPOSSIBLE){
   Step73 *t=a2+u;Board c=b;put(&c,1,t->w);
   int d=use_move(q,c,ply+1,p->cap,hint,32000);
   if(d){t->m=hint;t->kind=IMMEDIATE;t->d=d;hits++;}
  }
  for(int u=offset[k];u<j;u++)if(!a2[u].d&&a2[u].kind!=IMPOSSIBLE){
   Step73 *t=a2+u;int m=suggest2[n][t->w];
   Board c=b;put(&c,1,t->w);
   if(m>=N||!free_at(&c,m))m=t->m;
   t->m=m;t->d=use_move(q,c,ply+1,p->cap,m,32000);
   if(t->d){t->kind=IMMEDIATE;hits++;}
  }
  back1[k]=backup(k);
  InterlockedExchangeAdd(&successful,hits);
  if(InterlockedIncrement(&finished)%1000==0)printf("groups %ld/%d solved leaves %ld\n",finished,ng,successful);
 }
 release(q);return 0;
}
static void calculate2(void){
 index2();order2();
 successful=0;pool(14,second);
 int pass=0,all=0,terminal=0;
 for(int n=0;n<ng;n++){
  int k=grouplist[n];back1[k]=backup(k);all+=back1[k]!=0;
  for(int j=offset[k];j<offset[k+1];j++){
   pass+=a2[j].d!=0;terminal+=a2[j].kind==IMPOSSIBLE;
  }
 }
 printf("second solved=%d missed=%d groups all=%d white_win=%d\n",pass,n2-pass,all,terminal);
}
#include "engine.h"
#include "report.h"
int main(int argc,char **argv){
 setbuf(stdout,NULL);DWORD start=GetTickCount();
 if(argc>2||(argc==2&&strcmp(argv[1],"engine"))){puts("layers73.exe [engine]");return 2;}
 CHECK(_spawnl(_P_WAIT,".\\vct.exe","vct.exe","check",NULL)==0);
 input();prepare();
 if(argc==2)find_moves();
 use_engine();calculate2();report73();
 printf("Total wall %.3f s\n",(GetTickCount()-start)/1000.);
 return 0;
}
