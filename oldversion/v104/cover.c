#define LIBPROBE
#include "probe.c"
typedef struct {int m,miss,good,other;} Hint4;
static Hint4 suggest4[JOB4];
static void loadprobe(void){
 for(int k=0;k<20;k++){
  char name[128],line[512];sprintf(name,D4 "probe_%02d.csv",k);FILE *f=openfile(name,"rb");
  int t,m,b,g,o,c,w;
  while(fgets(line,sizeof line,f)){CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d",&t,&m,&b,&g,&o,&c,&w)==7);CHECK(w==jobs4[t].weight);suggest4[t]=(Hint4){m,b,g,o};found4[t]=1;}
  done(f);
 }
}
static int better4(Search *q,Board y,int ply,int width,Answer *a){
 Option opts[N];int n=choices(&y,opts,N);
 for(int i=0;i<n&&i<width;i++){
  int m=opts[i].m;int c=ply<=21?25:33;
  if(fast4(q,y,ply,m,6000,c,a)||fast4(q,y,ply,m,11000,33,a))return 1;
 }
 return 0;
}
static void write4(FILE *pf,Search *q,int t,int w,Board y,int ply,Answer a){
 int m=a.move;
 put83(pf,w);put83(pf,m);put83(pf,a.kind);put83(pf,a.total);
 CHECK(fwrite(&a.us,4,1,pf)==1&&fwrite(&a.tree,4,1,pf)==1);
 if(a.kind){put(&y,0,m);cert(pf,t,w,a,&q->tr,y,ply);}
}
static volatile LONG unknown4;
static unsigned __stdcall cover4(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[128];
 sprintf(name,D4 "cover_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,D4 "cover_%02d.proof",tid);FILE *pf=openfile(name,"wb");
 sprintf(name,D4 "gap_%02d.csv",tid);FILE *gf=openfile(name,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=nums4)break;
  Trial a=jobs4[t];Hint4 s=suggest4[t];
  if(!found4[t]||s.m>=N||(a.depth>1&&s.miss&&a.weight<6))continue;
  Board z=a.b;put(&z,0,s.m);int list[N],num=order4(q,z,list),miss=0,hint=NONE,good=0,fail[N];
  long start=ftell(pf);
  for(int k=0;k<num;k++){
   int w=list[k];Board b=z;put(&b,1,w);CHECK(!five(&b,1,w));
   Answer u={NONE};if(reply4(q,b,a.ply+2,hint,good>=10?22:9,good>=10?1300:230,&u)||better4(q,b,a.ply+2,a.weight>=10?42:17,&u)){good++;hint=u.move;}
   else {fail[miss++]=w;u=(Answer){NONE};}
   write4(pf,q,t,w,b,a.ply+2,u);
  }
  if(miss>=a.weight){CHECK(!fseek(pf,start,SEEK_SET));continue;}
  for(int k=0;k<miss;k++)fprintf(gf,"%d,%d,%d,%d,%d,%d\n",t,s.m,fail[k],a.depth,a.weight,miss);
  fprintf(f,"%d,%d,%d,%d,%ld,%ld\n",t,s.m,miss,num,start,ftell(pf));
  if(miss)InterlockedExchangeAdd(&unknown4,miss);else InterlockedIncrement(&solved);
  if(!(InterlockedIncrement(&completed)%100)){CHECK(!fflush(f)&&!fflush(gf)&&!fflush(pf));}
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(f);done(pf);done(gf);release(q);return 0;
}
#ifndef LIBCOVER
int main(void){
 prime4();loadprobe();long long st=ticks();workers96(cover4);
 printf("covers=%ld all_local=%ld gaps=%ld wall=%.3f\n",completed,solved,unknown4,(ticks()-st)/(double)hz);return 0;
}
#endif
