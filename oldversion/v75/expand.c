#define main previous73
#include "../v73/layers.c"
#undef main
#define BOOK74 "map/v74/wl_v74_h8_33_mono_fast_few_sym_same"
#define DEST75 BOOK74 "_v75"
typedef struct {U def,nullbound;int start,count,omit,missing,prior,late,worst,after,final;} Group75;
static Group75 initial[MAXO];
static int *prev75;
static int oldmap[MAXO],oldturn[MAXO],fixed[MAXO][N];
static U oldhint[MAXO][N],known[MAXO][N],src75[MAXA],best75[MAXA];
static int baseN;
static void start75(void){
 init();init_lines();restore(SRC);Plan old=read_plan(2);stems[2]=BOOK74;plan=read_plan(2);
 CHECK(plan.count==2747&&plan.used==3216&&old.count==4790);
 memset(oldhint,NONE,sizeof oldhint);memset(known,NONE,sizeof known);memset(oldmap,-1,sizeof oldmap);
 int *by=malloc((n+1)*sizeof(int));CHECK(by);memset(by,-1,(n+1)*sizeof(int));
 for(int i=0;i<plan.count;i++){
  Place s=plan.p[i];Origin *p=orig+i;Node u=db[s.source];
  p->b=turn(&u.b,inv[s.view]);p->cap=total(s.source);p->ply=u.ply;p->raw=u.raw;
  CHECK(p->cap<=33&&p->cap>=p->ply+2&&p->cap%2&&by[s.source]<0);by[s.source]=i;
  for(int j=s.first;j<s.first+s.count;j++){
   Pair e=plan.e[j];fixed[i][e.w]=e.child+1;known[i][e.w]=e.b;CHECK(total(plan.p[e.child].source)<=p->cap);
  }
  p->first=len;for(int w=0;w<N;w++)if(free_at(&p->b,w)){
   CHECK(len<MAXA);a1[len++]=(Step73){i,w,NONE,0,NO};p->num++;
  }
 }
 int mapped=0;
 for(int i=0;i<old.count;i++){
  Place s=old.p[i];int to=by[s.source];if(to<0)continue;
  int t=view_delta(s.view,plan.p[to].view);oldmap[i]=to;oldturn[i]=t;mapped++;
  for(int j=s.first;j<s.first+s.count;j++){Pair e=old.e[j];oldhint[to][rot[t][e.w]]=rot[t][e.b];}
 }
 FILE *f=openfile(BASE "_e1.tree","rb");int hd[5];CHECK(fread(hd,sizeof hd,1,f)&&hd[0]==0x7301&&hd[1]==1&&hd[3]==old.count);
 baseN=hd[2];prev75=calloc(baseN,sizeof(int));CHECK(prev75);
 for(int j=0;j<baseN;j++){
  Step73 e;CHECK(fread(&e,sizeof e,1,f)&&e.parent>=0&&e.parent<old.count);
  int i=oldmap[e.parent],t=oldturn[e.parent];if(i<0||e.m==NONE)continue;
  int w=rot[t][e.w],m=rot[t][e.m];CHECK(free_at(&orig[i].b,w)&&free_at(&orig[i].b,m));oldhint[i][w]=m;
 }
 done(f);discard(old);
 for(int i=1;i<=n;i++)if(db[i].visited){
  Node *u=db+i;int h=u->hash&(HSIZE-1);u->next=heads[h];heads[h]=i;
 }
 free(by);printf("original=%d old matches=%d defenses=%d\n",plan.count,mapped,len);
}
static int rawhint(Board b){
 Hash h={0};for(int j=0;j<N;j++)for(int c=0;c<2;c++)if(has(&b,c,j))h=add(h,c,j);
 int t,id=child(b,h,&t);if(!id)return NONE;
 Node *u=db+id;int best=INF+2,m=NONE;
 for(int j=u->first;j<u->first+u->n;j++){
  Edge e=edges[j];int d=cost(e.to);
  if(d<best&&db[e.to].v<0){best=d;m=rot[inv[t]][e.m];}
 }
 return m;
}
/* The fictitious pass consumes one ply. A real defense is always
   placed before any success can be counted. */
