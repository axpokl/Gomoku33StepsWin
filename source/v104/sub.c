#define LIBASSIST
#include "assist.c"
typedef struct {int origin,id,t,ply,avoid,hint,limit;Board b;} Sub4;
static Sub4 *sub4;static int nsub;
typedef struct {int ok,m,kind,d,us,tree,tip;} Remedy;
static Remedy fixed4[40000];
static U status4[JOB4];
static void loadfixed(void){
 holesload4();loadprobe();int cnt=0;
 for(int i=0;i<20;i++){
  char fn[128],line[512];sprintf(fn,D4 "assist_%02d.csv",i);FILE *f=openfile(fn,"rb");
  int k,t,w,m,d,h,u,n,v;while(fgets(line,sizeof line,f)){
   CHECK(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d",&k,&t,&w,&m,&d,&h,&u,&n,&v)==9);
   CHECK(k>=0&&k<nh4&&holes4[k].t==t&&holes4[k].w==w);fixed4[k]=(Remedy){!!d,m,h,d,u,n,v};cnt++;
   if(!d)status4[t]=2;else if(h==4&&!status4[t])status4[t]=1;
  }done(f);
 }CHECK(cnt==nh4);
 sub4=calloc(80000,sizeof *sub4);CHECK(sub4);
 for(int k=0;k<nh4;k++){
  Hole4 h=holes4[k];Trial a=jobs4[h.t];Remedy r=fixed4[k];if(a.depth<=1||(r.ok&&r.kind<4)||a.ply>25)continue;
  Board b=a.b;put(&b,0,h.m);put(&b,1,h.w);
  int lim=a.depth==2?(a.weight>=15?3:a.weight>=5?1:0):0;
  sub4[nsub++]=(Sub4){1,k,h.t,a.ply+2,NONE,r.ok?r.m:r.tip,lim,b};
 }
 for(int t=0;t<nums4;t++)if(found4[t]&&jobs4[t].depth==1){
  Trial a=jobs4[t];Hint4 s=suggest4[t];if(s.m<N&&!s.miss)continue;
  int lim=!status4[t]||status4[t]==2?(a.weight>=10?3:a.weight>=2?1:0):0;
  sub4[nsub++]=(Sub4){0,t,t,a.ply,a.old,s.other,lim,a.b};
 }
 printf("follow-up trials=%d\n",nsub);
}
static unsigned __stdcall next4(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char name[128];sprintf(name,D4 "sub_%02d.csv",tid);FILE *f=openfile(name,"wb");
 sprintf(name,D4 "sub_%02d.proof",tid);FILE *pf=openfile(name,"wb");sprintf(name,D4 "more_%02d.csv",tid);FILE *gf=openfile(name,"wb");
 for(;;){
  int id=InterlockedIncrement(&cursor);if(id>=nsub)break;Sub4 u=sub4[id];Trial a=jobs4[u.t];Board b=u.b;
  int best=u.limit+1,win=NONE;Option o[N];int n=choices(&b,o,N);int max=n==1&&o[0].score>=900000?1:(u.origin?40:35);U used[N]={0};int fail[N],peak=0;
  long start=ftell(pf);
  for(int h=-1;h<n&&h<max;h++){
   int m=h==-1?u.hint:o[h].m;if(m>=N||m==u.avoid||used[m]++||!free_at(&b,m)||(!u.origin&&m==suggest4[u.t].m))continue;
   if(n==1&&o[0].score>=900000&&m!=o[0].m)continue;
   Board z=b;put(&z,0,m);if(five(&z,0,m))continue;
   int list[N];int num=order4(q,z,list),miss=0,good=0,hint=NONE;
   for(int k=0;k<num;k++){
    int w=list[k];Board y=z;put(&y,1,w);if(five(&y,1,w)){miss=best;break;}
    Answer ans={NONE};if(reply4(q,y,u.ply+2,hint,good>10?24:12,good>10?1750:350,&ans)||
        ((good>=10||u.origin||h<6||u.limit)&&better4(q,y,u.ply+2,good>=10?26:7,&ans))){good++;hint=ans.move;}
    else if(++miss>=best)break;
   }
   if(peak<good)peak=good;
   if(miss<best){best=miss;win=m;if(!best)break;}
  }
  if(win<N){
   Board z=b;put(&z,0,win);int list[N];int num=order4(q,z,list),miss=0,good=0,hint=NONE;
   for(int k=0;k<num;k++){
    int w=list[k];Board y=z;put(&y,1,w);CHECK(!five(&y,1,w));
    Answer ans={NONE};if(reply4(q,y,u.ply+2,hint,good>10?24:12,good>10?1750:350,&ans)||better4(q,y,u.ply+2,35,&ans)){good++;hint=ans.move;}
    else {fail[miss++]=w;ans=(Answer){NONE};}
    write4(pf,q,id,w,y,u.ply+2,ans);
   }
   if(miss<=u.limit){
    for(int k=0;k<miss;k++)fprintf(gf,"%d,%d,%d,%d,%d,%d\n",id,win,fail[k],u.origin,a.weight,miss);
    fprintf(f,"%d,%d,%d,%d,%ld,%ld,%d,%d,%d\n",id,win,miss,num,start,ftell(pf),u.origin,u.id,u.t);
    if(miss)InterlockedExchangeAdd(&unknown4,miss);else InterlockedIncrement(&solved);
    if(u.origin)InterlockedIncrement(&expanded);
   }else CHECK(!fseek(pf,start,SEEK_SET));
  }
  if(!(InterlockedIncrement(&completed)%80))CHECK(!fflush(f)&&!fflush(pf)&&!fflush(gf));
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(pf);done(f);done(gf);release(q);return 0;
}
#ifndef LIBSUB
int main(void){prime4();loadfixed();long long st=ticks();workers96(next4);printf("tests=%ld local=%ld nested=%ld gaps=%ld wall=%.3f\n",completed,solved,expanded,unknown4,(ticks()-st)/(double)hz);return 0;}
#endif
