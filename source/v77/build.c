#define main old_main73
#include "../v73/layers.c"
#undef main
#include "format.h"
typedef struct {int parent,link;U w,b,cap,kind,status,d,def,pass;} Old;
static Old *old;
static int total75,orig75,first75,ex75[MAXID][N],bookid[3000][N];
static U wcap[3000][N],bookb[3000][N];
static Board baseboard[3000];
static int queue77[MAXID],nq,nbeg,nend;
static volatile LONG hits,tries,skips;
static void read75(void){
 FILE *f=openfile(PREFIX "_fill_e1.tree","rb");int hd[6];
 CHECK(fread(hd,sizeof hd,1,f)==1&&hd[0]==0x7501&&hd[1]==2747);
 orig75=hd[1];first75=orig75+hd[2];total75=first75+hd[3];
 CHECK(first75<MAXID&&total75==206785&&sizeof(Old)==16);
 old=calloc(total75,sizeof *old);CHECK(old&&fread(old,sizeof *old,total75,f)==(size_t)total75&&fgetc(f)==EOF);done(f);
 for(int i=orig75;i<total75;i++){
  Old a=old[i];CHECK(a.parent>=0&&a.parent<i&&a.parent<first75&&a.w<N&&a.b<N&&!ex75[a.parent][a.w]);ex75[a.parent][a.w]=i;
 }
 char buf[4096];f=openfile(PREFIX ".csv","r");CHECK(fgets(buf,sizeof buf,f));
 for(int i=0;i<orig75;i++){
  CHECK(fgets(buf,sizeof buf,f)&&atoi(buf)==i);char *s=buf;
  for(int j=0;j<3;j++){s=strchr(s,',');CHECK(s);s++;}
  for(int k=0;k<2;k++){
   while(*s!=','){
    int x=*s++-'a',y=0;while(isdigit((unsigned char)*s))y=10*y+*s++-'0';
    CHECK(x>=0&&x<15&&y>=1&&y<=15);put(baseboard+i,k,x+15*(y-1));
   }s++;
  }
  CHECK(atoi(s)==old[i].cap);
 }
 done(f);f=openfile("map/wl_v74_moves.csv","r");CHECK(fgets(buf,sizeof buf,f));int count=0;
 while(fgets(buf,sizeof buf,f)){
  char w[6],b[6];int i,j,c,l,d;
  CHECK(sscanf(buf,"%d,%*d,%*[^,],%d,%5[^,],%*d,%d,%5[^,],%*d,%d,%d",&i,&c,w,&l,b,&d,&j)==7);
  int x=pt77(w),y=pt77(b);CHECK(i>=0&&i<orig75&&j>0&&j<orig75&&x<N&&y<N&&old[i].cap==c&&old[j].cap==d&&d<=l&&l<=c&&!wcap[i][x]);
  wcap[i][x]=l;bookid[i][x]=j;bookb[i][x]=y;count++;
 }done(f);CHECK(count==3216);
}
static void encode77(Bytes *p,Trace *t,int head){
 int n=0;for(int j=head;j;j=t->v[j].next)n++;add77(p,n);
 for(int j=head;j;j=t->v[j].next){
  Step w=t->v[j];CHECK(w.child);Step b=t->v[w.child];CHECK(!b.next&&b.move<N);
  add77(p,w.move);add77(p,b.move);encode77(p,t,b.child);
 }
}
static int pack77(State77 *s,Search *q,int d){
 Bytes p={0};p.d=d;p.mode=q->vct;encode77(&p,&q->tr,q->tr.last);
 for(int j=0;j<s->nt;j++){
  Bytes a=s->pkt[j];if(a.mode==p.mode&&a.d==d&&a.n==p.n&&!memcmp(a.p,p.p,p.n)){free(p.p);return j;}
 }
 CHECK(s->nt<N);s->pkt[s->nt]=p;return s->nt++;
}
static int rotate77(Board b,Board c){for(int r=0;r<8;r++){Board q=turn(&b,r);if(same(&q,&c))return r;}return -1;}
static int slots77[65536],next77[MAXID];
static void attach77(int id,Board b,int ply,int c,Answer *a){
 CHECK(id>=0&&id<first75&&ply<33&&c>=ply+2&&c<=33);
 if(id<orig75){CHECK(old[id].cap==c);int t=rotate77(b,baseboard[id]);CHECK(t>=0);if(a)a->tr=t;b=baseboard[id];}
 else{
  Hash h={0};for(int m=0;m<N;m++)for(int k=0;k<2;k++)if(has(&b,k,m))h=add(h,k,m);
  int slot=(h.h[smallest(h)]^c)&65535;
  for(int j=slots77[slot];j;j=next77[j])if(state[j]->limit==c){
   int t=rotate77(b,state[j]->board);if(t>=0){a->ref=j;a->tr=t;return;}
  }
  next77[id]=slots77[slot];slots77[slot]=id;
 }
 if(state[id]){CHECK(state[id]->limit==c&&same(&b,&state[id]->board));return;}
 State77 *s=calloc(1,sizeof *s);CHECK(s);state[id]=s;
 s->board=b;s->depth=ply;s->limit=c;s->def=old[id].def;s->used=N-ply;
 s->edge=calloc(s->used,sizeof *s->edge);s->pkt=calloc(N,sizeof *s->pkt);CHECK(s->edge&&s->pkt);
 queue77[nq++]=id;
}
static int binding(int i,int w,int m){
 int limit=state[i]->limit;
 if(i<orig75&&wcap[i][w]){
  limit=wcap[i][w];if(m==bookb[i][w])limit=old[bookid[i][w]].cap;
 }
 return limit;
}
static unsigned __stdcall work77(void *arg){
 (void)arg;Search *q=workspace(),*nil=workspace();int good=0,gaps=0,calls=0;
 for(;;){
  int index=nbeg+InterlockedIncrement(&cur);if(index>=nend)break;
  int i=queue77[index];State77 *s=state[i];int ply=s->depth+2,cap77=s->limit;
  Board b=s->board;int def=s->def,last=-1,nd=0;
  if(def<N&&free_at(&b,def)){
   Board tmp=b;put(&tmp,0,def);nd=prove(nil,&tmp,ply,cap77,24000,NULL);
  }
  int pos=0;
  for(int w=0;w<N;w++)if(free_at(&b,w)){
   Answer *a=s->edge+pos++;a->w=w;
   int ex=ex75[i][w],m=ex?old[ex].b:def;
   Board z=b;put(&z,1,w);a->limit=cap77;
   if(five(&z,1,w)){a->type=LOST;a->b=NONE;continue;}
   CHECK(m<N&&free_at(&z,m));a->b=m;
   int link=0;
   if(i<orig75&&bookid[i][w]&&bookb[i][w]==m)link=bookid[i][w];
   else if(ex&&ex<first75&&old[ex].def<N)link=ex;
   int c=binding(i,w,m);a->limit=c;CHECK(c>=ply);
   Board v=z;put(&v,0,m);
   if(five(&v,0,m)){a->type=DONE5;continue;}
   /* Every parent uses the same full white expansion and default trial. */
   int dc=binding(i,w,def);
   if(def<N&&w!=def&&nd&&nd<=dc&&free_at(&z,def)){
    Board trial=z;put(&trial,0,def);
    if(replay_win(&nil->tr,&trial,1,nil->vct,nd-ply)){
     a->b=def;a->limit=dc;
    if(last<0)last=pack77(s,nil,nd);
    a->type=CERT;a->ref=last;good++;continue;
    }
   }
   if(m!=def&&def<N&&free_at(&z,def)){
    Board trial=z;put(&trial,0,def);
    int d=prove(q,&trial,ply,dc,nd?1500:256,NULL);
    if(d){
     a->b=def;a->limit=dc;
     if(d==ply)a->type=DONE5;else{a->ref=pack77(s,q,d);a->type=CERT;}
     good++;continue;
    }
   }
   int prior=ex&&old[ex].status==99;
   int effort=prior?(s->depth<5?512:5000):50000;
   int d=prove(q,&v,ply,c,effort,NULL);calls++;
   if(d){a->ref=pack77(s,q,d);a->type=CERT;good++;continue;}
   if(link&&c>=ply+2){a->ref=link;a->type=CHILD;continue;}
   /* Re-test the attack after a real defense. A new black move still
      has to fit the applicable per-edge deadline. */
   int alt=NONE;int lim=i<orig75&&wcap[i][w]?wcap[i][w]:cap77;
   if(!prior||s->depth>=5){
    d=prove(q,&z,ply-1,lim,prior?3000:80000,&alt);
    if(d&&alt<N&&d<=binding(i,w,alt)){
     a->b=alt;a->limit=binding(i,w,alt);
     if(five(&z,0,alt))a->type=DONE5;else{a->ref=pack77(s,q,d);a->type=CERT;}good++;continue;
    }
   }
   if(i<orig75&&bookid[i][w]&&old[bookid[i][w]].cap>=ply+2){
    a->b=bookb[i][w];a->ref=bookid[i][w];a->limit=old[a->ref].cap;a->type=CHILD;continue;
   }
   gaps++;
  }
  CHECK(pos==s->used);
 }
 InterlockedExchangeAdd(&hits,good);InterlockedExchangeAdd(&tries,calls);InterlockedExchangeAdd(&skips,gaps);
 release(q);release(nil);return 0;
}
static void build77(void){
 Board b={0};put(&b,0,112);attach77(0,b,1,33,NULL);
 while(nbeg<nq){
  nend=nq;pool(12,work77);
  for(int h=nbeg;h<nend;h++){
   int i=queue77[h];State77 *s=state[i];
   int sym[8]={0},from[N]={0};sym[0]=1;
   for(int t=1;t<8;t++){Board v=turn(&s->board,t);sym[t]=same(&s->board,&v);}
   for(int j=0;j<s->used;j++){
    Answer *a=s->edge+j;from[a->w]=j+1;
    if(a->type==CHILD){
     int merged=0;
     for(int t=1;t<8;t++)if(sym[t]){
      int u=from[rot[t][a->w]]-1;if(u<0||u>=j)continue;
      Answer y=s->edge[u];if(y.type!=CHILD||y.limit!=a->limit)continue;
      int m=rot[inv[t]][y.b];if(binding(i,a->w,m)<y.limit)continue;
      a->b=m;a->ref=y.ref;a->tr=compose[y.tr][t];merged=1;break;
     }
     if(merged)continue;
     Board c=s->board;put(&c,1,a->w);put(&c,0,a->b);
     attach77(a->ref,c,s->depth+2,a->limit,a);
    }
   }
  }
  printf("ply=%d nodes=%d queue=%d cert=%ld pending=%ld\n",state[queue77[nbeg]]->depth,nend-nbeg,nq,hits,skips);nbeg=nend;
 }
}
#ifndef REFINE77
/* v82: historical reference only. Do not export unverified candidate moves. */
#ifndef FORENSIC82
int main(void){
 fputs("Retired by v82: unchecked candidates are unsafe. Use the v74 baseline.\n",stderr);
 return 2;
}
#endif
#if 0
int historical77(int argc,char **argv){
 setbuf(stdout,NULL);init();init_lines();read75();
 DWORD begin=GetTickCount();build77();save77(V77 ".proof");
 printf("seconds=%.2f\n",(GetTickCount()-begin)/1000.);return 0;
}
#endif
#endif