static int default75(Search *q,Board b,int ply,int limit,int freq[],int round,int *d){
 int m=NONE;*d=prove(q,&b,ply+1,limit,round?8000:120000,&m);
 if(*d){CHECK(m<N);return m;}
 Option list[N];int count=choices(&b,list,round?6:20);
 int high=-1,alt=NONE;
 if(freq)for(int j=0;j<N;j++)if(freq[j]>high&&freq[j]&&free_at(&b,j)){high=freq[j];alt=j;}
 if(alt<N){*d=use_move(q,b,ply+1,limit,alt,round?2000:32000);if(*d)return alt;}
 for(int k=0;k<count;k++){
  m=list[k].m;if(m==alt)continue;
  *d=use_move(q,b,ply+1,limit,m,round?500:3500);if(*d)return m;
 }
 if(alt<N)return alt;
 if(count)return list[0].m;
 for(int j=0;j<N;j++)if(free_at(&b,j))return j;
 return NONE;
}
enum{D75=10,BOOK75,OTHER75,FAILED75,ENGINE75};
static unsigned __stdcall scan75(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=plan.count)break;
  Origin *p=orig+i;Group75 *g=initial+i;int f[N]={0},nd;
  for(int w=0;w<N;w++){if(known[i][w]<N)f[known[i][w]]+=3;if(oldhint[i][w]<N)f[oldhint[i][w]]++;}
  g->def=default75(q,p->b,p->ply,p->cap,f,0,&nd);g->nullbound=nd;
  for(int k=p->first;k<p->first+p->num;k++){
   Step73 *t=a1+k;int w=t->w;Board b=p->b;put(&b,1,w);
   if(five(&b,1,w)){CHECK(!fixed[i][w]);t->kind=IMPOSSIBLE;continue;}
   int d=use_move(q,b,p->ply+1,p->cap,g->def,nd?18000:1800);
   if(d){t->m=g->def;t->d=d;t->kind=D75;continue;}
   if(fixed[i][w]){
    t->m=known[i][w];t->kind=BOOK75;t->d=use_move(q,b,p->ply+1,p->cap,t->m,32000);continue;
   }
   int m=oldhint[i][w],raw=rawhint(b);if(m>=N)m=raw;
   *t=try_reply(q,i,p->b,p->ply,p->cap,w,m,1);
   if(!t->d&&raw<N&&raw!=m){
    d=use_move(q,b,p->ply+1,p->cap,raw,32000);if(d){t->d=d;t->m=raw;}
   }
   t->kind=t->d?(t->m==g->def?D75:OTHER75):FAILED75;
   if(t->kind==FAILED75)InterlockedIncrement(&successful);
  }
  if(InterlockedIncrement(&finished)%500==0)printf("base %ld, pending %ld\n",finished,successful);
 }
 release(q);return 0;
}
static void profile(void){
 int a[20]={0},nn=0,nf=0;
 for(int k=0;k<len;k++){Step73 t=a1[k];a[t.kind]++;if(t.kind==BOOK75&&!t.d)nf++;}
 for(int i=0;i<plan.count;i++)nn+=initial[i].nullbound>0;
 printf("null VCT=%d default=%d old=%d (no local=%d) other=%d missed=%d white wins=%d\n",nn,a[D75],a[BOOK75],nf,a[OTHER75],a[FAILED75],a[IMPOSSIBLE]);
}
static void fill75(void){start75();pool(14,scan75);profile();}

