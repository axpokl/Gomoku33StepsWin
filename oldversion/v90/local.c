#include "graph.h"
static volatile LONG localOK,priorOK,localMiss,doneTasks;
static FILE *proofFiles[20];
static void writeProof(FILE *f,int key,Trace *tr){
 CHECK(fwrite(&key,4,1,f)==1);encode83(f,tr,tr->last);
}
static int localResult(int k,int m,int d,int kind,int how,long long start,int work,Trace *tr,FILE *pf){
 long long us=micro90(start);if(us>100000)return 0;
 int tree=kind==1?1:1+tree90(tr,tr->last);us=micro90(start);if(us>100000)return 0;
 CHECK(m<N&&d<=tt90[k].cap&&d%2&&(tt90[k].lock==NONE||tt90[k].lock==m));
 rr90[k]=(Result90){(unsigned)us,work,tree,0,m,d,kind,how,0,0};
 if(how==4&&kind>1)writeProof(pf,k,tr);
 return 1;
}
static int chooseLocal(Search *z,int k,Board b,int m,int budget,long long start,FILE *pf,int *hint){
 Task90 *r=tt90+k;Parent90 *p=pp90+r->parent;
 int ply=p->ply+1,d=0;
 if(m<N){
  CHECK(free_at(&b,m));Board c=b;put(&c,0,m);
  if(five(&c,0,m))return localResult(k,m,ply+1,1,5,start,0,NULL,pf);
  
  z->deadline=start+hz/10-hz/1000;d=prove(z,&c,ply+1,r->cap,budget,NULL);
  if(d&&localResult(k,m,d,z->vct?3:2,4,start,z->used,&z->tr,pf))return 1;
 }
 if(r->lock==NONE&&micro90(start)<95000){
  int x=NONE;z->deadline=start+hz/10-hz/1000;d=prove(z,&b,ply,r->cap,budget,&x);
  if(d){
   CHECK(x<N&&free_at(&b,x));*hint=x;Board c=b;put(&c,0,x);
   if(five(&c,0,x))return localResult(k,x,ply+1,1,5,start,z->used,NULL,pf);
   if(localResult(k,x,d,z->vct?3:2,4,start,z->used,&z->tr,pf))return 1;
  }
 }
 return 0;
}
static unsigned __stdcall local90(void *arg){
 int thread=(int)(intptr_t)arg;char file[128];sprintf(file,D90 "local_%02d.proof",thread);FILE *pf=openfile(file,"wb");setvbuf(pf,NULL,_IOFBF,1<<20);
 Search *q=workspace(),*z=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur)+1;if(i>np90)break;
  Parent90 *p=pp90+i;int def=NONE;
  q->deadline=ticks()+hz/20;int ds=prove(q,&p->b,p->ply+1,p->cap,14000,&def),saved=0;
  p->def=ds?def:NONE;
  for(int w=0;w<N;w++){
   int k=p->task[w]>>3;if(!k)continue;Task90 *r=tt90+k;
   if(r->parent!=i||r->w!=w)continue;
   Board b=taskBoard(k);int m=r->lock;
   int dm=ds&&w!=def?rot[r->t][def]:NONE;long long start=ticks();
   if(m==NONE)m=dm;
   if(m!=NONE&&five(&b,0,m)){
    CHECK(localResult(k,m,p->ply+2,1,5,start,0,NULL,pf));
   }else if(m==dm&&dm<N&&ds<=r->cap){
    Board c=b;put(&c,0,m);
    {
     c=turn(&c,inv[r->t]);
     if(replay_win(&q->tr,&c,1,q->vct,ds-p->ply-2)&&localResult(k,m,ds,q->vct?3:2,3,start,0,&q->tr,pf)){
      if(!saved){writeProof(pf,-i,&q->tr);saved=1;}
     }
    }
   }
   if(rr90[k].kind==0||rr90[k].kind==4){
    int h=m;int ok=chooseLocal(z,k,b,m,2600,start,pf,&h);
    if(!ok&&r->lock==NONE&&h<N)r->hint=h;
   }
   if(rr90[k].kind==0){
    rr90[k].move=r->hint;rr90[k].us=(unsigned)micro90(start);rr90[k].stop=rr90[k].us>=100000;
    InterlockedIncrement(&localMiss);
   }else if(rr90[k].kind<=3)InterlockedIncrement(&localOK);else InterlockedIncrement(&priorOK);
   InterlockedIncrement(&doneTasks);
  }
  if(!(InterlockedIncrement(&finished)%4000))printf("local parents=%ld/%d tasks=%ld local=%ld prior=%ld missing=%ld\n",finished,np90,doneTasks,localOK,priorOK,localMiss);
 }
 release(q);release(z);int zero=0;CHECK(fwrite(&zero,4,1,pf)==1);done(pf);return 0;
}
int main(void){
 setbuf(stdout,NULL);build90();
 FILE *f=openfile(D90 "targets.csv","wb");fputs("parent,node,ply,cap,source_kind,source_us,tight\n",f);
 for(int i=1;i<=np90;i++){Parent90 *p=pp90+i;fprintf(f,"%d,%d,%d,%d,%d,%u,%d\n",i,p->source,p->ply,p->cap,p->sourceKind,p->sourceUs,p->tight);}
 done(f);
 vcf_limit=2600;long long start=ticks();pool90(20,local90);CHECK(doneTasks==nt90);
 printf("local=%ld prior=%ld missing=%ld elapsed=%.3f\n",localOK,priorOK,localMiss,(ticks()-start)/(double)hz);
 save90("local");return 0;
}
