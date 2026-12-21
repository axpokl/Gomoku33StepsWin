#include "sync.h"
static int *ai79[MAXID];
static unsigned __stdcall shorten79(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>initial79)break;
  State77 *s=state[i];if(!s||(!sub78[i]&&!gaps78[i]))continue;
  int ply=s->depth+1;
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=CHILD&&a->type!=GAP)continue;
   int link=a->type==CHILD,open=!link||!before[a->ref],hint=NONE,aim=0;
   if(link&&open&&parent78[a->ref]==i&&slot78[a->ref]==j){
    Job73 *t=tasks+aiup[a->ref];hint=t->a.move;aim=t->a.mate;
   }else if(!link&&ai79[i]&&ai79[i][a->w]){
    Job73 *t=tasks+ai79[i][a->w];hint=t->a.move;aim=t->a.mate;
   }
   Board z=s->board;put(&z,1,a->w);
   int effort=open?(link||gaps78[i]<=2?5200:900):300;
   if(ply<6)effort=300;
   int d=0,m=NONE;
   if(aim>ply&&aim<=33){
    m=hint;d=use_move(q,z,ply,aim,m,effort*2);
   }
   if(!d){m=a->b;d=use_move(q,z,ply,33,m,effort);}
   if(!d&&hint<N&&hint!=a->b){m=hint;d=use_move(q,z,ply,33,m,effort);}
   if(!d)d=prove(q,&z,ply,33,effort,&m);
   if(!d&&open){
    Option opts[N];int n=choices(&z,opts,gaps78[i]<=2?8:4);
    for(int k=0;k<n&&!d;k++){
     m=opts[k].m;if(m==a->b||m==hint)continue;
     d=use_move(q,z,ply,33,m,effort/2);
    }
   }
   if(d){
    CHECK(d<=33&&m<N&&free_at(&z,m));Answer prev=*a;
    a->tr=0;a->b=m;a->limit=d;a->ref=0;
    if(d==ply+1)a->type=DONE5;
    else{a->type=CERT;a->ref=pack77(s,q,d);}
    change79(i,prev,*a,0);InterlockedIncrement(&ok79);
   }
   if(InterlockedIncrement(&seenjobs79)%20000==0)printf("scanned=%ld local=%ld\n",seenjobs79,ok79);
  }
 }
 release(q);return 0;
}
int main(void){
 input79();hints79();vcf_limit=512;
 for(int j=0;j<ntasks;j++)if(side79[j]==2){
  Job73 *t=tasks+j;int i=t->k;if(!ai79[i]){ai79[i]=calloc(N,sizeof(int));CHECK(ai79[i]);}ai79[i][t->w]=j;
 }
 DWORD t0=GetTickCount();pool(12,shorten79);publish79(BASE79 "_direct");
 printf("attempts=%ld seconds=%.2f\n",seenjobs79,(GetTickCount()-t0)/1000.);return 0;
}
