#include "candidates.h"
typedef struct {int anchor,t,ply,m;Board b;} Focus;
static Focus tests4[10000];static int nf4;
static void choicesfocus(void){
 int data[]={128,1035,-801};
 for(int k=0;k<3;k++){
  int x=data[k],t=x<0?-x:holes4[x].t;Trial a=jobs4[t];Board b=a.b;int ply=a.ply;
  CHECK(t==(k==0?147:k==1?800:801));if(x>=0){Hole4 h=holes4[x];put(&b,0,h.m);put(&b,1,h.w);ply+=2;}
  for(int m=0;m<N;m++)if(free_at(&b,m)&&(x>=0||m!=a.old))tests4[nf4++]=(Focus){x,t,ply,m,b};
 }
}
static int assess(Search *q,Board y,int ply,int hint,Answer *a){
 if(reply4(q,y,ply,hint,15,1500,a)||better4(q,y,ply,25,a))return 1;
 return 0;
}
static unsigned __stdcall survey4(void *arg){
 int k=(int)(intptr_t)arg;char fn[128];sprintf(fn,D4 "focus_%02d.csv",k);FILE *f=openfile(fn,"wb");Search *q=workspace();
 for(;;){
  int ix=InterlockedIncrement(&cursor);if(ix>=nf4)break;
  Focus u=tests4[ix];Board z=u.b;put(&z,0,u.m);int list[N],n=order4(q,z,list),fail=0,hint=NONE,mx=0,bad=0;
  CHECK(!five(&z,0,u.m));int lost[N];
  for(int j=0;j<n;j++){
   int w=list[j];Board y=z;put(&y,1,w);if(five(&y,1,w)){bad=1;break;}Answer a={0};
   if(assess(q,y,u.ply+2,hint,&a)){hint=a.move;if(mx<a.total)mx=a.total;}
   else lost[fail++]=w;
  }
  fprintf(f,"%d,%d,%d,%d,%d,%d,%d,",ix,u.t,u.m,fail,n,bad,mx);
  for(int i=0;i<fail;i++)fprintf(f,"%d ",lost[i]);fputc(10,f);CHECK(!fflush(f));
 }
 done(f);release(q);return 0;
}
#ifndef FOCUSLIB
int main(void){
 prime4();loadfixed();choicesfocus();workers96(survey4);printf("assessed=%d\n",nf4);return 0;
}
#endif
