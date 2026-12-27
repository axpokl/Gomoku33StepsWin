#define LIB96
#include "search.c"
/* A fallback at the last existing black move, never append a pair.
   Give related positions the same initial hint, still prove each board. */
static U done101[G][29];
static int parents101[G],num101;
static volatile LONG tries101;
static unsigned __stdcall tail101(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,DIR "extra_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 sprintf(fn,DIR "extra_%02d.proof",tid);FILE *pf=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=num101)break;
  int i=parents101[t],ply=g[i].ply+2,hint=NONE,tries=0,hits=0;
  for(int step=0;step<N;step++){
   int w=(step*61+127)%N;
   if(g[i].to[w]>=0||(done101[i][w/8]&(1<<(w%8))))continue;
   int old=g[i].m[w];Board b=g[i].b;put(&b,1,w);
   int test=(g[i].cost<16||tries<12||hits>0||tries%10==0);
   tries++;
   Option o[N];int n=choices(&b,o,test?48:17);
   int mwin=NONE;Answer ans={0};
   int seq[3]={29,33,27},frames[3]={1,7,4};
   for(int pass=0;pass<(test?3:2)&&mwin==NONE;pass++){
    for(int x=-2;x<n;x++){
     int m=x==-2?hint:x==-1?old:o[x].m;
     if(m>=N||!free_at(&b,m)||(x>=0&&m==old)||(x!=-2&&m==hint))continue;
     Board z=b;put(&z,0,m);int frame=frames[pass];Board y=turn(&z,frame);
     Answer a=solve91(q,y,ply,seq[pass],pass!=1);if(!a.total)continue;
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
 for(int h=0;h<20;h++){
  char fn[128],line[256],*v[24];sprintf(fn,DIR "tail_%02d.csv",h);FILE *f=openfile(fn,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==9);int i=atoi(v[0]),w=atoi(v[1]);done101[i][w/8]|=1<<(w%8);}
  done(f);
 }
 for(int i=0;i<G;i++)if(g[i].active&&g[i].cost){
  for(int w=0;w<N;w++)if(g[i].to[w]<0){parents101[num101++]=i;break;}
 }
 printf("tail groups %d\n",num101);workers96(tail101);printf("groups=%ld tested=%ld wins=%ld\n",completed,tries101,solved);return 0;
}

