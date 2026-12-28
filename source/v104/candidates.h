#define LIBSECOND
#include "second.c"
#define MAXB4 35000
typedef struct {int id,t,origin,move,tid,depth,weight; long at,end;} Source4;
static Source4 src4[MAXB4];
static int top4,byTrial4[JOB4],extra4[JOB4],nested4[40000],one4[JOB4],np4,nm4;
static Answer direct4[JOB4];
static int tailfile4[JOB4],aid4[40000],aidB4[40000],assistid4[JOB4],secondid4[80000];
static Remedy other4[40000];static Hole4 again4[40000];
static volatile LONG proof4,peak4;
static void replay4(FILE *pf,Trace *tr,int t,int w,Board b,int ply,int m,int d,int kind,int us,int tree){
 CHECK(d>=ply&&d<=33&&d%2&&kind>=1&&kind<=3&&m<N&&us>=0&&us<=100000);
 put(&b,0,m);CHECK(!!five(&b,0,m)==(kind==1)&&(d==ply)==(kind==1));
 for(;;){LONG prev=peak4;if(us<=prev||InterlockedCompareExchange(&peak4,us,prev)==prev)break;}
 InterlockedIncrement(&proof4);
 if(kind==1){CHECK(tree==1);return;}int anchor;
 CHECK(fread(&anchor,4,1,pf)==1&&anchor==t&&get83(pf)==w&&get83(pf)==kind&&get83(pf)==d);
 tr->n=0;tr->last=decode83(pf,tr,d-ply,1);CHECK(1+tree_size(tr,tr->last)==tree&&replay_win(tr,&b,1,kind-2,d-ply));
}
static void readaux4(void){
 loadfixed();np4=nh4;nh4=0;moreload4();nm4=nh4;memcpy(again4,holes4,sizeof(again4));nh4=0;holesload4();CHECK(nh4==np4);
 for(int k=0;k<np4;k++)if(!assistid4[holes4[k].t])assistid4[holes4[k].t]=k+1;
 for(int k=0;k<nm4;k++)if(!secondid4[again4[k].t])secondid4[again4[k].t]=k+1;
 Trace tr={0};tr.active=1;int n=0,nt=0,good=0;
 for(int k=0;k<20;k++){
  char name[128],line[512],*v[24];
  sprintf(name,D4 "tail_%02d.csv",k);FILE *f=openfile(name,"rb");sprintf(name,D4 "tail_%02d.proof",k);FILE *pf=openfile(name,"rb");
  while(fgets(line,sizeof line,f)){
   CHECK(fields76(line,v)==8);int t=atoi(v[0]);Trial a=jobs4[t];CHECK(!direct4[t].total);
   Answer z={atoi(v[1]),atoi(v[2]),atoi(v[3]),atoi(v[6]),atoi(v[5]),atoi(v[4]),0};
   replay4(pf,&tr,t,a.w,a.b,a.ply,z.move,z.total,z.kind,z.us,z.tree);direct4[t]=z;tailfile4[t]=k;nt++;
  }CHECK(fgetc(pf)==EOF);done(f);done(pf);
  for(int sub=0;sub<=1;sub++){
   const char *tag=sub?"second":"assist";
   sprintf(name,D4 "%s_%02d.csv",tag,k);f=openfile(name,"rb");sprintf(name,D4 "%s_%02d.proof",tag,k);pf=openfile(name,"rb");
   sprintf(name,D4 "%s_%02d.csv",sub?"query":"engine",k);FILE *lf=openfile(name,"rb");int id,t,w,m,d,h,us,tree,hm;
   while(fgets(line,sizeof line,f)){
    CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d",&id,&t,&w,&m,&d,&h,&us,&tree,&hm)==9);
    CHECK(id>=0&&id<(sub?nm4:np4));Hole4 u=sub?again4[id]:holes4[id];CHECK(t==u.t&&w==u.w);n++;
    int *marker=(sub?aidB4:aid4)+id;CHECK(!*marker);*marker=k+1;
    if(sub)other4[id]=(Remedy){!!d,m,h,d,us,tree,hm};
    if(!d){CHECK(!h);continue;}good++;
    Board b=sub?sub4[t].b:jobs4[t].b;int ply=(sub?sub4[t].ply:jobs4[t].ply)+2;
    put(&b,0,u.m);put(&b,1,w);CHECK(!five(&b,1,w)&&d>=ply&&d<=33&&d%2&&free_at(&b,m));
    if(h==4){
     put(&b,0,m);CHECK(!five(&b,0,m)&&d>ply);int ok=0;
     while(fgets(line,sizeof line,lf)){
      CHECK(fields76(line,v)==11);if(atoi(v[0])!=id||atoi(v[1])!=m||atoi(v[6])!=d)continue;
      char *end;int x=atoi(v[7]);CHECK(atoi(v[2])==ply&&atoi(v[3])==33&&v[5][0]=='-'&&v[5][1]=='M'&&strtol(v[5]+2,&end,10)==d-ply&&!*end);
      CHECK(x>=0&&x<N&&atoi(v[8])==x&&free_at(&b,x));ok=1;break;
     }CHECK(ok);
    }else replay4(pf,&tr,t,w,b,ply,m,d,h,us,tree);
   }
   CHECK(fgetc(pf)==EOF);done(f);done(pf);done(lf);
  }
 }
 free(tr.v);CHECK(n==np4+nm4);printf("replayed direct=%d auxiliary=%d/%d\n",nt,good,n);
}
static Vertex *raw4;
static void readplans4(void){
 raw4=calloc(MAXB4,sizeof(Vertex));int *to=calloc(MAXB4*N,4);CHECK(raw4&&to);
 for(int sub=1;sub>=0;sub--)for(int h=0;h<20;h++){
  char name[128],line[512];sprintf(name,D4 "%s_%02d.csv",sub?"sub":"cover",h);FILE *f=openfile(name,"rb");
  int id,m,miss,num;long at,end;
  while(fgets(line,sizeof line,f)){
   CHECK(sscanf(line,"%d,%d,%d,%d,%ld,%ld",&id,&m,&miss,&num,&at,&end)==6);
   int t=sub?sub4[id].t:id;int origin=sub?(sub4[id].origin?2:1):0;
   int ix=++top4;CHECK(ix<MAXB4);
   src4[ix]=(Source4){id,t,origin,m,h,jobs4[t].depth,jobs4[t].weight,at,end};
   int *slot=origin==2?&nested4[sub4[id].id]:origin?extra4+t:byTrial4+t;
   CHECK(!*slot);*slot=ix;Vertex *p=raw4+ix;
   p->ply=sub?sub4[id].ply:jobs4[t].ply;p->active=1;p->b=sub?sub4[id].b:jobs4[t].b;put(&p->b,0,m);p->to=to+ix*N;
   CHECK(num==N-p->ply&&!five(&p->b,0,m));p->inc=miss;
  }done(f);
 }
 printf("candidate boards=%d\n",top4);
}
static unsigned __stdcall verifyplans4(void *arg){
 int k=(int)(intptr_t)arg;Trace tr={0};tr.active=1;FILE *pf[2];char name[128];
 for(int sub=0;sub<=1;sub++){sprintf(name,D4 "%s_%02d.proof",sub?"sub":"cover",k);pf[sub]=openfile(name,"rb");}
 for(int j=1;j<=top4;j++){
  Source4 a=src4[j];if(a.tid!=k)continue;Vertex *p=raw4+j;int sub=a.origin!=0;
  int id=a.id;FILE *f=pf[sub];CHECK(ftell(f)==a.at);
  int mx=0,miss=0;
  for(int x=0;x<N-p->ply;x++){
   int w=get83(f),m=get83(f),kind=get83(f),d=get83(f),us,tree;
   CHECK(fread(&us,4,1,f)==1&&fread(&tree,4,1,f)==1&&w<N&&!p->kind[w]);Board b=p->b;put(&b,1,w);CHECK(!five(&b,1,w));
   if(kind)replay4(f,&tr,id,w,b,p->ply+2,m,d,kind,us,tree);
   else{
    CHECK(m==NONE&&!d);miss++;int pos=sub?secondid4[id]:assistid4[id];CHECK(pos>0);int h=pos-1;Hole4 *list=sub?again4:holes4;
    while(h<(sub?nm4:np4)&&list[h].t==id&&list[h].w!=w)h++;
    CHECK(h<(sub?nm4:np4)&&list[h].t==id&&list[h].w==w&&list[h].m==a.move);
    Remedy r=sub?other4[h]:fixed4[h];int child=sub?0:nested4[h];
    if(child&&(!r.ok||r.kind==4)){p->to[w]=child;p->kind[w]=8;continue;}
    if(!r.ok){p->active=0;p->kind[w]=255;continue;}
    m=r.m;kind=r.kind;d=r.d;if(kind==4)p->cost++;
   }
   CHECK(m<N&&free_at(&b,m));p->kind[w]=kind;p->m[w]=m;p->d[w]=d;if(d>mx)mx=d;
  }
  CHECK(miss==p->inc&&ftell(f)==a.end);p->mx=mx;
 }
 for(int sub=0;sub<=1;sub++){CHECK(fgetc(pf[sub])==EOF);done(pf[sub]);}
 free(tr.v);return 0;
}
static void candidates4(void){
 readaux4();readplans4();workers96(verifyplans4);
 int all=0,mixed=0,strict=0,nested=0,ok=0;
 for(int j=1;j<=top4;j++){
  Vertex *p=raw4+j;Source4 a=src4[j];int height=1;
  if(!p->active)continue;
  for(int w=0;w<N;w++)if(p->to[w]){
   CHECK(a.origin==0);int s=p->to[w];Vertex *q=raw4+s;CHECK(s<j&&src4[s].origin==2);height=2;
   if(!q->active){p->active=0;break;}
   Board b=p->b;put(&b,1,w);put(&b,0,src4[s].move);CHECK(same(&b,&q->b));p->m[w]=src4[s].move;p->d[w]=q->mx;
   p->cost+=q->cost;if(p->mx<q->mx)p->mx=q->mx;
  }
  if(!p->active)continue;
  if(a.origin==2){if(p->cost&&a.depth!=2)p->active=0;continue;}
  all++;
  if(p->cost&&(height!=a.depth||p->cost>=a.weight)){p->active=0;continue;}
  int t=a.t,h=one4[t];if(!h||p->cost<raw4[h].cost||(p->cost==raw4[h].cost&&p->mx<raw4[h].mx))one4[t]=j;
 }
 for(int t=0;t<nums4;t++)if(one4[t]&&!direct4[t].total){
  Vertex *p=raw4+one4[t];if(p->cost)mixed++;else strict++;
  for(int w=0;w<N;w++)nested+=p->to[w]>0;ok+=jobs4[t].depth==1&&jobs4[t].weight>=100;
 }
 printf("ready=%d strict=%d mixed=%d children=%d high=%d verified=%ld max_us=%ld\n",all,strict,mixed,nested,ok,proof4,peak4);
}

