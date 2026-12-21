#include "sync.h"
static unsigned __stdcall check80(void *arg){
 (void)arg; Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>initial79)break;
  State77 *s=state[i];if(!s||(!sub78[i]&&!gaps78[i]))continue;
  int ply=s->depth+1;
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=CHILD&&a->type!=GAP)continue;
   int old=a->type==CHILD&&before[a->ref],hard=a->type==GAP&&gaps78[i]>12;
   Board z=s->board;put(&z,1,a->w);int m=a->b,d=0;
   int budget=old?1700:hard?800:12000;
   d=use_move(q,z,ply,33,m,budget);
   if(!d)d=prove(q,&z,ply,33,budget,&m);
   if(!d){
    Option v[N];int n=choices(&z,v,hard?6:old?10:16);
    for(int k=-1;k<n&&!d;k++){
     m=k<0?s->def:v[k].m;
     if(m==a->b||m>=N||m==a->w)continue;
     d=use_move(q,z,ply,33,m,k<2?budget:budget/4);
    }
   }
   if(d){
    Answer prev=*a;a->tr=0;a->b=m;a->limit=d;a->ref=0;
    if(d==ply+1)a->type=DONE5;
    else{a->type=CERT;a->ref=pack77(s,q,d);}
    change79(i,prev,*a,0);InterlockedIncrement(&ok79);
   }
   if(InterlockedIncrement(&seenjobs79)%10000==0)printf("tested=%ld local=%ld\n",seenjobs79,ok79);
  }
 }
 release(q);return 0;
}
int main(void){
 input79();vcf_limit=1400;
 DWORD t=GetTickCount();pool(7,check80);publish79(BASE79 "_direct");
 printf("attempts=%ld seconds=%.2f\n",seenjobs79,(GetTickCount()-t)/1000.);return 0;
}
