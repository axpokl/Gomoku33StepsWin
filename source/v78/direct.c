#include "core.h"
static U reply78[MAXTASK];
static volatile LONG done78;
static unsigned __stdcall direct78(void *arg){
 (void)arg;Search *q=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur)+1;if(i>amount)break;
  Task77 *p=work+i;int c=p->cap,ply=p->ply,m=NONE,d=0;
  int n=c-ply,effort=n<=11?6000:n<=17?1800:500;
  if(ply>=6||n<=13){
   m=reply78[i];if(m<N&&m!=p->first)d=use_move(q,p->b,ply,c,m,effort*2);
   if(!d&&p->hard>2){
    d=prove(q,&p->b,ply,c,effort,&m);
    if(!d){
     Option opts[N];int k=choices(&p->b,opts,n<=13?7:3);
     for(int z=0;z<k&&!d;z++){
      m=opts[z].m;if(m==p->first||m==reply78[i])continue;
      d=use_move(q,p->b,ply,c,m,effort/2);
     }
    }
   }
  }
  if(d){
   CHECK(m<N&&free_at(&p->b,m)&&d<=c);p->solved=d;p->selected=m;
   if(d>ply+1){p->pack.mode=q->vct;p->pack.d=d;encode77(&p->pack,&q->tr,q->tr.last);}
   InterlockedIncrement(&successful);
  }
  if(InterlockedIncrement(&done78)%10000==0)printf("scanned %ld confirmed %ld\n",done78,successful);
 }
 release(q);return 0;
}
static void commit78(void){
 int count=0,before=0,after=0,notused=0;
 FILE *f=openfile(V78 "_r1_changes.csv","wb");
 fputs("parent_id,white_stored,previous_black,new_black,cap,total,task,source\n",f);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];int miss=local77[i];before+=miss;
  for(int j=0;j<s->used;j++){
   Answer *a=s->edge+j;if(a->type!=GAP)continue;
   Gap77 g=todo[i][j];Task77 *p=work+g.key;
   if(!p->solved)continue;
   int t=inv[g.t],m=rot[t][p->selected];
   if(p->solved>binding(i,a->w,m)){notused++;continue;}
   fprintf(f,"%d,%s,%s,%s,%d,%d,%d,%s\n",i,coord[a->w],coord[a->b],coord[m],a->limit,p->solved,g.key,p->ai<N?"AI_THEN_VCT":"VCT");
   a->b=m;a->limit=smaller(a->limit,binding(i,a->w,m));
   if(p->solved==s->depth+2)a->type=DONE5;
   else{
    CHECK(s->nt<N);
    a->type=CERT;a->ref=s->nt++;
    Bytes *d=s->pkt+a->ref;d->mode=p->pack.mode;d->d=p->solved;p->pack.at=0;
    transform77(d,&p->pack,t);CHECK(p->pack.at==p->pack.n);
   }
   count++;miss--;
  }
  after+=miss;
 }
 done(f);printf("gaps %d -> %d; new certificates=%d excluded tight=%d\n",before,after,count,notused);
 save77(V78 "_r1.proof");
}

int main(void){
 base78();DWORD t=GetTickCount();memset(reply78,NONE,sizeof reply78);
 for(int i=0;i<MAXID;i++)if(state[i]){
  State77 *s=state[i];int f[N]={0};
  for(int j=0;j<s->used;j++)if(s->edge[j].type==CERT)f[s->edge[j].b]++;
  int m=0;for(int j=1;j<N;j++)if(f[j]>f[m])m=j;
  if(!f[m])continue;
  for(int j=0;j<s->used;j++)if(s->edge[j].type==GAP&&s->edge[j].w!=m){
   Gap77 g=todo[i][j];reply78[g.key]=rot[g.t][m];
  }
 }
 vcf_limit=256;pool(10,direct78);commit78();printf("elapsed %.2fs\n",(GetTickCount()-t)/1000.);
 return 0;
}
