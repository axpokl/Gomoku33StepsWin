#include "input.h"
static volatile LONG hits8,cost8;
static int pass8;
static U skip8[18000];
typedef struct {Search*q;FILE*pf;int t,left,quota;} C8;
static int attempt8(C8*c,Board z,int d,int layer){
 if(d>31||!c->left||c->quota<=0)return 0;
 c->left--;c->quota--;
 int seq[N],n=order4(c->q,z,seq),mx=0,dm=NONE,freq[N]={0};
 for(int i=0;i<n;i++){
 int w=seq[i];Board y=z;put(&y,1,w);if(five(&y,1,w))return 0;
 Answer a={0};Search*q=c->q;
 if(reply4(q,y,d+2,dm,14,1300,&a)||better4(q,y,d+2,20,&a)){
 write4(c->pf,q,c->t,w,y,d+2,a);
 }else{
 Option o[N];int l=choices(&y,o,N),ok=0;
 for(int j=0;j<l&&j<12;j++)if(try4(q,y,d+2,o[j].m,(c->t+j+layer+3)&7,33,&a)){ok=1;break;}
 if(ok)write4(c->pf,q,c->t,w,y,d+2,a);
 else{
 if(!c->left||c->quota<=0||layer>=(pass8>3?7:4))return 0;
 long off=ftell(c->pf);int left=c->left;
 for(int j=0;j<l&&j<(pass8>3?(layer?7:15):(layer?4:9))&&c->quota>0;j++){
 int m=o[j].m;Board b=y;put(&b,0,m);if(five(&b,0,m))continue;
 CHECK(!fseek(c->pf,off,SEEK_SET));put83(c->pf,w);put83(c->pf,m);put83(c->pf,8);c->left=left;
 int val=attempt8(c,b,d+2,layer+1);if(val){a.total=val;a.move=m;ok=1;break;}
 }
 if(!ok)return 0;
 }
 }
 if(++freq[a.move]>(dm==NONE?0:freq[dm]))dm=a.move;if(a.total>mx)mx=a.total;
 }return mx;
}
static unsigned __stdcall run8(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();char name[150];
 sprintf(name,D8 "deep%d_%02d.csv",pass8,h);FILE*f=openfile(name,"wb");
 sprintf(name,D8 "deep%d_%02d.proof",pass8,h);FILE*pf=openfile(name,"wb");
 for(;;){
 int t=InterlockedIncrement(&cursor);if(t>=n8)break;if(skip8[t])continue;Work8 a=jobs8[t];Board y=a.b;
 Option o[N];int l=choices(&y,o,N),m=a.m,d=0;long off=ftell(pf);int budget=pass8==1?1:pass8==2?3:pass8==3?7:pass8==4?11:18;
 C8 ctx={q,pf,t,budget,pass8==1?20:pass8==2?26:pass8==3?110:pass8==4?400:1500};
 for(int j=pass8==1?0:-1;j<l&&ctx.quota>0;j++){
 if(j>=0&&o[j].m==a.m)continue;
 m=j<0?a.m:o[j].m;Board z=y;put(&z,0,m);if(five(&z,0,m))continue;
 ctx.left=budget;d=attempt8(&ctx,z,a.ply,0);if(d)break;CHECK(!fseek(pf,off,SEEK_SET));
 }
 if(d){InterlockedIncrement(&hits8);InterlockedExchangeAdd(&cost8,budget-ctx.left);}
 fprintf(f,"%d,%d,%d,%d,%ld,%ld\n",t,m,d,d?8:0,off,ftell(pf));
 if(!(InterlockedIncrement(&completed)%500))printf("tasks=%ld hit=%ld nodes=%ld\n",completed,hits8,cost8);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(pf);done(f);release(q);return 0;
}
int main(int argc,char**argv){start8();CHECK(argc==2);pass8=atoi(argv[1]);CHECK(pass8>=1&&pass8<=5);
 for(int h=0;h<pass8;h++)for(int j=0;j<20;j++){
 char name[128],row[256];if(!h)sprintf(name,D8 "result_%02d.csv",j);else sprintf(name,D8 "deep%d_%02d.csv",h,j);
 FILE*f=openfile(name,"rb");while(fgets(row,sizeof row,f)){int t,m,d;CHECK(sscanf(row,"%d,%d,%d",&t,&m,&d)==3);if(d)skip8[t]=1;}done(f);}
 long long st=ticks();workers96(run8);printf("done=%ld hit=%ld nodes=%ld wall=%.2f\n",completed,hits8,cost8,(ticks()-st)/(double)hz);}
