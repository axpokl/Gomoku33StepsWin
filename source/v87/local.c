#include "base.h"
#include "../v83/certificate.h"
#undef CHECK
#define CHECK(x) do{if(!(x)){printf("failed line %d %s\n",__LINE__,#x);exit(2);}}while(0)
typedef struct {int m,d,type,how;} Local;
static Local local[MAX84];static unsigned char skip87[MAX84];static int strong;
#define PROOF87 (strong?DIR84 "strong.proof":DIR84 "local.proof")
#define RECORD87 (strong?DIR84 "strong.csv":DIR84 "local.csv")
static FILE *proof87;
static int hasProof[MAX84],total87;
static void save87(int k,Trace *tr){
 EnterCriticalSection(&lock83);
 CHECK(fwrite(&k,4,1,proof87)==1);
 encode83(proof87,tr,tr->last);
 LeaveCriticalSection(&lock83);
}
static int after87(int k,int m,int d,int type,Trace *tr,int parentFrame){
 Slot84 a=slots84[k];CHECK(m<N&&d>a.ply&&d%2&&d<=a.cap&&free_at(&a.b,m)&&(!child87[k]||a.book==m));
 Board b=a.b;put(&b,0,m);
 if(parentFrame)b=turn(&b,inv[a.t]);
 return replay_win(tr,&b,1,type,d-a.ply-1);
}
static unsigned __stdcall solve87(void *arg){
 Search *q=workspace(),*z=workspace();
 for(;;){
  int i=InterlockedIncrement(&cur);if(i>=COUNT83)break;
  Row83 *u=rows83+i;int def=NONE,ds=prove(q,&u->b,u->ply+1,u->cap,strong?120000:60000,&def),saved=0;
  for(int w=0;w<N;w++){
   int k=used84[i][w];if(!k||skip87[k])continue;
   Slot84 *a=slots84+k;if(a->id!=i||a->w!=w)continue;
   CHECK(!five(&a->b,1,rot[a->t][w]));
   int m=prior87[k],d=0,kind=0,how=0,dm=ds?rot[a->t][def]:NONE;
   if(!child87[k]&&(m==NONE||!five(&a->b,0,m))){
    if(dm<N&&free_at(&a->b,dm)&&five(&a->b,0,dm))m=dm;
   }
   if(m<N&&five(&a->b,0,m)){
    how=1;d=a->ply+1;
   }else if(ds&&ds<=a->cap&&def!=w&&(!child87[k]||m==dm)&&after87(k,dm,ds,q->vct,&q->tr,1)){
    if(!saved){save87(-i-1,&q->tr);saved=1;}
    m=dm;d=ds;how=2;kind=q->vct;
   }else{
    if(m<N)d=use_move(z,a->b,a->ply,a->cap,m,strong?25000:(child87[k]?12000:2200));
    if(!d&&!child87[k]){m=NONE;d=prove(z,&a->b,a->ply,a->cap,strong?20000:1400,&m);}
    if(d){
     if(d==a->ply+1){CHECK(five(&a->b,0,m));how=1;}
     else{kind=z->vct;how=3;CHECK(after87(k,m,d,kind,&z->tr,0));save87(k,&z->tr);}
    }
   }
   local[k]=(Local){d?m:NONE,d,kind,how};
  }
  LONG num=InterlockedIncrement(&finished);if(!(num%1000))printf("parents %ld\n",num);
 }
 release(q);release(z);return 0;
}
static void verify87(void){
 Trace *tr=calloc(COUNT83,sizeof(Trace)),one={0};CHECK(tr);one.active=1;
 int k,seen=0;FILE *f=openfile(PROOF87,"rb");
 while(fread(&k,4,1,f)==1){
  if(!k)break;
  CHECK(k>=-COUNT83&&k<=count84);
  Trace *q=k<0?tr+(-k-1):&one;
  if(k<0)CHECK(!q->active);
  q->active=1;q->n=q->last=0;
  q->last=decode83(f,q,34,1);
  if(k>0){Local x=local[k];CHECK(x.how==3&&!hasProof[k]++&&after87(k,x.m,x.d,x.type,q,0));seen++;}
 }
 CHECK(!k&&fgetc(f)==EOF&&!ferror(f));done(f);
 for(k=1;k<=count84;k++){
  Slot84 *a=slots84+k;Local x=local[k];
  if(x.how==0){CHECK(!x.d&&x.m==NONE);continue;}
  CHECK(x.d&&x.d<=a->cap&&x.m<N&&free_at(&a->b,x.m)&&(!child87[k]||a->book==x.m)&&x.type>=0&&x.type<2);
  if(x.how==1){CHECK(x.d==a->ply+1&&five(&a->b,0,x.m));seen++;}
  else if(x.how==2){Trace *q=tr+a->id;CHECK(q->active&&after87(k,x.m,x.d,x.type,q,1));seen++;}
  else CHECK(x.how==3&&hasProof[k]==1);
 }
 printf("verified local records %d remaining %d\n",seen,count84-seen);
 for(k=0;k<COUNT83;k++)free(tr[k].v);
 free(tr);free(one.v);
}
int main(int argc,char **argv){
 setbuf(stdout,NULL);enumerate84();hints87();strong=getenv("STRONG87")!=NULL;vcf_limit=strong?5000:3000;
 if(argc==2&&!strcmp(argv[1],"check")){
  FILE *f=openfile(RECORD87,"r");char line[256];CHECK(fgets(line,sizeof line,f));
  for(int k=1;k<=count84;k++){int id;Local *p=local+k;
   CHECK(fgets(line,sizeof line,f)&&sscanf(line,"%d,%d,%d,%d,%d",&id,&p->m,&p->d,&p->type,&p->how)==5&&id==k);}
  CHECK(!fgets(line,sizeof line,f));done(f);verify87();return 0;
 }
 CHECK(argc==2&&!strcmp(argv[1],"run"));InitializeCriticalSection(&lock83);
 if(strong){
  FILE *z=openfile(DIR84 "local.csv","r");char line[256];CHECK(fgets(line,sizeof line,z));
  for(int k=1;k<=count84;k++){int i,m,d;CHECK(fgets(line,sizeof line,z)&&sscanf(line,"%d,%d,%d",&i,&m,&d)==3&&k==i);
    if(d){skip87[k]=1;local[k].m=NONE;}}
  done(z);
 }
 DWORD tm=GetTickCount();proof87=openfile(PROOF87,"wb");
 pool(14,solve87);CHECK(finished==COUNT83);
 int end=0;CHECK(fwrite(&end,4,1,proof87)==1);done(proof87);
 FILE *f=openfile(RECORD87,"wb");fputs("task,move,total,vct,method\n",f);int tally[4]={0};
 for(int k=1;k<=count84;k++){Local x=local[k];tally[x.how]++;
   fprintf(f,"%d,%d,%d,%d,%d\n",k,x.m,x.d,x.type,x.how);}
 done(f);printf("unresolved=%d terminal=%d pass=%d explicit=%d wall=%.2f\n",tally[0],tally[1],tally[2],tally[3],(GetTickCount()-tm)/1000.);
 verify87();return 0;
}