static int engineCalls;
static void engines75(int budget75){
 int nt=12;group=CreateJobObjectA(NULL,NULL);CHECK(group);
 JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim={0};lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
 CHECK(SetInformationJobObject(group,JobObjectExtendedLimitInformation,&lim,sizeof lim));
 for(int i=0;i<nt;i++)launch(engines+i);
 analysis73(nt,budget75);
 for(int i=0;i<nt;i++){fputs("END\n",engines[i].in);fclose(engines[i].in);}
 for(int i=0;i<nt;i++){WaitForSingleObject(engines[i].process,3000);CloseHandle(engines[i].process);fclose(engines[i].out);}
 CloseHandle(group);
}
static void runAi(int usecache){
 ntasks=0;
 for(int k=0;k<len;k++)if(a1[k].kind==FAILED75){
  Step73 t=a1[k];Origin *p=orig+t.parent;Board b=p->b;put(&b,1,t.w);
  CHECK(ntasks<200000);tasks[ntasks++]=(Job73){b,k,t.parent,t.w,p->ply+1,p->cap,{0}};
 }
 if(!usecache)engines75(12000);
 FILE *f=openfile(DEST75 "_rapfi.csv",usecache?"r":"wb");char buf[256];
 if(usecache){CHECK(fgets(buf,sizeof buf,f));}
 else fputs("parent_id,white,black,ev,cap,rapfi_total,on_time\n",f);
 int ref=0;
 for(int j=0;j<ntasks;j++){
  Job73 *job=tasks+j;Analysis *a=&job->a;int m=a->move,d=a->mate>0?job->ply+a->mate:0;
  if(usecache){
   int id,c,ok;char ww[5],bb[5],ev[24];CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%4[^,],%4[^,],%23[^,],%d,%d,%d",&id,ww,bb,ev,&c,&d,&ok)==7);
   CHECK(id==job->id&&point(ww)==job->w&&c==job->cap&&ok==(d&&d<=c));
   CHECK(!d||(!strncmp(ev,"+M",2)&&atoi(ev+2)+job->ply==d));m=point(bb);
  }else fprintf(f,"%d,%s,%s,%s,%d,%d,%d\n",job->id,coord[job->w],coord[m],a->ev,job->cap,d,d&&d<=job->cap);
  CHECK(m>=0&&m<N&&free_at(&job->b,m));best75[job->k]=m;src75[job->k]=d;
  ref+=d>0&&d<=job->cap;
 }
 if(usecache)CHECK(fgetc(f)==EOF);
 done(f);printf("engine reference on time %d/%d\n",ref,ntasks);
}
static unsigned __stdcall retry75(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int j=InterlockedIncrement(&cur);if(j>=ntasks)break;
  Job73 job=tasks[j];Step73 *t=a1+job.k;int m=best75[job.k];
  int d=use_move(q,job.b,job.ply,job.cap,m,80000);
  if(!d){
   int other=NONE;d=prove(q,&job.b,job.ply,job.cap,80000,&other);
   if(d)m=other;
  }
  t->m=m;t->d=d;
  if(d)t->kind=m==initial[t->parent].def?D75:ENGINE75;
 }
 release(q);return 0;
}

