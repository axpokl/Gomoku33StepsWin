#include "input.h"
static volatile LONG branch8,good8;
static int child8(Search*q,FILE*pf,int t,Board z,int d){
 int seq[N],n=order4(q,z,seq),mx=0,dm=NONE,freq[N]={0};CHECK(n==N-d);
 for(int i=0;i<n;i++){
 int w=seq[i];Board y=z;put(&y,1,w);if(five(&y,1,w))return 0;
 Answer a={0};if(!reply4(q,y,d+2,dm,15,1700,&a)&&!better4(q,y,d+2,24,&a)){
 Option o[N];int l=choices(&y,o,N),ok=0;
 for(int j=0;j<l&&j<10;j++)if(try4(q,y,d+2,o[j].m,(t+j)&7,33,&a)){ok=1;break;}
 if(!ok)return 0;
 }
 if(++freq[a.move]>(dm==NONE?0:freq[dm]))dm=a.move;
 write4(pf,q,t,w,y,d+2,a);if(a.total>mx)mx=a.total;
 }
 return mx;
}
static unsigned __stdcall run8(void*arg){
 int h=(int)(intptr_t)arg;Search*q=workspace();char name[150];
 sprintf(name,D8 "result_%02d.csv",h);FILE*f=openfile(name,"wb");
 sprintf(name,D8 "local_%02d.proof",h);FILE*pf=openfile(name,"wb");
 for(;;){
 int t=InterlockedIncrement(&cursor);if(t>=n8)break;Work8 a=jobs8[t];Board y=a.b;
 Option o[N];int l=choices(&y,o,N),k=0,m=a.m,d=0;long off=ftell(pf);
 Answer x={0};
 for(int j=-1;j<l+N;j++){
 int v=j<0?a.m:j<l?o[j].m:j-l;if(!free_at(&y,v)||(j>=0&&a.m==v))continue;
 if(j<l?try4(q,y,a.ply,v,(t+j+1)&7,33,&x):fast4(q,y,a.ply,v,1500,33,&x)){
 m=v;d=x.total;k=x.kind;write4(pf,q,t,a.w,y,a.ply,x);InterlockedIncrement(&good8);break;
 }}
 if(!d){Board z=y;put(&z,0,m);d=child8(q,pf,t,z,a.ply);if(d){k=8;InterlockedIncrement(&branch8);}else CHECK(!fseek(pf,off,SEEK_SET));}
 fprintf(f,"%d,%d,%d,%d,%ld,%ld\n",t,m,d,k,off,ftell(pf));
 if(!(InterlockedIncrement(&completed)%500))printf("tasks=%ld direct=%ld full=%ld\n",completed,good8,branch8);
 }
 long end=ftell(pf);CHECK(!fflush(pf)&&!_chsize(_fileno(pf),end));done(pf);done(f);release(q);return 0;
}
int main(void){start8();long long st=ticks();workers96(run8);printf("done=%ld direct=%ld full=%ld wall=%.2f\n",completed,good8,branch8,(ticks()-st)/(double)hz);}
