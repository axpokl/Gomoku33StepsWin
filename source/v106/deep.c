#define LIBCOVER
#include "../v104/cover.c"
#define P6 "map/v106/"
typedef struct {int id,m;} Op6;
static Op6 ops6[500];static int num6;
static unsigned __stdcall examine6(void *arg){
 int k=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,P6 "deep_%02d.csv",k);FILE *f=openfile(fn,"wb");
 for(;;){
  int z=InterlockedIncrement(&cursor);if(z>=num6)break;
  int t=ops6[z].id,m=ops6[z].m;Trial a=jobs4[t];Board b=a.b;put(&b,0,m);
  int ord[N],num=order4(q,b,ord),good=0,pref=NONE,dm=0,freq[N]={0};
  for(int h=0;h<num;h++){
   int w=ord[h];Board y=b;put(&y,1,w);Answer u={0};int yes=0;
   if(!five(&y,1,w)){
    yes=reply4(q,y,a.ply+2,pref,20,3000,&u);
    if(!yes){
     Option o[N];int cnt=choices(&y,o,N);U seen[N]={0};
     for(int x=0;x<cnt+N&&!yes;x++){
      int v=x<cnt?o[x].m:x-cnt;if(v>=N||seen[v]++||!free_at(&y,v))continue;
      yes=try4(q,y,a.ply+2,v,(w+x)&7,33,&u);
     }
    }
   }
   if(yes){pref=u.move;good++;freq[pref]++;if(freq[pref]>freq[dm])dm=pref;}
  }
  fprintf(f,"%d,%s,%d,%d,%d,%s,%d\n",t,coord[m],a.ply,num,good,coord[dm],freq[dm]);
  if(good==num)InterlockedIncrement(&solved);
 }done(f);release(q);return 0;
}
int main(void){
 setbuf(stdout,NULL);init();init_lines();timeBeginPeriod(1);
 FILE *f=openfile(P6 "early.csv","rb");char buf[512],*v[16];jobs4=calloc(JOB4,sizeof(Trial));CHECK(fgets(buf,sizeof buf,f));
 while(fgets(buf,sizeof buf,f)){buf[strcspn(buf,"\r\n")]=0;CHECK(fields76(buf,v)==5);Trial *a=jobs4+nums4++;a->b=parse_board(v+3);a->old=point(v[2]);a->ply=atoi(v[1]);a->weight=atoi(v[0]);}done(f);
 U seen[500][N]={0};
 for(int k=0;k<20;k++){char fn[128];sprintf(fn,P6 "screen_%02d.csv",k);f=openfile(fn,"rb");
 while(fgets(buf,sizeof buf,f)){CHECK(fields76(buf,v)==9);int t=atoi(v[0]),m=atoi(v[3]);if(m==jobs4[t].old||atoi(v[5])-atoi(v[6])>10||seen[t][m]++)continue;ops6[num6++]=(Op6){t,m};}done(f);}
 workers96(examine6);printf("near=%d complete=%ld\n",num6,solved);return 0;
}
