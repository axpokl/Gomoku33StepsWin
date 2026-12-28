#define FOCUSLIB
#include "survey.c"
/* For task 800, screen every alternate move at ply 11. */
static unsigned __stdcall try800(void *arg){
 int tid=(int)(intptr_t)arg;Search *q=workspace();char path[128];
 sprintf(path,D4 "audit458_%02d.csv",tid);FILE *f=openfile(path,"wb");Trial a=jobs4[458];CHECK(a.i==317909&&a.ply==9);put(&a.b,0,160);put(&a.b,1,176);
 for(;;){
  int m=InterlockedIncrement(&cursor);if(m>=N)break;if(!free_at(&a.b,m))continue;
  Board z=a.b;put(&z,0,m);int list[N],bad[N],nb=0,hint=NONE,n=order4(q,z,list);
  for(int i=0;i<n;i++){
   Board b=z;int w=list[i];put(&b,1,w);Answer ans={NONE};
   if(five(&b,1,w)){nb=255;break;}
   if(assess(q,b,13,hint,&ans))hint=ans.move;else bad[nb++]=w;
  }
  fprintf(f,"%d,%d,",m,nb);if(nb<30)for(int j=0;j<nb;j++)fprintf(f,"%d ",bad[j]);fputc(10,f);
 }
 done(f);release(q);return 0;
}
int main(void){prime4();workers96(try800);return 0;}
