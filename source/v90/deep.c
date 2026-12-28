#define main mainLocal90
#include "local.c"
#undef main
static unsigned __stdcall strong90(void *arg){
 int thread=(int)(intptr_t)arg;char file[128];sprintf(file,D90 "deep_%02d.proof",thread);FILE *pf=openfile(file,"wb");setvbuf(pf,NULL,_IOFBF,1<<20);
 Search *z=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur)+1;if(i>np90)break;
  Parent90 *p=pp90+i;
  int freq[N]={0},top=0,def=NONE;
  for(int w=0;w<N;w++)if(p->task[w]){int k=p->task[w]>>3,t=p->task[w]&7;if(rr90[k].total){int m=rot[inv[t]][rr90[k].move];if(++freq[m]>top){top=freq[m];def=m;}}}
  for(int w=0;w<N;w++){
   int k=p->task[w]>>3;if(!k)continue;Task90 *r=tt90+k;
   if(r->parent!=i||r->w!=w||rr90[k].total)continue;
   Board b=taskBoard(k);int m=r->lock;
   if(m==NONE){m=rr90[k].move;if(m==NONE&&def!=NONE&&def!=w){m=rot[r->t][def];if(!free_at(&b,m))m=NONE;}}
   int h=m;long long start=ticks();
   if(chooseLocal(z,k,b,m,32000,start,pf,&h))InterlockedIncrement(&localOK);
   else{rr90[k].move=h;rr90[k].us=(unsigned)micro90(start);rr90[k].stop=rr90[k].us>=100000;}
   LONG f=InterlockedIncrement(&doneTasks);if(!(f%25000))printf("strong=%ld won=%ld\n",f,localOK);
  }
 }
 int zero=0;CHECK(fwrite(&zero,4,1,pf)==1);done(pf);release(z);return 0;
}
int main(void){
 setbuf(stdout,NULL);build90();load90("local");vcf_limit=6000;
 long long start=ticks();pool90(20,strong90);
 printf("strong total=%ld won=%ld elapsed=%.3f\n",doneTasks,localOK,(ticks()-start)/(double)hz);
 save90("deep");return 0;
}