static Group75 *ex;
static U (*prior2)[N];
static void add75(void){
 for(int k=0;k<len;k++)if(a1[k].kind==BOOK75)a1[k].d=orig[fixed[a1[k].parent][a1[k].w]-1].cap;
 index2();ex=calloc(len,sizeof *ex);prior2=malloc((ng+1)*sizeof *prior2);CHECK(ex&&prior2);memset(prior2,NONE,(ng+1)*sizeof *prior2);
 int *which=calloc(len,sizeof(int));CHECK(which);
 for(int h=0;h<ng;h++)which[grouplist[h]]=h+1;
 FILE *f=openfile(BASE "_e1.tree","rb");int hd[5];CHECK(fread(hd,sizeof hd,1,f)&&hd[2]==baseN);
 for(int j=0;j<baseN;j++){
  Step73 e;CHECK(fread(&e,sizeof e,1,f));int i=oldmap[e.parent],t=oldturn[e.parent];if(i<0||e.m>=N)continue;
  int w=rot[t][e.w],m=rot[t][e.m];Origin p=orig[i];
  for(int k=p.first;k<p.first+p.num;k++)if(which[k]&&a1[k].w==w&&a1[k].m==m){prev75[j]=8*which[k]+t;break;}
 }
 done(f);free(which);
 f=openfile(BASE "_e1_e2.tree","rb");CHECK(fread(hd,sizeof hd,1,f)&&hd[0]==0x7301&&hd[1]==2);
 int count=0;
 for(int j=0;j<hd[2];j++){
  Step73 e;CHECK(fread(&e,sizeof e,1,f)&&e.parent>=0&&e.parent<baseN);
  int b=prev75[e.parent];if(!b||e.m>=N)continue;
  prior2[b/8-1][rot[b%8][e.w]]=rot[b%8][e.m];count++;
 }
 done(f);printf("previous second hints %d\n",count);
}
static unsigned __stdcall deepen75(void *arg){
 (void)arg;Search *q=workspace(),*nil=workspace();
 for(;;){
  int h=InterlockedIncrement(&cur);if(h>=ng)break;
  int k=grouplist[h];Origin *p=orig+a1[k].parent;Group75 *g=ex+k;
  Board b=first_board(k);int ply=p->ply+2,c=p->cap,nd,freq[N]={0};
  for(int w=0;w<N;w++)if(prior2[h][w]<N)freq[prior2[h][w]]++;
  g->def=default75(nil,b,ply,c,freq,1,&nd);g->nullbound=nd;
  int j=offset[k];
  for(int w=0;w<N;w++)if(free_at(&b,w)){
   Step73 *t=a2+j++;*t=(Step73){k,w,NONE,0,IMPOSSIBLE};
   Board z=b;put(&z,1,w);if(five(&z,1,w))continue;
   int d=0,m=g->def;
   if(w!=m){
    Board v=z;put(&v,0,m);
    if(nd&&replay_win(&nil->tr,&v,1,nil->vct,nd-ply-2))d=nd;
    if(!d)d=prove(q,&v,ply+2,c,nd?5000:500,NULL);
   }
   if(d){t->d=d;t->m=m;t->kind=D75;g->omit++;continue;}
   int x=prior2[h][w];if(x>=N)x=rawhint(z);
   if(x<N&&x!=m&&free_at(&z,x))d=use_move(q,z,ply+1,c,x,4500);
   if(d)m=x;
   else{
    int best=NONE;d=prove(q,&z,ply+1,c,nd?12000:2000,&best);
    if(d)m=best;
    else{
     Option a[N];int nc=choices(&z,a,nd?7:5);m=x;
     for(int l=0;l<nc;l++){
      int u=a[l].m;if(u==x||u==g->def)continue;
      if(m==NONE)m=u;
      d=use_move(q,z,ply+1,c,u,nd?300:150);if(d){m=u;break;}
     }
     if(m==NONE)for(int y=0;y<N;y++)if(free_at(&z,y)){m=y;break;}
    }
   }
   CHECK(m<N&&free_at(&z,m));t->m=m;t->d=d;t->kind=d?(m==g->def?D75:OTHER75):FAILED75;
   if(t->kind==D75)g->omit++;
  }
  CHECK(j==offset[k+1]);back1[k]=backup(k);
  if(back1[k])InterlockedIncrement(&successful);
  if(InterlockedIncrement(&finished)%1000==0)printf("expanded %ld/%d solved %ld\n",finished,ng,successful);
 }
 release(q);release(nil);return 0;
}
static void expand75(void){
 successful=0;pool(14,deepen75);
 int d=0,zero=0,allok=0;
 for(int j=0;j<n2;j++){d+=a2[j].kind==D75;zero+=!a2[j].d;}
 for(int h=0;h<ng;h++){int k=grouplist[h];back1[k]=backup(k);allok+=!!back1[k];}
 printf("expanded default=%d exceptions=%d pending=%d closed=%d\n",d,n2-d,zero,allok);
}

