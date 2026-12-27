#define LIB96
#include "search.c"
/* A fallback at the last existing black move, never append a pair.
   Give related positions the same initial hint, still prove each board. */
static Answer alternate101(Search *q,Board b,int ply,int cap,int explicit){
 long long start=ticks();q->quick=explicit==2?2:0;q->deadline=start+hz/10-hz/1000;
 Answer a={0};a.move=NONE;setup(q,&b);CHECK(!q->len[30]);
 if(q->len[5]){a.total=ply;a.kind=1;a.tree=1;}
 else{
  a.total=prove(q,&b,ply,cap,100000000,NULL);a.work=q->used;
  if(a.total)a.kind=q->vct?3:2;
  if(!a.total&&explicit&&elapsed_us(start)<75000){a.total=explicit_vct(q,&b,ply,cap);a.work+=q->used;if(a.total)a.kind=3;}
  if(a.total)a.tree=1+tree_size(&q->tr,q->tr.last);
 }
 a.us=elapsed_us(start);if(a.us>100000){a.total=a.kind=a.tree=0;a.stop=1;}else if(!a.total&&q->cut)a.stop=1;
 if(a.total)CHECK(a.total<=cap&&a.total%2&&a.total>=ply);return a;
}

static U hist101[G][4],cnt101[G];
static U done101[G][29];
static int parents101[G],num101;
static volatile LONG tries101;
static unsigned __stdcall tail101(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,DIR "retry_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "retry_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=num101)break;
  int i=parents101[t],ply=g[i].ply+2,hint=NONE,tries=0,hits=0;
  for(int step=0;step<N;step++){
   int w=(step*101+10)%N;
   if(g[i].to[w]>=0||(done101[i][w/8]&(1<<(w%8))))continue;
   int old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
   int test=(g[i].cost<16||tries<10||hits>0||tries%10==0);
   tries++;
   Option o[N];int n=choices(&b,o,test?48:26);
   int mwin=NONE;Answer ans={0};
   int seq[3]={33,smaller(ply+14,33),smaller(ply+18,33)},frames[3]={3,0,6};
   for(int pass=0;pass<(test?3:2)&&mwin==NONE;pass++){
    U seen[N]={0};for(int x=-2-cnt101[i];x<n;x++){
     int m=x< -2?hist101[i][-3-x]:x==-2?hint:x==-1?old:o[x].m;
     if(m>=N||!free_at(&b,m)||seen[m]++)continue;
     Board z=b;put(&z,0,m);int frame=frames[pass];Board y=turn(&z,frame);
     Answer a=alternate101(q,y,ply,seq[pass],pass==1?2:1);if(!a.total)continue;
     if(a.kind>1)for(int h=1;h<=q->tr.n;h++){
      U *pt=&q->tr.v[h].move;if(*pt<N)*pt=rot[inv[frame]][*pt];
     }
     cert(pf,i,w,a,&q->tr,z,ply);mwin=m;ans=a;hits++;hint=m;InterlockedIncrement(&solved);break;
    }
   }
   if(mwin<N)fprintf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,w,old,g[i].d[w],mwin,ans.total,ans.kind,ans.us,ans.tree);
   InterlockedIncrement(&tries101);
  }
  CHECK(!fflush(pf)&&!fflush(f));
  if(!(InterlockedIncrement(&completed)%1000))printf("groups=%ld tested=%ld wins=%ld\n",completed,tries101,solved);
 }
 done(f);done(pf);release(q);return 0;
}
int main(void){
 load100();
 for(int set=0;set<2;set++)for(int h=0;h<20;h++){
  char fn[128],line[256],*v[24];sprintf(fn,DIR "%s_%02d.csv",set?"extra":"tail",h);FILE *f=openfile(fn,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==9);int i=atoi(v[0]),w=atoi(v[1]);done101[i][w/8]|=1<<(w%8);
   int m=atoi(v[4]),k=0;while(k<cnt101[i]&&hist101[i][k]!=m)k++;if(k==cnt101[i]&&k<4)hist101[i][cnt101[i]++]=m;}
  done(f);
 }
 for(int i=0;i<G;i++)if(g[i].active&&g[i].cost){
  for(int w=0;w<N;w++)if(g[i].to[w]<0){parents101[num101++]=i;break;}
 }
 printf("tail groups %d\n",num101);workers96(tail101);printf("groups=%ld tested=%ld wins=%ld\n",completed,tries101,solved);return 0;
}

