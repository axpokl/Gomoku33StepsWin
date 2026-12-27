#include "core.h"
static int tip4[JOB4][2],found4[JOB4],variant,begin4,end4;
static void hints4(void){
 for(int h=0;h<20;h++){
  char fn[128],line[512],*v[24];sprintf(fn,D4 "rapfi_%02d.csv",h);FILE *f=openfile(fn,"r");
  while(fgets(line,sizeof line,f)){CHECK(fields76(line,v)==11);int t=atoi(v[0]);tip4[t][atoi(v[4])==8000]=atoi(v[7])+1;}done(f);
 }
}
static int fast4(Search *q,Board y,int ply,int m,int budget,int cap,Answer *a){
 if(m>=N||!free_at(&y,m))return 0;
 put(&y,0,m);long long st=ticks();q->quick=2;q->deadline=st+hz*95/1000;
 int d=prove(q,&y,ply,cap,budget,NULL);if(!d)return 0;
 int k=five(&y,0,m)?1:q->vct?3:2;int tree=k==1?1:tree_size(&q->tr,q->tr.last)+1;
 int us=elapsed_us(st);if(us>100000)return 0;*a=(Answer){m,d,k,q->used,tree,us,0};return 1;
}
static int reply4(Search *q,Board b,int ply,int hint,int width,int budget,Answer *a){
 if(hint<N&&fast4(q,b,ply,hint,budget,33,a))return 1;
 Option o[N];int n=choices(&b,o,width);
 if(n==1&&o[0].score>=900000)return hint!=o[0].m&&fast4(q,b,ply,o[0].m,budget,33,a);
 long long st=ticks();q->deadline=st+hz*95/1000;q->quick=2;int m=NONE,d=prove(q,&b,ply-1,33,budget,&m);
 if(d&&m<N){Board z=b;put(&z,0,m);int k=five(&z,0,m)?1:q->vct?3:2;int tree=k==1?1:tree_size(&q->tr,q->tr.last)+1;int us=elapsed_us(st);if(us<=100000){*a=(Answer){m,d,k,q->used,tree,us,0};return 1;}}
 for(int r=0;r<n;r++)if(o[r].m!=hint&&fast4(q,b,ply,o[r].m,budget,33,a))return 1;
 return 0;
}
static int order4(Search *q,Board z,int *list){
 int score[N]={0},cnt=0;setup(q,&z);
 for(int u=0;u<N;u++)if(free_at(&z,u))list[cnt++]=u;
 for(int c=1;c<=4;c++)for(int a=0;a<=1;a++){
  int v=c*(a?6:1);int add=c==4?1000000:c==3?(a?1500:1800):c==2?(a?110:60):2;
  for(int k=0;k<q->len[v];k++){U *s=gap(q,v,k);for(int h=0;h<5-c;h++)score[s[h]]+=add;}
 }
 for(int j=0;j<cnt&&j<30;j++){
  int best=j;for(int x=j+1;x<cnt;x++)if(score[list[x]]>score[list[best]])best=x;
  int m=list[best];list[best]=list[j];list[j]=m;
 }
 return cnt;
}
static int options4(Board b,int t,Option *o){
 Option base[N];int n0=choices(&b,base,N),n=0;U seen[N]={0};
 for(int x=-2;x<n0;x++){
  int m=x<0?tip4[t][x+2]-1:base[x].m;
  if(m<0||m>=N||m==jobs4[t].old||seen[m]++||!free_at(&b,m))continue;
  o[n++]=(Option){m,0};
 }return n;
}
static volatile LONG attempts4,localcount4;
static unsigned __stdcall probe4(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char fn[128];
 sprintf(fn,D4 "probe_%02d.csv",tid);FILE *f=openfile(fn,"wb");
 for(;;){
  int t=InterlockedIncrement(&cursor);if(t>=end4||t>=nums4)break;
  Trial a=jobs4[t];if(!a.depth||a.ply==3||a.ply>29)continue;
  int width=a.weight>=100?28:a.weight>=10?17:a.weight>=3?10:7;
  Option o[N];int n=options4(a.b,t,o);int best=a.weight>=100?16:a.weight>=20?8:a.weight>=6?3:a.weight>=2?1:0;
  if(a.depth>=2&&a.weight>3&&best<5)best=5;
  int win=NONE,bestSeen=0,bestFail=0,lim=best,checks=0;
  for(int h=0;h<n&&h<width;h++){
   int m=o[h].m;Board z=a.b;put(&z,0,m);if(five(&z,0,m))continue;
   int list[N];int num=order4(q,z,list),fail=0,hint=NONE,k=0,good=0;
   for(;k<num;k++){
    int w=list[k];Board b=z;put(&b,1,w);if(five(&b,1,w))break;
    Answer ans={0};checks++;
    if(reply4(q,b,a.ply+2,hint,good>=10?22:9,good>=10?1300:230,&ans)){good++;hint=ans.move;}
    else{
     fail++;if(fail>lim||(fail>=3&&fail==k+1)||(fail>=5&&good<=2))break;
    }
   }
   if(good>bestSeen){bestSeen=good;bestFail=m;}
   if(k==num&&fail<=lim){win=m;best=fail;if(fail==0)break;lim=fail-1;}
  }
  InterlockedExchangeAdd(&attempts4,checks);if(win<N){InterlockedIncrement(&solved);if(!best)InterlockedIncrement(&localcount4);}
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d\n",t,win,best,bestSeen,bestFail,checks,a.weight);
  if(!(InterlockedIncrement(&completed)%100))CHECK(!fflush(f));
 }
 done(f);release(q);return 0;
}
#ifndef LIBPROBE
int main(int argc,char **argv){
 prime4();hints4();end4=argc>1?atoi(argv[1]):nums4;long long st=ticks();vcf_limit=500;workers96(probe4);printf("upstream tasks=%ld promising=%ld full=%ld trials=%ld wall=%.3f\n",completed,solved,localcount4,attempts4,(ticks()-st)/(double)hz);return 0;
}
#endif