static int pass1[MAXA],firstid[MAXA],treebound[MAXO],seen75[MAXO];
static int complete75(int i){
 if(seen75[i])return treebound[i];
 seen75[i]=1;
 Origin p=orig[i];int worst=0;
 for(int k=p.first;k<p.first+p.num;k++){
  Step73 t=a1[k];int d=back1[k];
  if(t.kind==BOOK75){
   int u=fixed[i][t.w]-1;CHECK(u>=0&&orig[u].ply==p.ply+2);
   d=pass1[k]&&pass1[k]<=orig[u].cap?pass1[k]:complete75(u);
  }
  if(!d)return 0;
  CHECK(d<=p.cap);if(d>worst)worst=d;
 }
 return treebound[i]=worst;
}
static const char *xy(int m){return m<N?coord[m]:"";}
static int audit75(Board b,int ply,int c,int parent,int start,int end,Step73 *a,Group75 *g){
 int j=start,miss=0,worst=0,omit=0;
 CHECK(end-start==N-ply&&g->def<N&&free_at(&b,g->def));
 CHECK(!g->nullbound||(g->nullbound>=ply+2&&g->nullbound<=c));
 for(int w=0;w<N;w++)if(free_at(&b,w)){
  Step73 t=a[j++];CHECK(t.parent==parent&&t.w==w);
  Board z=b;put(&z,1,w);
  if(five(&z,1,w)){CHECK(t.m==NONE&&!t.d&&t.kind==IMPOSSIBLE);miss++;continue;}
  CHECK(t.m<N&&free_at(&z,t.m));
  if(t.kind==D75){CHECK(t.m==g->def&&t.d);omit++;}
  if(!t.d)miss++;
  else{CHECK(t.d<=c&&t.d>=ply+2&&(t.d&1));if(t.d>worst)worst=t.d;}
 }
 CHECK(j==end);g->omit=omit;g->missing=miss;g->worst=miss?0:worst;g->count=end-start;
 return g->worst;
}
typedef struct {int parent,link;U w,b,cap,kind,status,proof,def,pass;} Record75;
static void serialize75(FILE *f,int parent,int link,int w,int b,int cap75,int kind,int state,int d,int def,int pass){
 Record75 rec={parent,link,w,b,cap75,kind,state,d,def,pass};
 CHECK(sizeof rec==16&&fwrite(&rec,sizeof rec,1,f)==1);
}
static void output75(void){
 int a=0,b=0,old=0,fail=0,firstok=0,finish=0,strict=0,secondmiss=0,early=0,raised=0,occupied=0,occupied2=0;
 int nd1=0,nd2=0,extra=0;
 for(int k=0;k<len;k++){
  if(a1[k].kind!=D75)firstid[k]=plan.count+a++;
  if(a1[k].kind==BOOK75)old++;
  if(!a1[k].d)fail++;
  if(!back1[k])finish++;
 }
 for(int j=0;j<n2;j++){b+=a2[j].kind!=D75;secondmiss+=!a2[j].d;}
 FILE *out=openfile(DEST75 ".csv","wb"),*f=openfile(DEST75 "_fill.csv","wb"),*s=openfile(DEST75 "_fill_e1.csv","wb");
 FILE *pend=openfile(DEST75 "_pending.csv","wb"),*tr=openfile(DEST75 "_fill_e1.tree","wb");
 int hd[]={0x7501,plan.count,a,b,len,n2};CHECK(fwrite(hd,sizeof hd,1,tr)==1);
 fputs("id,source_index,ply,black,white,cap,original_status,default_black,null_bound,legal_white,default_omitted,explicit,missing_before,missing_after,coverage_before,coverage_after,strict_total,status\n",out);
 const char *head="id,parent_id,white,black,ply,cap,book_child,method,status_before,status,total_bound,default_black,null_bound,legal_white,default_omitted,explicit,missing_after,direct_vct_total\n";
 fputs(head,f);fputs(head,pend);
 fputs("id,parent_id,white,black,ply,cap,status,total_bound\n",s);
 for(int i=0;i<plan.count;i++){
  Origin p=orig[i];Group75 *g=initial+i;
  audit75(p.b,p.ply,p.cap,i,p.first,p.first+p.num,a1,g);
  int unresolved=0;char black[800]="",white[800]="";
  for(int m=0;m<N;m++)for(int col=0;col<2;col++)if(has(&p.b,col,m))strcat(col?white:black,coord[m]);
  for(int k=p.first;k<p.first+p.num;k++){
   unresolved+=!back1[k];occupied+=a1[k].w==g->def;
  }
  int after=unresolved?99:g->missing?1:0,proof=complete75(i);
  firstok+=!g->missing;early+=!unresolved;raised+=after==1;strict+=!!proof;nd1+=!!g->nullbound;
  fprintf(out,"%d,%d,%d,%s,%s,%d,0,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,p.raw,p.ply,black,white,p.cap,xy(g->def),g->nullbound,g->count,g->omit,g->count-g->omit,g->missing,unresolved,g->missing?99:0,after,proof,after==1?1:0);
  serialize75(tr,-1,p.raw,NONE,NONE,p.cap,0,after,proof,g->def,g->nullbound);
 }
 for(int k=0;k<len;k++){
  Step73 t=a1[k];if(t.kind==D75)continue;
  Origin p=orig[t.parent];Group75 *g=ex+k;int link=t.kind==BOOK75?fixed[t.parent][t.w]-1:-1;
  if(offset[k+1]>offset[k]){
   CHECK(!t.d&&t.kind==FAILED75&&p.ply+4<=p.cap);
   CHECK(audit75(first_board(k),p.ply+2,p.cap,k,offset[k],offset[k+1],a2,g)==back1[k]);
   nd2+=!!g->nullbound;
  }else{g->def=NONE;CHECK(t.d==back1[k]);}
  int st=t.d?0:back1[k]?1:99;
  const char *how=link>=0?"BOOK":t.kind==IMPOSSIBLE?"WHITE_WIN":t.kind==ENGINE75?"RECHECK_VCT":t.d?"VCT":"EXPAND";
  for(int r=0;r<(st==99?2:1);r++)
   fprintf(r?pend:f,"%d,%d,%s,%s,%d,%d,%d,%s,%d,%d,%d,%s,%d,%d,%d,%d,%d,%d\n",firstid[k],t.parent,coord[t.w],xy(t.m),p.ply+2-(t.m==NONE),p.cap,link,how,t.d?0:99,st,back1[k],xy(g->def),g->nullbound,g->count,g->omit,g->count-g->omit,g->missing,pass1[k]);
  serialize75(tr,t.parent,link,t.w,t.m,p.cap,t.kind,st,back1[k],g->def,g->nullbound);
 }
 for(int j=0;j<n2;j++){
  Step73 t=a2[j];int k=t.parent,c=orig[a1[k].parent].cap;
  occupied2+=t.w==ex[k].def;if(t.kind==D75)continue;
  int id=plan.count+a+extra++;CHECK(firstid[k]>=plan.count);
  fprintf(s,"%d,%d,%s,%s,%d,%d,%d,%d\n",id,firstid[k],coord[t.w],xy(t.m),orig[a1[k].parent].ply+4-(t.m==NONE),c,t.d?1:99,t.d);
  serialize75(tr,firstid[k],-1,t.w,t.m,c,t.kind,t.d?1:99,t.d,NONE,0);
 }
 done(tr);done(out);done(f);done(s);done(pend);
 CHECK(extra==b&&occupied==plan.count&&occupied2==ng);
 FILE *sum=openfile(DEST75 "_summary.csv","wb");
 fputs("stage,parents,pass_solved,legal_white,default_omitted,explicit,book_references,verified_exceptions,pending_before,pending_final,parents_covered_before,parents_covered_final\n",sum);
 fprintf(sum,"fill,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",plan.count,nd1,len,len-a,a,old,a-old-fail,fail,finish,firstok,early);
 fprintf(sum,"expand1,%d,%d,%d,%d,%d,0,%d,%d,%d,0,%d\n",ng,nd2,n2,n2-b,b,b-secondmiss,secondmiss,secondmiss,fail-finish);
 done(sum);
 printf("initial=%d defaults=%d book=%d alternate=%d pending=%d final=%d\n",len,len-a,old,a-old-fail,fail,finish);
 printf("expanded=%d defaults=%d other=%d missed=%d closed=%d\n",n2,n2-b,b-secondmiss,secondmiss,fail-finish);
 printf("coverage %d -> %d (+%d); strict without assumptions=%d root_total=%d\n",firstok,early,raised,strict,treebound[0]);
}

static int *engine2;
static void extra_engine(int cached){
 engine2=calloc(n2+1,sizeof(int));CHECK(engine2);ntasks=0;
 for(int h=0;h<ng;h++){
  int k=grouplist[h],missing=0;Origin p=orig[a1[k].parent];
  for(int j=offset[k];j<offset[k+1];j++)missing+=!a2[j].d;
  if(!missing||missing>2)continue;
  for(int j=offset[k];j<offset[k+1];j++)if(!a2[j].d&&a2[j].kind!=IMPOSSIBLE){
   Board c=first_board(k);put(&c,1,a2[j].w);CHECK(ntasks<200000);
   tasks[ntasks++]=(Job73){c,j,k,a2[j].w,p.ply+3,p.cap,{0}};
  }
 }
 printf("second engine jobs %d\n",ntasks);
 if(!cached)engines75(10000);
 FILE *f=openfile(DEST75 "_fill_e1_rapfi.csv",cached?"r":"wb");char buf[256];
 if(cached){CHECK(fgets(buf,sizeof buf,f));}else fputs("origin_id,white1,black1,white2,black2,ev,cap,rapfi_total,on_time\n",f);
 for(int j=0;j<ntasks;j++){
  Job73 job=tasks[j];Step73 t=a1[job.id];Analysis a=job.a;int m=a.move,d=a.mate>0?a.mate+job.ply:0;
  if(cached){
   int i,c,ok;char w[5],b[5],ww[5],bb[5],ev[24];
   CHECK(fgets(buf,sizeof buf,f)&&sscanf(buf,"%d,%4[^,],%4[^,],%4[^,],%4[^,],%23[^,],%d,%d,%d",&i,w,b,ww,bb,ev,&c,&d,&ok)==9);
   CHECK(i==t.parent&&point(w)==t.w&&point(b)==t.m&&point(ww)==job.w&&c==job.cap&&ok==(d&&d<=c));
   CHECK(!d||(!strncmp(ev,"+M",2)&&atoi(ev+2)+job.ply==d));m=point(bb);
  }else fprintf(f,"%d,%s,%s,%s,%s,%s,%d,%d,%d\n",t.parent,coord[t.w],coord[t.m],coord[job.w],coord[m],a.ev,job.cap,d,d&&d<=job.cap);
  CHECK(m>=0&&m<N&&free_at(&job.b,m));engine2[job.k]=m+1;
 }
 if(cached)CHECK(fgetc(f)==EOF);
 done(f);
}
static unsigned __stdcall extra_search(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int h=InterlockedIncrement(&cur);if(h>=ng)break;
  int k=grouplist[h];if(back1[k])continue;
  Origin p=orig[a1[k].parent];Board b=first_board(k);
  int freq[N]={0},popular=NONE,nok=0;
  for(int j=offset[k];j<offset[k+1];j++)if(a2[j].d){
   nok++;int m=a2[j].m;if(++freq[m]>(popular==NONE?0:freq[popular]))popular=m;
  }
  if(nok<100)continue;
  for(int j=offset[k];j<offset[k+1];j++){
   Step73 *t=a2+j;if(t->d||t->kind==IMPOSSIBLE)continue;
   Board c=b;put(&c,1,t->w);int ai=engine2[j]-1;
   int cand[4]={ex[k].def,ai,t->m,popular};
   int d=0,m=NONE;
   for(int r=0;r<4&&!d;r++){
    m=cand[r];if(m<0||m==NONE||!free_at(&c,m))continue;
    int repeat=0;for(int v=0;v<r;v++)repeat|=cand[v]==m;if(repeat)continue;
    d=use_move(q,c,p.ply+3,p.cap,m,ai>=0?48000:16000);
   }
   if(!d)d=prove(q,&c,p.ply+3,p.cap,ai>=0?48000:20000,&m);
   if(d){CHECK(m>=0&&m<N);t->m=m;t->d=d;t->kind=m==ex[k].def?D75:OTHER75;}
   else if(ai>=0)t->m=ai;
  }
  back1[k]=backup(k);
 }
 release(q);return 0;
}
/* v82: historical reference only. Do not export unverified candidate moves. */
#ifndef FORENSIC82
int main(void){
 fputs("Retired by v82: unchecked candidates are unsafe. Use the v74 baseline.\n",stderr);
 return 2;
}
#endif
#if 0
int historical75(int argc,char **argv){
 setbuf(stdout,NULL);int cached=argc==1;
 if(argc>2||(argc==2&&strcmp(argv[1],"engine"))){puts("expand75.exe [engine]");return 2;}
 fill75();runAi(cached);pool(14,retry75);profile();
 for(int k=0;k<len;k++)pass1[k]=a1[k].d;
 add75();expand75();extra_engine(cached);pool(14,extra_search);output75();return 0;
}
#endif
